#pragma once

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

namespace CustomBLEServer
{
	struct CharacteristicConfig
	{
		const char *UUID = "";
		std::function<String()> readCallback = nullptr;
		std::function<void(String)> writeCallback = nullptr;
	};

	void setup(const char *serverName, const char *serviceUUID, const std::vector<CharacteristicConfig> configs);
	void loop();
}