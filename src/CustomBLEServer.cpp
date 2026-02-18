#include "CustomBLEServer.hpp"

#define MAXIMUM_TRANSMISSION_UNIT_SIZE_IN_BYTES 128

static void log(String message)
{
	Serial.printf("[%lu] (CustomBLEServer) %s\n", millis(), message.c_str());
}

struct ServerCallbacks : public BLEServerCallbacks
{
	void onConnect(BLEServer *server) override
	{
		log("Client connected.");
	}

	void onDisconnect(BLEServer *server) override
	{
		log("Client disconnected.");
		BLEDevice::startAdvertising();
	}
};

struct CharacteristicCallbacks : public BLECharacteristicCallbacks
{
	std::function<String()> readCallback;
	std::function<void(String)> writeCallback;

	CharacteristicCallbacks(std::function<String()> readCallback, std::function<void(String)> writeCallback)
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

void CustomBLEServer::setup(const char *serverName, const char *serviceUUID, const std::vector<CharacteristicConfig> configs)
{
	BLEDevice::init(serverName);
	BLEDevice::setMTU(MAXIMUM_TRANSMISSION_UNIT_SIZE_IN_BYTES);
	BLEServer *server = BLEDevice::createServer();
	server->setCallbacks(new ServerCallbacks());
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
		characteristic->setCallbacks(new CharacteristicCallbacks(config.readCallback, config.writeCallback));
	}

	service->start();

	BLEAdvertising *advertising = BLEDevice::getAdvertising();
	advertising->addServiceUUID(serviceUUID);
	advertising->start();
}

void CustomBLEServer::loop()
{
}