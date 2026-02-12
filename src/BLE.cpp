#include "BLE.hpp"

struct CustomCallbacks : public BLECharacteristicCallbacks
{
	std::function<void(String)> writeCallback;

	CustomCallbacks(std::function<void(String)> writeCallback)
	{
		this->writeCallback = writeCallback;
	}

	void onWrite(BLECharacteristic *characteristic) override
	{
		if (!writeCallback) return;
		writeCallback(characteristic->getValue().c_str());
	}
};

void BLE::setup(const char *serverName, const char *serviceUUID, const std::vector<CharacteristicConfig> configs)
{
	BLEDevice::init(serverName);
	BLEServer *server = BLEDevice::createServer();
	BLEService *service = server->createService(serviceUUID);

	for (const CharacteristicConfig &config : configs)
	{
		uint32_t flags = 0;
		if (config.writeCallback)
		{
			flags |= BLECharacteristic::PROPERTY_WRITE;
		}
		BLECharacteristic *characteristic = service->createCharacteristic(config.UUID, flags);
		characteristic->setCallbacks(new CustomCallbacks(config.writeCallback));
	}

	service->start();

	BLEAdvertising *advertising = BLEDevice::getAdvertising();
	advertising->addServiceUUID(serviceUUID);
	advertising->start();
}

void BLE::loop()
{
}