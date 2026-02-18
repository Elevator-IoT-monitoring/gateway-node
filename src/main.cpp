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

#define FIREBASE_DATABASE_URL       "https://ik1332-group3-project-default-rtdb.europe-west1.firebasedatabase.app"
#define FIREBASE_SHOULD_SEND_KEY    "sendToFirebase"
#define FIREBASE_SENSING_DATA_ROUTE "/sensorData"
#define MS_DELAY_BETWEEN_SENSING_DATA_ACCEPTS 5000

static unsigned long msTimestampLastSensingData = 0;
static String sensingDataThatNeedsToBeWrittenToFirebase;
static int sensingDataLastIdWrittenToFirebase = -1;

void updateFirebase()
{
	if (!sensingDataThatNeedsToBeWrittenToFirebase.isEmpty())
	{
		JsonDocument doc;
		DeserializationError error = deserializeJson(doc, sensingDataThatNeedsToBeWrittenToFirebase);
		if (error)
		{
			Serial.printf("Failed to deserialize sensing data JSON.\n");
			sensingDataThatNeedsToBeWrittenToFirebase = "";
			return;
		}

		bool shouldSend = doc[FIREBASE_SHOULD_SEND_KEY].is<bool>() && doc[FIREBASE_SHOULD_SEND_KEY].as<bool>() == true;
		if (!shouldSend) return;

		if (!wifi::isConnected())
		{
			Serial.printf("Unable to write to Firebase: Not connected to Wi-Fi.\n");
			return;
		}

		doc.remove(FIREBASE_SHOULD_SEND_KEY);

		String json;
		serializeJson(doc, json);

		bool writtenSuccessfully = firebase::write(FIREBASE_SENSING_DATA_ROUTE, object_t(json));

		if (writtenSuccessfully)
		{
			Serial.printf("Sensing data got written to Firebase!\n");
			sensingDataThatNeedsToBeWrittenToFirebase = "";
		}
		else
		{
			Serial.printf("Sensing data did NOT get written to Firebase...\n");
		}
	}
}

void addCommands();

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
	sensingNode.readCallback = [&]()
	{
		bool bmpSensorError;
		Sensors::BMP::Data bmpSensorValue = Sensors::BMP::read(&bmpSensorError);

		NetClock::Info netClockInfo = NetClock::get();

		JsonDocument doc;
		doc["pressure"]["valid"] = !bmpSensorError;
		doc["pressure"]["value"] = bmpSensorValue.pressure;
		doc["time"]["valid"]     = netClockInfo.isTimeSet;
		doc["time"]["value"]     = netClockInfo.secondsSinceEpoch;
		doc["lastIdWritten"]     = sensingDataLastIdWrittenToFirebase;

		String json;
		serializeJson(doc, json);
		return json;
	};
	sensingNode.writeCallback = [&](String message)
	{
		unsigned long elapsed = millis() - msTimestampLastSensingData;

		if (elapsed >= MS_DELAY_BETWEEN_SENSING_DATA_ACCEPTS)
		{
			Serial.printf("[%lu] From client: '%s'\n", millis(), message.c_str());

			sensingDataThatNeedsToBeWrittenToFirebase = message;

			msTimestampLastSensingData = millis();
		}
	};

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

	addCommands();

	NetClock::setUtcOffsetInMinutes(+60);
}

void loop()
{
	CustomBLEServer::loop();
	cli::loop();
	firebase::loop();
	FloorDetector::loop();
	NetClock::loop();
	Sensors::loop();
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
	}

	updateFirebase();
}

void addCommands()
{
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
				String value = firebase::read<String>(route);
				Serial.printf("Read from route '%s': '%s'\n", route.c_str(), value.c_str());
				valid = true;
				break;
			}
			case 2:
			{
				String route = info.arguments[0];
				String value = info.arguments[1];
				firebase::write(route, value);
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
}