#pragma once

#include <stdint.h>

namespace LED
{
	void setup();
	void write(uint8_t mask);
}