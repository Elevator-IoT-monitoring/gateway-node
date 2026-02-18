#pragma once

#include <Arduino.h>

namespace NetClock
{
	struct Info
	{
		bool isTimeSet;
		int hours;
		int minutes;
		int seconds;
		String formatted;
		unsigned long secondsSinceEpoch; // seconds since Jan. 1, 1970
	};

	void loop();
	void setUtcOffsetInMinutes(unsigned minutes);
	Info get();
	void stat();
}