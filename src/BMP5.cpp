#include "BMP5.hpp"

static BMP581 pressureSensor;

#define BMP5_SENSOR_SDA_PIN 2
#define BMP5_SENSOR_SCL_PIN 1
#define BMP5_SENSOR_CLOCK_FREQ_HZ 400000

void BMP5::setup()
{
	Wire.begin(BMP5_SENSOR_SDA_PIN, BMP5_SENSOR_SCL_PIN);
	Wire.setClock(BMP5_SENSOR_CLOCK_FREQ_HZ);

	pressureSensor.beginI2C(BMP581_I2C_ADDRESS_DEFAULT);
}

BMP5::Data BMP5::read(bool *error)
{
	Data data = { 0, 0 };
	int8_t status = pressureSensor.getSensorData(&data);
	*error = (status != BMP5_OK);
	return data;
}

BMP5::Data BMP5::read()
{
	bool error;
	return read(&error);
}