#include "Sensors.hpp"

using namespace Sensors;

static Config lastConfig;

static BMP581        bmp;
static ICM_20948_I2C icm;

static void log(String message)
{
	Serial.printf("[%lu] (Sensors) %s\n", millis(), message.c_str());
}

void Sensors::setup(Config config)
{
	lastConfig = config;

	Wire.begin(config.pinSDA, config.pinSCL);
	Wire.setClock(config.hzClockFreq);

	BMP::setup();
	ICM::setup();
}

void BMP::setup()
{
	bmp.beginI2C(BMP581_I2C_ADDRESS_DEFAULT);
}

BMP::Data BMP::read(bool *error)
{
	Data data = { 0, 0 };
	int8_t status = bmp.getSensorData(&data);
	*error = (status != BMP5_OK);
	return data;
}

BMP::Data BMP::read()
{
	bool error;
	return read(&error);
}

void ICM::setup()
{
	icm.begin(Wire);
}

ICM::Data ICM::read(bool *error)
{
	Data data;

	*error = !icm.dataReady();

	if (!*error)
	{
		icm.getAGMT();

		data.mag = Vec3(
			icm.magX(),
			icm.magY(),
			icm.magZ()
		);

		data.acc = Vec3(
			icm.accX(),
			icm.accY(),
			icm.accZ()
		);

		data.gyr = Vec3(
			icm.gyrX(),
			icm.gyrY(),
			icm.gyrZ()
		);
	}
	else
	{
		Sensors::setup(lastConfig);
	}

	return data;
}

ICM::Data ICM::read()
{
	bool error;
	return read(&error);
}