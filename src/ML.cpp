#include "ML.hpp"

#include <cmath>

ML::NormalDist::NormalDist(float mean, float variance)
{
	this->mean = mean;
	this->variance = variance;
}

ML::NormalDist::NormalDist(const std::vector<float> &sample)
{
	size_t n = 0;
	double mean = 0.0;
	double squared_deviation_sum = 0.0;

	for (float x : sample)
	{
		n++;
		double delta = x - mean;
		mean += delta / n;
		double delta2 = x - mean;
		squared_deviation_sum += delta * delta2;
	}

	this->mean = static_cast<float>(mean);
	this->variance = (n > 1) ? static_cast<float>(squared_deviation_sum / (n - 1)) : 0.0f;
}

float ML::anomalyTestStatistic(float sample, float mean, float variance)
{
	float delta = sample - mean;
	return (delta * delta) / variance;
}