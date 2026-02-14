#include "FloorDetector.hpp"
#include "Pressure.hpp"
#include "SW.hpp"

#include <Arduino.h>

FloorDetector::State FloorDetector::state;

static ML::NormalDist measureFloor(int floorNumber, int nof_measurements, int delay_between_measurements_ms)
{
	Serial.printf("[Floor %i] Starting to measure.\n", floorNumber);

	std::vector<float> measurements;
	measurements.reserve(nof_measurements);

	while (measurements.size() < nof_measurements)
	{
		bool pressure_error;
		float pressure_reading = Pressure::read(&pressure_error);
		if (pressure_error)
		{
			Serial.printf("[Floor %i] Failed to read pressure sensor.\n", floorNumber);
		}
		else
		{
			measurements.push_back(pressure_reading);
			Serial.printf("[Floor %i] Measurement %i / %i.\n", floorNumber, measurements.size(), nof_measurements);
		}
		delay(delay_between_measurements_ms);
	}

	Serial.printf("[Floor %i] Measuring complete.\n", floorNumber);

	ML::NormalDist normalDist(measurements);

	return normalDist;
}

void FloorDetector::setup()
{
}

void FloorDetector::loop()
{
}

void FloorDetector::learn(int firstFloorNumber)
{
	state.firstFloorNumber = firstFloorNumber;

	Serial.println("[FloorDetector] Starting to learn.");

	state.floorDists.clear();

	bool hasMeasuredCurrentFloor = false;
	int currentFloorNumber = state.firstFloorNumber;

	for (;;)
	{
		SW::loop();

		if (!hasMeasuredCurrentFloor)
		{
			ML::NormalDist floorDist = measureFloor(currentFloorNumber, 15, 1000);
			state.floorDists.push_back(floorDist);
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

void FloorDetector::print()
{
	for (size_t i = 0; i < state.floorDists.size(); i++)
	{
		ML::NormalDist dist = state.floorDists[i];
		Serial.printf("[Floor %i] normalDist: { mean: %f, variance: %f }\n", state.firstFloorNumber + i, dist.mean, dist.variance);
	}
}

int FloorDetector::detectFloor(float pressure, float testThreshold)
{
	for (size_t i = 0; i < state.floorDists.size(); i++)
	{
		ML::NormalDist dist = state.floorDists[i];
		float testStatistic = ML::anomalyTestStatistic(pressure, dist.mean, dist.variance);
		bool isAnomaly = testStatistic > testThreshold;
		if (!isAnomaly)
		{
			return state.firstFloorNumber + i;
		}
	}

	return -1;
}