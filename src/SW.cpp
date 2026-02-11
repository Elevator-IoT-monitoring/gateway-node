#include "SW.hpp"

#include <Arduino.h>

#define PIN_SWITCH_A 38
#define PIN_SWITCH_B 35

Press SW::A;
Press SW::B;

void SW::setup()
{
	pinMode(PIN_SWITCH_A, INPUT);
	pinMode(PIN_SWITCH_B, INPUT);
}

void SW::loop()
{
	A.update(digitalRead(PIN_SWITCH_A) == HIGH);
	B.update(digitalRead(PIN_SWITCH_B) == HIGH);
}