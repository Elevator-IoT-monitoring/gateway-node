#include "FloorDetector.hpp"
#include "Sensors.hpp"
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
		bool pressureError;
		float pressureReading = Sensors::BMP::read(&pressureError).pressure;
		if (pressureError)
		{
			Serial.printf("[Floor %i] Failed to read pressure sensor.\n", floorNumber);
		}
		else
		{
			measurements.push_back(pressureReading);
			Serial.printf("[Floor %i] Measurement %i / %i. Pressure (Pa): %f\n", floorNumber, measurements.size(), nof_measurements, pressureReading);
		}
		delay(delay_between_measurements_ms);
	}

	Serial.printf("[Floor %i] Measuring complete.\n", floorNumber);

	ML::NormalDist normalDist(measurements);

	Serial.printf(
		"normalDist: { mean: %f, variance: %f }\n",
		normalDist.mean,
		normalDist.variance
	);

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

	auto printInstructions = [&](int nextFloorNumber)
	{
		Serial.printf("Press A to start measuring floor %i, or B to break.\n", nextFloorNumber);
	};

	printInstructions(firstFloorNumber);
	for (;;)
	{
		SW::loop();

		if (SW::B.newlyPressed) break;

		if (hasMeasuredCurrentFloor)
		{
			if (SW::A.newlyPressed)
			{
				currentFloorNumber++;
				hasMeasuredCurrentFloor = false;
			}
			continue;
		}

		if (!SW::A.newlyPressed) continue;

		ML::NormalDist floorDist = measureFloor(currentFloorNumber, 15, 1000);
		state.floorDists.push_back(floorDist);
		hasMeasuredCurrentFloor = true;
		printInstructions(currentFloorNumber + 1);
	}

	print();

	Serial.println("[FloorDetector] Learning complete.");
}

void FloorDetector::print()
{
	for (size_t i = 0; i < state.floorDists.size(); i++)
	{
		ML::NormalDist normalDist = state.floorDists[i];
		Serial.printf(
			"[Floor %i] normalDist: { mean: %f, variance: %f }\n",
			state.firstFloorNumber + i,
			normalDist.mean,
			normalDist.variance
		);
	}
}

// int FloorDetector::detectFloor(float pressure, float testThreshold)
// {
// 	for (size_t i = 0; i < state.floorDists.size(); i++)
// 	{
// 		ML::NormalDist dist = state.floorDists[i];
// 		float testStatistic = ML::anomalyTestStatistic(pressure, dist.mean, dist.variance);
// 		bool isAnomaly = testStatistic > testThreshold;
// 		if (!isAnomaly)
// 		{
// 			return state.firstFloorNumber + i;
// 		}
// 	}

// 	return -1;
// }

int FloorDetector::detectFloor(float pressure, float testThreshold)
{
	bool moreThanOneFloor = state.floorDists.size() > 1;

	float floorReachPercentage = 0.25;

	for (size_t i = 0; i < state.floorDists.size(); i++)
	{
		bool isFirstFloor = i == 0;
		bool isLastFloor  = i == state.floorDists.size() - 1;

		ML::NormalDist dist = state.floorDists[i];

		float lower = dist.mean;
		float upper = dist.mean;

		if (!isFirstFloor)
		{
			ML::NormalDist prevDist = state.floorDists[i - 1];
			lower -= fabs(dist.mean - prevDist.mean) * floorReachPercentage;
		}

		if (!isLastFloor)
		{
			ML::NormalDist nextDist = state.floorDists[i + 1];
			upper += fabs(dist.mean - nextDist.mean) * floorReachPercentage;
		}

		if (isFirstFloor && moreThanOneFloor)
		{
			ML::NormalDist nextDist = state.floorDists[i + 1];
			lower -= fabs(dist.mean - nextDist.mean) * floorReachPercentage;
		}

		if (isLastFloor && moreThanOneFloor)
		{
			ML::NormalDist prevDist = state.floorDists[i - 1];
			upper += fabs(dist.mean - prevDist.mean) * floorReachPercentage;
		}

		if (pressure >= lower && pressure <= upper)
		{
			return state.firstFloorNumber + i;
		}
	}

	return -1;
}