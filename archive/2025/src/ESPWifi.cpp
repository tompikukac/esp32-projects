#include "ESPWifi.h"

#include <ESP8266WiFi.h>

ESPWifi::ESPWifi() {
}

ESPWifi::~ESPWifi() {
}

void ESPWifi::setup(const char* _ssid, const char* _pass) {
	ssid = _ssid;
	pass = _pass;
}

boolean ESPWifi::connect() {
	if(debug) {
			Serial.println();

			// We start by connecting to a WiFi network
			Serial.print("Connecting to ");
			Serial.println(ssid);
		}
		WiFi.begin(ssid, pass);

		int retry = 0;
		while (WiFi.status() != WL_CONNECTED && retry < wifi_connect_retry) {
			delay(500);
			retry ++;
			if(debug) {
				Serial.print(".");
				Serial.print(retry);
			}
		}
		if(WiFi.status() != WL_CONNECTED) {
			return false;
		}

		if(debug) {
			Serial.print("Connected to ");
			Serial.println(ssid);
			Serial.print("IP address: ");
			Serial.println(WiFi.localIP());
		}
		return true;
}

void ESPWifi::disconnect() {

	WiFi.disconnect(true);
}

void ESPWifi::setDebugMode(bool isDebug) {
	debug = isDebug;
}


