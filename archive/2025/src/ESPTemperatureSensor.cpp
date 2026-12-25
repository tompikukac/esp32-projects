#include "ESPTemperatureSensor.h"
#include "Utils.cpp"

ESPTemperatureSensor::ESPTemperatureSensor() {

}

ESPTemperatureSensor::~ESPTemperatureSensor() {
}

void ESPTemperatureSensor::setupAutoDetect(int dataPin) {
  dht.setup(dataPin, DHTesp::AUTO_DETECT);
}

void ESPTemperatureSensor::setupDHT11(int dataPin) {
  dht.setup(dataPin, DHTesp::DHT11);
}

void ESPTemperatureSensor::setupDHT22(int dataPin) {
  dht.setup(dataPin, DHTesp::DHT22);
}


ESPTemperatureSensor::SensorData ESPTemperatureSensor::collectData() {
	SensorData data;
	data.humidity = dht.getHumidity();
	data.temperature = dht.getTemperature();
	return data;
}


ESPTemperatureSensor::SensorData ESPTemperatureSensor::collectAndAverageData(int samplesize, int msDelay) {
	float temperature[samplesize];
	float humidity[samplesize];

//	  Serial.print("Collecting DATA: ");
//	  Serial.println(dht.getMinimumSamplingPeriod() + msDelay);
	  for (int i = 0; i < samplesize; i++) {
	    delay(dht.getMinimumSamplingPeriod() + msDelay);
	    temperature[i] = dht.getTemperature();
	    humidity[i] = dht.getHumidity();
//	    Serial.print(" temp: ");
//	    Serial.print(temperature[i]);
//	    Serial.print(" hum: ");
//	    Serial.println(humidity[i]);
	  }
	  SensorData data;

	  data.humidity = calcAVG(humidity, samplesize);
	  data.temperature = calcAVG(temperature, samplesize);
	  return data;
}

