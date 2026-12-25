#include "Arduino.h"

// #include <app_api.h>
#include "ESPTemperatureSensor.h"
#include "GraphiteSender.h"
#include "ESPWifi.h"
#include <ESP8266WiFi.h>
#include "SoilSensor.h"
#include "PowerSwitch.h"
#include "utils/Settings.h"
/* -------------------------------------------------   */
/*  
 - Settings.h irja le az eszkozt
 - #define USE_POWER_PIN D7 ad tapfeszultseget az erzekelonek
 - #define DHT_DATA_PIN D6 az adat portja

 Ha nem lehet kodot feltolteni: - le kell huzni a DHT szenzort

 UJ megoldas:
 A DHT szenzor kozvetlen mehet a GND-D4-D3 pinekbe. ilyenkor a setup:
 #define USE_POWER_PIN D4
 #define DHT_DATA_PIN D3

 A deep sleep miatt az RST es a D0 labakat ossze kell kotni
   */
/* -------------------------------------------------   */
// #define DEBUG
#define USE_WIFI
#define SEND_TO_GRAPHITE
#define USE_DHT_SENSOR
//#define USE_SOIL_SENSOR
#define USE_POWER_PIN D7 // D5 or D6 or D7
#define USE_SETUP_SLEEP_MS 3000

#ifdef DEBUG
	#define USE_DEEPSLEEP_SEC 10
	// #define USE_NORMAL_SLEEP_SEC 3
#else
	#define USE_DEEPSLEEP_SEC 300
	// #define USE_NORMAL_SLEEP_SEC 300
#endif

#ifdef USE_DHT_SENSOR
	#define DHT_MODULE_22
	//#define DHT_MODULE_11
	#define DHT_DATA_PIN D6 // D6, D4 or D7
#endif

#ifdef USE_SOIL_SENSOR
	#define SOIL_DATA_PIN A0
	#define SOIL_DATA_INVERT true
	#define IS_1V_INPUT true
#endif
/* -------------------------------------------------   */
/* -------------------------------------------------   */
/* -------------------------------------------------   */
/* -------------------------------------------------   */
#ifdef USE_POWER_PIN
	PowerSwitch powerSwitch;
#endif
#ifdef USE_DHT_SENSOR
	ESPTemperatureSensor DHTsensor;
#endif
#ifdef USE_SOIL_SENSOR
	SoilSensor soilSensor;
#endif
#ifdef USE_WIFI
	ESPWifi wifi;
#endif
#ifdef SEND_TO_GRAPHITE
	GraphiteSender graphite;
#endif

int n= 0;
/* -------------------------------------------------   */
/* --------------------SETUP------------------------   */
/* -------------------------------------------------   */
void setup() {
	  Serial.begin(115200);
	  Serial.setTimeout(2000);// Wait for serial to initialize.
	  while (!Serial) { }
	  Serial.println("");
	  Serial.println(" -SETUP- ");
#ifdef USE_POWER_PIN
	powerSwitch.setPowerPin(USE_POWER_PIN);
#endif

#ifdef USE_DHT_SENSOR

	#ifdef DHT_MODULE_11
		DHTSensor.setupDHT11(DHT_DATA_PIN);
	#elif defined(DHT_MODULE_22)
		DHTsensor.setupDHT22(DHT_DATA_PIN);
	#else
		sensor.setupAutoDetect(DHT_DATA_PIN);
	#endif
#endif
#ifdef USE_SOIL_SENSOR
	soilSensor.setup(SOIL_DATA_PIN, SOIL_DATA_INVERT, IS_1V_INPUT);
#endif

#ifdef SEND_TO_GRAPHITE
	graphite.setup(GRAPHITE_DEVICE_NAME);
#endif
#ifdef USE_WIFI
	wifi.setup(WIFI_USERNAME, WIFI_PASSWORD);
	#ifdef DEBUG
		wifi.setDebugMode(true);
	#endif
#endif
}


/* -------------------------------------------------   */
/* ---------------------LOOP------------------------   */
/* -------------------------------------------------   */
void loop() {
	Serial.print("H -");
	Serial.print(n++);

/**************Power Up*************/
#ifdef USE_POWER_PIN
	powerSwitch.powerUp();
#endif
/**************Power Up*************/
#ifdef USE_SETUP_SLEEP_MS
	#ifdef DEBUG
		Serial.print(" - setupdelay:");
		Serial.println(USE_SETUP_SLEEP_MS);
	#endif
	delay(USE_SETUP_SLEEP_MS);
#endif
#ifdef USE_DHT_SENSOR
//	ESPTemperatureSensor::SensorData sensorData = DHTsensor.collectAndAverageData(5, 100);
	ESPTemperatureSensor::SensorData sensorData = DHTsensor.collectData();
#endif
#ifdef USE_SOIL_SENSOR
	SoilSensor::SensorData soilSensorData = soilSensor.collectData();
//	SoilSensor::SensorData soilSensorData = soilSensor.collectAndAverageData(10, 50);
#endif
#ifdef USE_WIFI
	wifi.connect();
#endif
#ifdef SEND_TO_GRAPHITE
	graphite.connectUDP(GRAPHITE_IP, GRAPHITE_PORT);

	#ifdef USE_DHT_SENSOR
		graphite.sendDataUDP("temperature", String(sensorData.temperature));
		graphite.sendDataUDP("humidity", String(sensorData.humidity));
	#endif
	#ifdef USE_SOIL_SENSOR
		graphite.sendDataUDP("soil", String(soilSensorData.soilHumidity));
	#endif
	delay(500);
	graphite.disconnectUDP();
	delay(500);
#endif
#ifdef DEBUG
	#ifdef USE_DHT_SENSOR
		Serial.println("DHTData: " + sensorData.toString());
	#endif
	#ifdef USE_SOIL_SENSOR
		Serial.println("SoilData: " + soilSensorData.toString());
	#endif
#endif

#ifdef USE_WIFI
	wifi.disconnect();
#endif

/**************Power Down*************/
#ifdef USE_POWER_PIN
	powerSwitch.powerDown();
#endif
/**************Power Down*************/

#ifdef USE_NORMAL_SLEEP_SEC
	delay( USE_NORMAL_SLEEP_SEC * 1000);
#endif
#ifdef USE_DEEPSLEEP_SEC
	Serial.print("Deepsleeping: " );
	Serial.println(USE_DEEPSLEEP_SEC);
	delay(1000);
	ESP.deepSleep( USE_DEEPSLEEP_SEC * 1000000);
#endif
}
