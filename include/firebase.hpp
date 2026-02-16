#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#define ENABLE_DATABASE
#include <FirebaseClient.h>

namespace firebase
{
	extern FirebaseApp      app;
	extern RealtimeDatabase db;
	extern WiFiClientSecure sslClient;
	extern AsyncClientClass asyncClient;

	void setup(const String &databaseURL);
	void loop();

	template <typename T>
	T read(const String &route)
	{
		return db.get<T>(asyncClient, route);
	}

	template <typename T>
	bool write(const String &route, const T &value)
	{
		return db.set<T>(asyncClient, route, value);
	}
}