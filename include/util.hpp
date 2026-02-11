#pragma once

#include <Arduino.h>
#include <vector>

namespace util
{
	template <typename T, typename Condition>
	std::vector<T> vectorFilter(const std::vector<T> &input, Condition condition)
	{
		std::vector<T> output;

		std::copy_if(
			input.begin(),
			input.end(),
			std::back_inserter(output),
			condition
		);

		return output;
	}

	std::vector<String> stringSplit(const String &string, const String &delimiter);
};