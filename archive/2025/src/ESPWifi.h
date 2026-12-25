#ifndef ESPWIFI_H_
#define ESPWIFI_H_

//https://www.geekstips.com/arduino-time-sync-ntp-server-esp8266-udp/

#include <ESP8266WiFi.h>

class ESPWifi {
public:
	ESPWifi();
	virtual ~ESPWifi();
	void setup(const char* _ssid, const char* _pass);
	boolean connect();
	void disconnect();
	void setDebugMode(bool isDebug);

	const int wifi_connect_retry = 20;
	const int wifi_send_packet_retry = 10;
	const int wifi_udp_retry = 3;

private:
	const char* ssid;
	const char* pass;
	bool debug;
};

#endif /* ESPWIFI_H_ */
