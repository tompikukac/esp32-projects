#pragma once
#include <IPAddress.h>

// Addresses in the home network. Passwords and tokens go in secrets.h instead.
constexpr char INFLUX_URL[] = "http://192.168.1.111:8086";

// Used only by devices with a fixed IP address
const IPAddress ROUTER_ADDRESS(192, 168, 1, 1);
const IPAddress SUBNET_MASK(255, 255, 255, 0);
const IPAddress DNS_SERVER(8, 8, 8, 8);
