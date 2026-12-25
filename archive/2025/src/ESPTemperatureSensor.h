
#ifndef ESPTEMPERATURESENSOR_H_
#define ESPTEMPERATURESENSOR_H_

#include "Arduino.h"
#include "DHTesp.h"

class ESPTemperatureSensor {
public:
	struct SensorData {
		float temperature;
		float humidity;

		String toString() {
			return "temperature: " + String(temperature) + " | humidity:" + String(humidity);
		}
	};
	ESPTemperatureSensor();
	virtual ~ESPTemperatureSensor();
	void setupAutoDetect(int dataPin);
	void setupDHT11(int dataPin);
	void setupDHT22(int dataPin);
	ESPTemperatureSensor::SensorData collectAndAverageData(int samplesize, int msDelay);
	ESPTemperatureSensor::SensorData collectData();
private:
	DHTesp dht;


};

#endif /* ESPTEMPERATURESENSOR_H_ */
