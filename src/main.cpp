#include "BLE.hpp"
#include "cli.hpp"
#include "firebase.hpp"
#include "LED.hpp"
#include "Pressure.hpp"
#include "SW.hpp"
#include "wifi.hpp"

#include <float.h>

#define BLE_SERVER_NAME "Elevator_Gateway_Node"

#define FIREBASE_DATABASE_URL "https://ik1332-group3-project-default-rtdb.europe-west1.firebasedatabase.app"

#define TEMPORARY_BUTTON_COUNTER_ROUTE "/button_counter"

void addCommands();

float get_pressure_average(int floor)
{
	switch (floor)
	{
		case 2: return 99860.828125;
		case 3: return 99820.281250;
		case 4: return 99781.164062;
		case 5: return 99748.960938;
		case 6: return 99712.375000;
		case 7: return 99680.265625;
		default: return 0;
	}
}

int get_current_floor_from_pressure(float pressure)
{
	float closest_dist = FLT_MAX;
	int closest_floor = 0;
	for (int floor = 2; floor <= 7; floor++)
	{
		float dist = fabs(pressure - get_pressure_average(floor));
		if (dist < closest_dist)
		{
			closest_dist = dist;
			closest_floor = floor;
		}
	}
	return closest_floor;
}

void setup()
{
	Serial.begin(115200);

	BLE::CharacteristicConfig remoteCLI;
	remoteCLI.UUID = "feedfeed-feed-feed-feed-feedfeedfeed";
	remoteCLI.writeCallback = [&](String commandLine)
	{
		Serial.printf("Received remote command line: '%s'\n", commandLine.c_str());
		cli::processCommandLine(commandLine);
	};

	BLE::CharacteristicConfig sensingNode;
	sensingNode.UUID = "12341234-1234-1234-1234-123412341234";
	sensingNode.readCallback = [&]()
	{
		return "The server says hello.";
	};
	sensingNode.writeCallback = [&](String message)
	{
		Serial.printf("Received from sensing node: '%s'\n", message.c_str());
	};

	BLE::setup(
		BLE_SERVER_NAME,
		"beefbeef-beef-beef-beef-beefbeefbeef",
		{ remoteCLI, sensingNode }
	);

	cli::setup();
	firebase::setup(FIREBASE_DATABASE_URL);
	LED::setup();
	Pressure::setup();
	SW::setup();
	wifi::setup();

	addCommands();
}

void loop()
{
	BLE::loop();
	cli::loop();
	firebase::loop();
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

	Serial.printf("Current floor: %i\n", get_current_floor_from_pressure(Pressure::read()));
}

void addCommands()
{
	cli::addCommand("wifi", [&](CommandArguments arguments)
	{
		bool valid = false;

		switch (arguments.size())
		{
			case 1:
			{
				if (arguments[0] == "info")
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
				else if (arguments[0] == "reset")
				{
					wifi::reset();
					valid = true;
				}
				break;
			}
			case 2:
			{
				if (arguments[0] == "ssid")
				{
					wifi::setSSID(arguments[1]);
					valid = true;
				}
				else if (arguments[0] == "pass")
				{
					wifi::setPassword(arguments[1]);
					valid = true;
				}
				break;
			}
		}

		if (!valid)
		{
			Serial.printf(
				"Usage:\n"
				"  wifi info            Print Wi-Fi info.\n"
				"  wifi reset           Reset Wi-Fi preferences.\n"
				"  wifi ssid <value>    Set   Wi-Fi SSID.\n"
				"  wifi pass <value>    Set   Wi-Fi password.\n"
			);
		}
	});

	cli::addCommand("firebase", [&](CommandArguments arguments)
	{
		if (!wifi::isConnected())
		{
			Serial.printf("Will not process firebase command: Wi-Fi connection is down.\n");
			return;
		}

		bool valid = false;

		switch (arguments.size())
		{
			case 1:
			{
				String route = arguments[0];
				String value = firebase::read<String>(route);
				Serial.printf("Read from route '%s': '%s'\n", route.c_str(), value.c_str());
				valid = true;
				break;
			}
			case 2:
			{
				String route = arguments[0];
				String value = arguments[1];
				firebase::write(route, value);
				valid = true;
				break;
			}
		}

		if (!valid)
		{
			Serial.printf(
				"Usage:\n"
				"  firebase <route>            Reads from <route>.\n"
				"  firebase <route> <value>    Writes <value> on <route>.\n"
			);
		}
	});

	cli::addCommand("pressure", [&](CommandArguments arguments)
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

	cli::addCommand("measure_floor", [&](CommandArguments arguments)
	{
		if (arguments.size() != 3)
		{
			Serial.printf(
				"Usage:\n"
				"  "
				"measure_floor <nof_measurements> <ms_between_measurements> <floor_number>"
				"    "
				"Measure average pressure on a floor.\n"
			);
			return;
		}

		int nof_measurements        = arguments[0].toInt();
		int ms_between_measurements = arguments[1].toInt();
		int floor_number            = arguments[2].toInt();

		Serial.printf("Number of measurements: %i\n", nof_measurements);
		Serial.printf("Duration between measurements (ms): %i\n", ms_between_measurements);
		Serial.printf("Floor Number: %i\n", floor_number);

		float sum = 0;
		int nof_errors = 0;

		for (int i = 0; i < nof_measurements; i++)
		{
			bool error;
			float pressure_reading = Pressure::read(&error);
			nof_errors += error ? 1 : 0;
			sum += pressure_reading;
			delay(ms_between_measurements);
		}

		if (nof_errors == nof_measurements)
		{
			Serial.printf("All pressure measurements were invalid.\n");
		}
		else
		{
			float average = sum / (nof_measurements - nof_errors);
			Serial.printf("Errors: %i\n", nof_errors);
			Serial.printf("Average for floor #%i: %f\n", floor_number, average);
		}
	});
}