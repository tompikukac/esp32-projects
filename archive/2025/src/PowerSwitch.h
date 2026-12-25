/*
 * PowerSwitch.h
 *
 *  Created on: 2018. nov. 2.
 *      Author: Tompi
 */

#ifndef POWERSWITCH_H_
#define POWERSWITCH_H_

#include "Arduino.h"


class PowerSwitch {
	public:
		PowerSwitch();
		virtual ~PowerSwitch();
		void setPowerPin(int pin);
		void powerUp();
		void powerDown();
		bool isPowerPinSet();
	private:
		int powerPin = -1;
};

#endif /* POWERSWITCH_H_ */
