#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

namespace wifi
{
	extern Preferences prefs;

	void setup();
	void loop();
	void reset();
	void setSSID(const String &SSID);
	void setPassword(const String &password);
	String getSSID();
	String getPassword();
	bool isConnected();
}