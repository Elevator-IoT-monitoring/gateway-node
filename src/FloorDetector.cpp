#include "FloorDetector.hpp"
#include "Pressure.hpp"
#include "SW.hpp"

#include <Arduino.h>

static void measureFloor(int floorNumber)
{
	Serial.printf("[Floor %i] Starting to measure.\n", floorNumber);

	Serial.printf("[Floor %i] Measuring complete.\n", floorNumber);
}

void FloorDetector::setup()
{
}

void FloorDetector::loop()
{
}

void FloorDetector::learn(int firstFloorNumber)
{
	Serial.println("[FloorDetector] Starting to learn.");

	bool hasMeasuredCurrentFloor = false;
	int currentFloorNumber = firstFloorNumber;

	for (;;)
	{
		SW::loop();

		if (!hasMeasuredCurrentFloor)
		{
			measureFloor(currentFloorNumber);
			hasMeasuredCurrentFloor = true;
			Serial.printf("Press A to measure next floor, or B to stop measuring.\n");
		}

		if (SW::B.newlyPressed) break;

		if (SW::A.newlyPressed)
		{
			currentFloorNumber++;
			hasMeasuredCurrentFloor = false;
		}
	}

	Serial.println("[FloorDetector] Learning complete.");
}