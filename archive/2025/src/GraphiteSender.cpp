#include "GraphiteSender.h"

GraphiteSender::GraphiteSender() {
}

GraphiteSender::~GraphiteSender() {
}

void GraphiteSender::setup(const char* _nodename) {
	nodename = _nodename;
}

void GraphiteSender::connectUDP(IPAddress address, int port) {
	Udp.begin(port);
	Udp.beginPacket(address, port);
}

void GraphiteSender::disconnectUDP() {
	Udp.endPacket();
}

void GraphiteSender::sendDataUDP(String name, String value) {

	Udp.write(GRAPHITE_PREFIX);
	Udp.write(nodename);
	Udp.write(".");
	Udp.write(name.c_str());
	Udp.write(" ");
	Udp.write(value.c_str());
	Udp.write(" -1 \n\r\n");

	Serial.print("sending UDP: ");
	Serial.print(GRAPHITE_PREFIX);
	Serial.print(nodename);
	Serial.print(".");
	Serial.print(name);
	Serial.print(" ");
	Serial.print(value);
	Serial.print(" -1 \n");
}

