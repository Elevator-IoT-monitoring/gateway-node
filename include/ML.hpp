#pragma once

#include <vector>

namespace ML
{
	struct NormalDist
	{
		float mean;
		float variance;

		NormalDist(float mean, float variance);
		NormalDist(const std::vector<float> &sample);
	};

	float anomalyTestStatistic(float sample, float mean, float variance);
}