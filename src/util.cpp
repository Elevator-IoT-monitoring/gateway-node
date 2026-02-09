#include "util.hpp"

std::vector<String> util::stringSplit(const String &string, const String &delimiter)
{
	std::vector<String> tokens;

	if (delimiter.isEmpty())
	{
		for (char c : string)
		{
			tokens.push_back(String(c));
		}
	}
	else
	{
		int start = 0;
		int end = string.indexOf(delimiter);

		while (end != -1)
		{
			tokens.push_back(string.substring(start, end));
			start = end + delimiter.length();
			end = string.indexOf(delimiter, start);
		}

		tokens.push_back(string.substring(start));
	}

	return tokens;
}