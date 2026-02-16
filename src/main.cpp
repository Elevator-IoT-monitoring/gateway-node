#include "cli.hpp"
#include "CustomBLEServer.hpp"
#include "firebase.hpp"
#include "FloorDetector.hpp"
#include "LED.hpp"
#include "Pressure.hpp"
#include "SW.hpp"
#include "wifi.hpp"

#define BLE_SERVER_NAME "Elevator_Gateway_Node"

#define FIREBASE_DATABASE_URL "https://ik1332-group3-project-default-rtdb.europe-west1.firebasedatabase.app"

#define TEMPORARY_BUTTON_COUNTER_ROUTE "/button_counter"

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
		return "The server says hello.";
	};
	sensingNode.writeCallback = [&](String message)
	{
		Serial.printf("[%lu] Received from sensing node: '%s'\n", millis(), message.c_str());
	};

	CustomBLEServer::setup(
		BLE_SERVER_NAME,
		"feedfeed-feed-feed-feed-feedfeedfeed",
		{ remoteCLI, sensingNode }
	);

	cli::setup();
	firebase::setup(FIREBASE_DATABASE_URL);
	FloorDetector::setup();
	LED::setup();
	Pressure::setup();
	SW::setup();
	wifi::setup();

	addCommands();
}

void loop()
{
	CustomBLEServer::loop();
	cli::loop();
	firebase::loop();
	FloorDetector::loop();
	SW::loop();
	wifi::loop();

	LED::write(wifi::isConnected() ? ~0 : 0);

	if (SW::A.newlyPressed)
	{
		Serial.println("Switch A Pressed.");
		firebase::write(TEMPORARY_BUTTON_COUNTER_ROUTE, firebase::read<int>(TEMPORARY_BUTTON_COUNTER_ROUTE) + 1);
	}
	if (SW::B.newlyPressed)
	{
		Serial.println("Switch B Pressed.");
		firebase::write(TEMPORARY_BUTTON_COUNTER_ROUTE, firebase::read<int>(TEMPORARY_BUTTON_COUNTER_ROUTE) - 1);
	}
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

	cli::addCommand("pressure", [&](CommandInfo info)
	{
		bool sensor_error;
		float pressure_reading = Pressure::read(&sensor_error);
		if (sensor_error)
		{
			Serial.printf("Error reading pressure data.\n");
		}
		else
		{
			Serial.printf("Pressure (Pa): %f\n", pressure_reading);
		}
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
		// static float testThreshold = 8.807468393511947;
		static float testThreshold = 20.0;

		for (;;)
		{
			SW::loop();

			if (SW::B.newlyPressed) break;

			float pressureReading = Pressure::read();
			int floor = FloorDetector::detectFloor(pressureReading, testThreshold);
			Serial.printf("Pressure      : %f\n", pressureReading);
			Serial.printf("Current floor : %i\n", floor);
			Serial.printf("Press B if you want to break.\n");
		}
	});
}