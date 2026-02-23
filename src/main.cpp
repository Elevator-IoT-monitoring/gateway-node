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

#define QUEUE_MAX_SIZE 256

String jsonForSensingNode;

struct SensingDataState
{
	struct QueueData
	{
		String json;
		int queueId;
	};

	bool logStuff = false;
	int lastQueueIdAcked = -1;
	std::deque<QueueData> jsonFirebaseQueue;
	String jsonToProcess;

	bool process();
	bool updateFirebase();
};

SensingDataState sensingDataState;

void CLIAddCommands();

bool SensingDataState::updateFirebase()
{
	if (jsonFirebaseQueue.empty()) return false;

	auto log = [&](String message)
	{
		if (!logStuff) return;
		Serial.printf("[%lu] (updateFirebase) %s\n", millis(), message.c_str());
	};

	if (!NetClock::get().isTimeSet)
	{
		log("Time is not set.");
		return false;
	}

	if (!wifi::isConnected())
	{
		log("Unable to write to Firebase: Not connected to Wi-Fi.");
		return false;
	}

	log("Connected to Wi-Fi!");

	String route = "/sensorData/" + String(NetClock::get().secondsSinceEpoch);
	log("Set attempt on route: " + route);

	SensingDataState::QueueData front = jsonFirebaseQueue.front();

	bool setSuccess = firebase::set(route, object_t(front.json));

	log("Did set succeed? " + String(setSuccess ? "Yes!" : "No..."));

	if (setSuccess)
	{
		jsonFirebaseQueue.pop_front();
	}

	return setSuccess;
}

bool SensingDataState::process()
{
	if (jsonToProcess.isEmpty()) return false;

	auto log = [&](String message)
	{
		if (!sensingDataState.logStuff) return;
		Serial.printf("[%lu] (processSensingData) %s\n", millis(), message.c_str());
	};

	log("Received: " + jsonToProcess);

	JsonDocument doc;
	DeserializationError jsonError = deserializeJson(doc, jsonToProcess);
	if (jsonError)
	{
		log("Error: Failed to deserialize sensing data json.");
		return false;
	}

	int queueId = doc["queueId"].as<int>();

	if (queueId == sensingDataState.lastQueueIdAcked)
	{
		log("Error: Queue ID is not new.");
		return false;
	}

	if (doc[FIREBASE_SHOULD_SEND_KEY].as<bool>() == false)
	{
		log("Error: FIREBASE_SHOULD_SEND_KEY not set to 'true'.");
		return false;
	}

	log("Current floor: " + doc["status"]["elevator"]["floor"].as<String>());

	String jsonModified;
	doc.remove(FIREBASE_SHOULD_SEND_KEY);
	serializeJson(doc, jsonModified);

	SensingDataState::QueueData queueData = { jsonModified, queueId };

	sensingDataState.lastQueueIdAcked = queueId;

	if (sensingDataState.jsonFirebaseQueue.size() == QUEUE_MAX_SIZE)
	{
		sensingDataState.jsonFirebaseQueue.pop_front();
	}

	sensingDataState.jsonFirebaseQueue.push_back(queueData);

	return true;
}

String prepareJsonForSensingNode()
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
	doc["lastQueueIdAcked"]          = sensingDataState.lastQueueIdAcked;

	serializeJson(doc, json);

	return json;
}

String callbackForWhenSensingNodeReads()
{
	return jsonForSensingNode;
}

void callbackForWhenSensingNodeWrites(String json)
{
	if (!sensingDataState.jsonToProcess.isEmpty()) return;
	sensingDataState.jsonToProcess = json;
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

		sensingDataState.logStuff = !sensingDataState.logStuff;
		Serial.printf("sensingDataState.logStuff = %s\n", sensingDataState.logStuff ? "true" : "false");
	}

	jsonForSensingNode = prepareJsonForSensingNode();

	if (sensingDataState.process())
	{
		sensingDataState.jsonToProcess = "";
	}
	sensingDataState.updateFirebase();
}

void CLIAddCommands()
{
	cli::addCommand("heap", [&](CommandInfo info)
	{
		Serial.printf("Free heap: %u\n", ESP.getFreeHeap());
	});

	cli::addCommand("sensor-history", [&](CommandInfo info)
	{
		for (const SensingDataState::QueueData &data : sensingDataState.jsonFirebaseQueue)
		{
			Serial.printf("Queue ID: %i\n", data.queueId);
			Serial.println(data.json);
		}
		Serial.printf("History size: %zu\n", sensingDataState.jsonFirebaseQueue.size());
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