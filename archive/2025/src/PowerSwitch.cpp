/*
 * PowerSwitch.cpp
 *
 *  Created on: 2018. nov. 2.
 *      Author: Tompi
 */

#include "PowerSwitch.h"

PowerSwitch::PowerSwitch() {
	// TODO Auto-generated constructor stub
}

PowerSwitch::~PowerSwitch() {
	// TODO Auto-generated destructor stub
}

void PowerSwitch::setPowerPin(int pin) {
	powerPin = pin;
	pinMode(powerPin, OUTPUT);
//	digitalWrite(powerPin, LOW);
}

bool PowerSwitch::isPowerPinSet() {
	return powerPin != -1;
}

void PowerSwitch::powerUp() {
	digitalWrite(powerPin, HIGH);
}
void PowerSwitch::powerDown() {
	digitalWrite(powerPin, LOW);
}
