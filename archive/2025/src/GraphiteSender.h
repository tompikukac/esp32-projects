#ifndef GRAPHITESENDER_H_
#define GRAPHITESENDER_H_

#include "ESP8266Wifi.h"
#include <WiFiUdp.h>

#ifndef GRAPHITE_PREFIX
#define GRAPHITE_PREFIX "tompi.home."
#endif

class GraphiteSender {
public:
	GraphiteSender();
	virtual ~GraphiteSender();
	void setup(const char* _nodename);
	void connectUDP(IPAddress address, int port);
	void disconnectUDP();
	void sendDataUDP(String name, String value);
private:
	const char* nodename;
	WiFiUDP Udp;
};

#endif /* GRAPHITESENDER_H_ */
