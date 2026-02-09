#include "firebase.hpp"

#define ENABLE_DATABASE
#include <FirebaseClient.h>

#include <WiFi.h>
#include <WiFiClientSecure.h>

static FirebaseApp      app;
static RealtimeDatabase db;
static AsyncResult      dbResult;
static WiFiClientSecure sslClient;
static AsyncClientClass asyncClient(sslClient);

void firebase::setup(const String &databaseURL)
{
	sslClient.setInsecure();
	NoAuth noAuth;
	initializeApp(asyncClient, app, getAuth(noAuth));
	app.getApp<RealtimeDatabase>(db);
	db.url(databaseURL);
}

void firebase::loop()
{
	app.loop();
}

String firebase::read(const String &route)
{
	return db.get<String>(asyncClient, route);
}

void firebase::write(const String &route, const String &value)
{
	db.set<String>(asyncClient, route, value);
}