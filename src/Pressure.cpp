#include "Pressure.hpp"

#include <SparkFun_BMP581_Arduino_Library.h>

static BMP581 pressureSensor;

#define PRESSURE_SENSOR_SDA_PIN 2
#define PRESSURE_SENSOR_SCL_PIN 1
#define PRESSURE_SENSOR_CLOCK_FREQ_HZ 400000

void Pressure::setup()
{
	Wire.begin(PRESSURE_SENSOR_SDA_PIN, PRESSURE_SENSOR_SCL_PIN);
	Wire.setClock(PRESSURE_SENSOR_CLOCK_FREQ_HZ);

	pressureSensor.beginI2C(BMP581_I2C_ADDRESS_DEFAULT);
}

float Pressure::read()
{
	bool error;
	return Pressure::read(&error);
}

float Pressure::read(bool *error)
{
	bmp5_sensor_data pressureSensorData = { 0, 0 };
	int8_t status = pressureSensor.getSensorData(&pressureSensorData);
	*error = (status != BMP5_OK);
	return pressureSensorData.pressure;
}