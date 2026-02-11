#pragma once

#include <Arduino.h>
#include <WiFi.h>

namespace wifi
{
	void setup();
	void loop();
	void reset();
	void setSSID(const String &SSID);
	void setPassword(const String &password);
	String getSSID();
	String getPassword();
	bool isConnected();
}