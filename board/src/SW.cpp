#include "SW.hpp"

#include <Arduino.h>

#define SWITCH_A 38
#define SWITCH_B 35

Press SW::A;
Press SW::B;

void SW::update()
{
	A.update(digitalRead(SWITCH_A) == HIGH);
	B.update(digitalRead(SWITCH_B) == HIGH);
}