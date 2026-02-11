#include "LED.hpp"

#include <Arduino.h>

#define PIN_LED_SDA  15
#define PIN_LED_SHCP 16
#define PIN_LED_STCP 17

static void shift()
{
	digitalWrite(PIN_LED_SHCP, LOW);
	digitalWrite(PIN_LED_SHCP, HIGH);
}

static void store()
{
	digitalWrite(PIN_LED_STCP, HIGH);
	digitalWrite(PIN_LED_STCP, LOW);
}

void LED::setup()
{
	pinMode(PIN_LED_SDA, OUTPUT);
	pinMode(PIN_LED_SHCP, OUTPUT);
	pinMode(PIN_LED_STCP, OUTPUT);
	write(0);
}

void LED::write(uint8_t mask)
{
	for (uint8_t bit_index = 0; bit_index < 8; bit_index++)
	{
		bool bit = (mask >> bit_index) & 1;
		digitalWrite(PIN_LED_SDA, bit);
		shift();
	}
	store();
}