#include "LED.hpp"

#include <Arduino.h>

#define LED_SDA  15
#define LED_SHCP 16
#define LED_STCP 17

static void shift()
{
	digitalWrite(LED_SHCP, LOW);
	digitalWrite(LED_SHCP, HIGH);
}

static void store()
{
	digitalWrite(LED_STCP, HIGH);
	digitalWrite(LED_STCP, LOW);
}

void LED::setup()
{
	pinMode(LED_SDA, OUTPUT);
	pinMode(LED_SHCP, OUTPUT);
	pinMode(LED_STCP, OUTPUT);
	write(0);
}

void LED::write(uint8_t mask)
{
	for (uint8_t bit_index = 0; bit_index < 8; bit_index++)
	{
		bool bit = (mask >> bit_index) & 1;
		digitalWrite(LED_SDA, bit);
		shift();
	}
	store();
}