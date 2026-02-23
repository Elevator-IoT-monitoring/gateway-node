#include <WiFiUdp.h>
#include <NTPClient.h>

#include "NetClock.hpp"
#include "wifi.hpp"

#define SECONDS_PER_MINUTE 60

static WiFiUDP udp;
static NTPClient timeClient(udp);

void NetClock::loop()
{
	if (!wifi::isConnected()) return;

	if (timeClient.isTimeSet())
	{
		timeClient.update();
	}
	else if (wifi::isConnected())
	{
		timeClient.begin();
		timeClient.forceUpdate();
	}
}

void NetClock::setUtcOffsetInMinutes(unsigned minutes)
{
	timeClient.setTimeOffset(minutes * SECONDS_PER_MINUTE);
}

NetClock::Info NetClock::get()
{
	Info info;

	info.isTimeSet         = timeClient.isTimeSet       ();
	info.hours             = timeClient.getHours        ();
	info.minutes           = timeClient.getMinutes      ();
	info.seconds           = timeClient.getSeconds      ();
	info.formatted         = timeClient.getFormattedTime();
	info.secondsSinceEpoch = timeClient.getEpochTime    ();

	return info;
}

void NetClock::stat()
{
	Info info = get();
	Serial.printf("[%lu] (NetClock)\n", millis());
	Serial.printf("    " "Is time set?      : " "%s"  "\n", info.isTimeSet ? "Yes!" : "No.");
	Serial.printf("    " "hours             : " "%i"  "\n", info.hours);
	Serial.printf("    " "minutes           : " "%i"  "\n", info.minutes);
	Serial.printf("    " "seconds           : " "%i"  "\n", info.seconds);
	Serial.printf("    " "formatted         : " "%s"  "\n", info.formatted);
	Serial.printf("    " "secondsSinceEpoch : " "%lu" "\n", info.secondsSinceEpoch);
}