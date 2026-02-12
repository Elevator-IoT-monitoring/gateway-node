#include "firebase.hpp"

FirebaseApp      firebase::app;
RealtimeDatabase firebase::db;
WiFiClientSecure firebase::sslClient;
AsyncClientClass firebase::asyncClient(sslClient);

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