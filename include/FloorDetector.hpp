#pragma once

#include "ML.hpp"

namespace FloorDetector
{
	struct State
	{
		std::vector<ML::NormalDist> floorDists;
		int firstFloorNumber;
	};

	extern State state;

	void setup();
	void loop();
	void learn(int firstFloorNumber);
	void print();
	int detectFloor(float pressure, float testThreshold);
}