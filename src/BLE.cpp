#include "BLE.hpp"

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

class CustomCallbacks : public BLECharacteristicCallbacks
{
	void onWrite(BLECharacteristic *characteristic) override
	{
		String value = characteristic->getValue().c_str();
		Serial.printf("Value: '%s'\n", value.c_str());
	}
};

void BLE::setup(const char *serverName, const char *serviceUUID, const char *characteristicUUID)
{
	BLEDevice::init(serverName);
	BLEServer *server = BLEDevice::createServer();
	BLEService *service = server->createService(serviceUUID);

	uint32_t flags = 0;
	flags |= BLECharacteristic::PROPERTY_READ;
	flags |= BLECharacteristic::PROPERTY_WRITE;
	flags |= BLECharacteristic::PROPERTY_NOTIFY;
	BLECharacteristic *characteristic = service->createCharacteristic(characteristicUUID, flags);

	characteristic->setCallbacks(new CustomCallbacks());
	service->start();

	BLEAdvertising *advertising = BLEDevice::getAdvertising();
	advertising->start();
}

void BLE::loop()
{
}