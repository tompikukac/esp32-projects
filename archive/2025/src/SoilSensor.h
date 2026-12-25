
#ifndef ESPSOILSENSORSENSOR_H_
#define ESPSOILSENSORSENSOR_H_

#include "Arduino.h"

class SoilSensor {
public:
	struct SensorData {
		int soilHumidity;

		String toString() {
			return "humidity:" + String(soilHumidity);
		}
	};
	SoilSensor();
	virtual ~SoilSensor();
	void setup(int _dataPin, bool _invert, bool _is1V_Input);
	SoilSensor::SensorData collectAndAverageData(int samplesize, int msDelay);
	SoilSensor::SensorData collectData();
private:
	int dataPin;
	bool invert;
	bool is1V_Input;
};

#endif /* ESPSOILSENSORSENSOR_H_ */
