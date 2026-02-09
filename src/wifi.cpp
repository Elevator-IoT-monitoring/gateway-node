#include "wifi.hpp"

#define PREFS_KEY_WIFI_SSID "wifi_ssid"
#define PREFS_KEY_WIFI_PASS "wifi_pass"

#define WIFI_RECONNECT_PERIOD_MS 5000

Preferences wifi::prefs;

static WiFiClientSecure client;

void wifi::setup()
{
	client.setInsecure();
	prefs.begin("wifi");
}

void wifi::loop()
{
	static unsigned long last_connection_attempt_timestamp_ms = 0;

	if (isConnected()) return;

	unsigned long elapsed = millis() - last_connection_attempt_timestamp_ms;

	if (elapsed < WIFI_RECONNECT_PERIOD_MS) return;

	String SSID = getSSID();
	if (!SSID.isEmpty())
	{
		WiFi.begin(SSID, getPassword());
	}

	last_connection_attempt_timestamp_ms = millis();
}

void wifi::reset()
{
	prefs.clear();
	WiFi.disconnect(true);
}

void wifi::setSSID(const String &SSID)
{
	prefs.putString(PREFS_KEY_WIFI_SSID, SSID);
	WiFi.disconnect(true);
}

void wifi::setPassword(const String &password)
{
	prefs.putString(PREFS_KEY_WIFI_PASS, password);
	WiFi.disconnect(true);
}

String wifi::getSSID()
{
	return prefs.isKey(PREFS_KEY_WIFI_SSID) ? prefs.getString(PREFS_KEY_WIFI_SSID) : "";
}

String wifi::getPassword()
{
	return prefs.isKey(PREFS_KEY_WIFI_PASS) ? prefs.getString(PREFS_KEY_WIFI_PASS) : "";
}

bool wifi::isConnected()
{
	return WiFi.status() == WL_CONNECTED;
}