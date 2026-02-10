#pragma once

namespace BLE
{
	void setup(const char *serverName, const char *serviceUUID, const char *characteristicUUID);
	void loop();
}