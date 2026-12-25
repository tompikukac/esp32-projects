#include "SoilSensor.h"
#include "Utils.cpp"

SoilSensor::SoilSensor() {

}

SoilSensor::~SoilSensor() {
}

void SoilSensor::setup(int _dataPin, bool _invert, bool _is1V_Input) {
  dataPin = _dataPin;
  invert = _invert;
  is1V_Input = _is1V_Input;
}

SoilSensor::SensorData SoilSensor::collectData() {
	SensorData data;
	data.soilHumidity = analogRead(dataPin);
	if(is1V_Input) {
		data.soilHumidity = 3.2 * data.soilHumidity;
	}
	if(invert) {
		data.soilHumidity = 1024 - data.soilHumidity;
	}
	return data;
}


SoilSensor::SensorData SoilSensor::collectAndAverageData(int samplesize, int msDelay) {
	float humidity[samplesize];
	for (int i = 0; i < samplesize; i++) {
	delay(msDelay);
	humidity[i] = analogRead(dataPin);
	//	    Serial.print(" hum: ");
	//	    Serial.println(humidity[i]);
	}
	SensorData data;
	data.soilHumidity = calcAVG(humidity, samplesize);
			if(invert) {
		data.soilHumidity = 1024 - data.soilHumidity;
	}
	return data;
}

