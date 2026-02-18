#pragma once

#include <SparkFun_BMP581_Arduino_Library.h>
#include <ICM_20948.h>

#include "Vec3.hpp"

namespace Sensors
{
	struct Config
	{
		int pinSDA;
		int pinSCL;
		int hzClockFreq;
	};

	void setup(Config config = { 2, 1, 400000 });
	void loop();

	namespace BMP
	{
		typedef bmp5_sensor_data Data;

		void setup();
		Data read(bool *error);
		Data read();
	}

	namespace ICM
	{
		struct Data
		{
			Vec3 acc; // acceleration      Unit: milli g's
			Vec3 gyr; // gyro              Unit: degrees per second
			Vec3 mag; // magnetic field    Unit: micro teslas
		};

		void setup();
		Data read(bool *error);
		Data read();
	}
}