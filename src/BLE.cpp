#include "BLE.hpp"

struct CustomCallbacks : public BLECharacteristicCallbacks
{
	std::function<String()> readCallback;
	std::function<void(String)> writeCallback;

	CustomCallbacks(std::function<String()> readCallback, std::function<void(String)> writeCallback)
	{
		this->readCallback = readCallback;
		this->writeCallback = writeCallback;
	}

	void onRead(BLECharacteristic *characteristic) override
	{
		if (!readCallback) return;
		characteristic->setValue(readCallback().c_str());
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
	BLEDevice::setMTU(128);
	BLEServer *server = BLEDevice::createServer();
	BLEService *service = server->createService(serviceUUID);

	for (const CharacteristicConfig &config : configs)
	{
		uint32_t flags = 0;
		if (config.readCallback)
		{
			flags |= BLECharacteristic::PROPERTY_READ;
		}
		if (config.writeCallback)
		{
			flags |= BLECharacteristic::PROPERTY_WRITE;
		}
		BLECharacteristic *characteristic = service->createCharacteristic(config.UUID, flags);
		characteristic->setCallbacks(new CustomCallbacks(config.readCallback, config.writeCallback));
	}

	service->start();

	BLEAdvertising *advertising = BLEDevice::getAdvertising();
	advertising->addServiceUUID(serviceUUID);
	advertising->start();
}

void BLE::loop()
{
}