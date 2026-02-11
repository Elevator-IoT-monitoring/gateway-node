#pragma once

#include <Arduino.h>

namespace firebase
{
	void setup(const String &databaseURL);
	void loop();
	String read(const String &route);
	void write(const String &route, const String &value);
}