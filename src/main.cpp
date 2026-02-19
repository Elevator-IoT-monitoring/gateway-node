#include "cli.hpp"
#include "CustomBLEServer.hpp"
#include "firebase.hpp"
#include "FloorDetector.hpp"
#include "LED.hpp"
#include "NetClock.hpp"
#include "Sensors.hpp"
#include "SW.hpp"
#include "wifi.hpp"

#include <ArduinoJson.h>
#include <deque>

#define FIREBASE_DATABASE_URL    "https://ik1332-group3-project-default-rtdb.europe-west1.firebasedatabase.app"
#define FIREBASE_SHOULD_SEND_KEY "sendToFirebase"
#define MS_DELAY_BETWEEN_SENSING_DATA_ACCEPTS 5000

static String             sensingDataThatNeedsToBeWrittenToFirebase =    "";
static int                sensingDataQueueIdLastWrittenToFirebase   =    -1;
static const size_t       sensingDataHistorySizeMax                 =    10;
static std::deque<String> sensingDataHistory                        =    {};
static bool               sensingDataLogStuff                       = false;

void CLIAddCommands();

bool updateFirebase(String json, bool logStuff = true)
{
	auto log = [logStuff](String message)
	{
		if (!logStuff) return;
		Serial.printf("[%lu] (updateFirebase) %s\n", millis(), message.c_str());
	};

	if (json.isEmpty())
	{
		log("Empty json.");
		return false;
	}

	JsonDocument doc;
	DeserializationError jsonError = deserializeJson(doc, json);
	if (jsonError)
	{
		log("Failed to deserialize sensing data json.");
		return false;
	}

	log("Deserialized json successfully.");

	bool shouldSend = true;

	if (!doc["queueId"].is<int>())
	{
		log("Error: queueId not an integer.");
		shouldSend = false;
	}

	if (doc["queueId"].as<int>() == sensingDataQueueIdLastWrittenToFirebase)
	{
		log("Error: Current queue ID is the same as the last one written to firebase. Skipping.");
		shouldSend = false;
	}

	if (!doc[FIREBASE_SHOULD_SEND_KEY].is<bool>())
	{
		log("Error: FIREBASE_SHOULD_SEND_KEY not a boolean.");
		shouldSend = false;
	}

	if (!doc[FIREBASE_SHOULD_SEND_KEY].as<bool>())
	{
		log("Error: FIREBASE_SHOULD_SEND_KEY is not set to 'true' so will not try to send to Firebase.");
		shouldSend = false;
	}

	if (!NetClock::get().isTimeSet)
	{
		log("Error: Time is not valid.");
		shouldSend = false;
	}

	if (!shouldSend) return false;

	if (!wifi::isConnected())
	{
		log("Unable to write to Firebase: Not connected to Wi-Fi.");
		return false;
	}

	log("Connected to Wi-Fi!");

	String jsonModified;
	doc.remove(FIREBASE_SHOULD_SEND_KEY);
	serializeJson(doc, jsonModified);

	log("Removed the '" FIREBASE_SHOULD_SEND_KEY "' field.");

	String route = "/sensorData/" + String(NetClock::get().secondsSinceEpoch);
	log("Set attempt on route: " + route);

	bool setSuccess = firebase::set(route, object_t(jsonModified));
	log("Did set succeed? " + String(setSuccess ? "Yes!" : "No..."));

	if (setSuccess)
	{
		sensingDataQueueIdLastWrittenToFirebase = doc["queueId"].as<int>();
	}

	return setSuccess;
}

String callbackForWhenSensingNodeReads()
{
	bool bmpSensorError;
	Sensors::BMP::Data bmpSensorValue = Sensors::BMP::read(&bmpSensorError);

	NetClock::Info netClockInfo = NetClock::get();

	JsonDocument doc;
	String json;

	doc["bmp"]["error"]              = bmpSensorError;
	doc["bmp"]["pressure"]           = bmpSensorValue.pressure;
	doc["bmp"]["temperature"]        = bmpSensorValue.temperature;
	doc["time"]["isTimeSet"]         = netClockInfo.isTimeSet;
	doc["time"]["secondsSinceEpoch"] = netClockInfo.secondsSinceEpoch;
	doc["lastQueueIdWritten"]        = sensingDataQueueIdLastWrittenToFirebase;

	serializeJson(doc, json);

	return json;
}

void callbackForWhenSensingNodeWrites(String message)
{
	if (sensingDataLogStuff)
	{
		Serial.println(message);
	}
	if (sensingDataHistory.size() == sensingDataHistorySizeMax)
	{
		sensingDataHistory.pop_front();
	}
	sensingDataHistory.push_back(message);
	sensingDataThatNeedsToBeWrittenToFirebase = message;
}

void setup()
{
	Serial.begin(115200);

	CustomBLEServer::CharacteristicConfig remoteCLI;
	remoteCLI.UUID = "deafdeaf-deaf-deaf-deaf-deafdeafdeaf";
	remoteCLI.writeCallback = [&](String commandLine)
	{
		Serial.printf("[%lu] Received remote command line: '%s'\n", millis(), commandLine.c_str());
		cli::processCommandLine(commandLine);
	};

	CustomBLEServer::CharacteristicConfig sensingNode;
	sensingNode.UUID = "beefbeef-beef-beef-beef-beefbeefbeef";
	sensingNode.readCallback = callbackForWhenSensingNodeReads;
	sensingNode.writeCallback = callbackForWhenSensingNodeWrites;

	CustomBLEServer::setup(
		"Elevator_Gateway_Node",
		"feedfeed-feed-feed-feed-feedfeedfeed",
		{ remoteCLI, sensingNode }
	);

	cli::setup();
	firebase::setup(FIREBASE_DATABASE_URL);
	FloorDetector::setup();
	LED::setup();
	Sensors::setup();
	SW::setup();
	wifi::setup();

	NetClock::setUtcOffsetInMinutes(+60);

	CLIAddCommands();
}

void loop()
{
	CustomBLEServer::loop();
	cli::loop();
	firebase::loop();
	FloorDetector::loop();
	NetClock::loop();
	SW::loop();
	wifi::loop();

	LED::write(wifi::isConnected() ? ~0 : 0);

	if (SW::A.newlyPressed)
	{
		Serial.println("Switch A Pressed.");
	}
	if (SW::B.newlyPressed)
	{
		Serial.println("Switch B Pressed.");

		sensingDataLogStuff = !sensingDataLogStuff;
		Serial.printf("sensingDataLogStuff = %s\n", sensingDataLogStuff ? "true" : "false");
	}

	if (!sensingDataThatNeedsToBeWrittenToFirebase.isEmpty())
	{
		if (updateFirebase(sensingDataThatNeedsToBeWrittenToFirebase, sensingDataLogStuff))
		{
			sensingDataThatNeedsToBeWrittenToFirebase = "";
		}
	}
}

void CLIAddCommands()
{
	cli::addCommand("test", [&](CommandInfo info)
	{
		JsonDocument doc;
		String json;

		NetClock::Info netClockInfo = NetClock::get();

		doc[FIREBASE_SHOULD_SEND_KEY]    = true;
		doc["time"]["isTimeSet"]         = netClockInfo.isTimeSet;
		doc["time"]["secondsSinceEpoch"] = netClockInfo.secondsSinceEpoch;

		serializeJson(doc, json);
		bool gotUpdated = updateFirebase(json);
		Serial.printf("Got updated? %s\n", gotUpdated ? "Yes!" : "No.");
	});

	cli::addCommand("sensor-history", [&](CommandInfo info)
	{
		size_t index = 0;
		for (const String &message : sensingDataHistory)
		{
			Serial.printf("Message[%zu]:\n", index++);
			Serial.println(message);
		}
	});

	cli::addCommand("wifi", [&](CommandInfo info)
	{
		bool valid = false;

		switch (info.arguments.size())
		{
			case 1:
			{
				if (info.arguments[0] == "info")
				{
					bool connected = wifi::isConnected();
					Serial.printf(
						"Wi-Fi prefs: { SSID: '%s', Password: '%s' }\n"
						"Wi-Fi status: %s\n",
						wifi::getSSID().c_str(),
						wifi::getPassword().c_str(),
						connected ? "Connected." : "Not connected."
					);
					if (connected)
					{
						Serial.printf("Wi-Fi IP: %s\n", WiFi.localIP().toString().c_str());
					}
					valid = true;
				}
				else if (info.arguments[0] == "reset")
				{
					wifi::reset();
					valid = true;
				}
				break;
			}
			case 2:
			{
				if (info.arguments[0] == "ssid")
				{
					wifi::setSSID(info.arguments[1]);
					valid = true;
				}
				else if (info.arguments[0] == "pass")
				{
					wifi::setPassword(info.arguments[1]);
					valid = true;
				}
				break;
			}
		}

		if (!valid)
		{
			Serial.printf("Usage:"                                        "\n");
			Serial.printf("  %s info            Print Wi-Fi info."        "\n", info.name);
			Serial.printf("  %s reset           Reset Wi-Fi preferences." "\n", info.name);
			Serial.printf("  %s ssid <value>    Set   Wi-Fi SSID."        "\n", info.name);
			Serial.printf("  %s pass <value>    Set   Wi-Fi password."    "\n", info.name);
		}
	});

	cli::addCommand("firebase", [&](CommandInfo info)
	{
		if (!wifi::isConnected())
		{
			Serial.printf("Will not process firebase command: Wi-Fi connection is down.\n");
			return;
		}

		bool valid = false;

		switch (info.arguments.size())
		{
			case 1:
			{
				String route = info.arguments[0];
				String value = firebase::get<String>(route);
				Serial.printf("Read from route '%s': '%s'\n", route.c_str(), value.c_str());
				valid = true;
				break;
			}
			case 2:
			{
				String route = info.arguments[0];
				String value = info.arguments[1];
				firebase::set(route, value);
				valid = true;
				break;
			}
		}

		if (!valid)
		{
			Serial.printf("Usage:"                                             "\n");
			Serial.printf("  %s <route>            Reads from <route>."        "\n", info.name);
			Serial.printf("  %s <route> <value>    Writes <value> on <route>." "\n", info.name);
		}
	});

	cli::addCommand("bmp", [&](CommandInfo info)
	{
		bool error;
		Sensors::BMP::Data data = Sensors::BMP::read(&error);
		Serial.printf("Error: %s\n", error ? "True" : "False");
		Serial.printf("Pressure    (Pa) : %f\n", data.pressure);
		Serial.printf("Temperature (°C) : %f\n", data.temperature);
	});

	cli::addCommand("icm", [&](CommandInfo info)
	{
		bool error;
		Sensors::ICM::Data data = Sensors::ICM::read(&error);
		Serial.printf("Error: %s\n", error ? "True" : "False");
		Serial.printf(
			"Magnetic Field:" "\n"
			"    " "x: %f"    "\n"
			"    " "y: %f"    "\n"
			"    " "z: %f"    "\n"
			"Acceleration:"   "\n"
			"    " "x: %f"    "\n"
			"    " "y: %f"    "\n"
			"    " "z: %f"    "\n"
			"Gyro:"           "\n"
			"    " "x: %f"    "\n"
			"    " "y: %f"    "\n"
			"    " "z: %f"    "\n"
		, data.mag.x, data.mag.y, data.mag.z
		, data.acc.x, data.acc.y, data.acc.z
		, data.gyr.x, data.gyr.y, data.gyr.z);
	});

	cli::addCommand("floors_learn", [&](CommandInfo info)
	{
		int firstFloorNumber = info.arguments.size() > 0 ? info.arguments[0].toInt() : 1;
		FloorDetector::learn(firstFloorNumber);
	});

	cli::addCommand("floors_dists", [&](CommandInfo info)
	{
		FloorDetector::print();
	});

	cli::addCommand("detect_floor", [&](CommandInfo info)
	{
		static float testThreshold = 20.0;

		for (;;)
		{
			SW::loop();

			if (SW::B.newlyPressed) break;

			float pressureReading = Sensors::BMP::read().pressure;
			int floor = FloorDetector::detectFloor(pressureReading, testThreshold);
			Serial.printf("Pressure      : %f\n", pressureReading);
			Serial.printf("Current floor : %i\n", floor);
			Serial.printf("Press B if you want to break.\n");
		}
	});

	cli::addCommand("time", [&](CommandInfo info)
	{
		NetClock::stat();
	});

	cli::addCommand("ble-read", [&](CommandInfo info)
	{
		Serial.println(callbackForWhenSensingNodeReads());
	});
}