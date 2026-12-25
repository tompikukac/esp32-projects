#include <Arduino.h>

#include "wifi_controller.h"
#include "internet_services.h"
#include "clock.h"
#include "deepsleep.h"
#include "parola_display.h"


#define MAX_DEVICES 4
#define DATA_PIN  23   // DIN
#define CLK_PIN   18   // CLK
#define CS_PIN    5    // CS
ParolaDisplay myDisplay(DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);


#define LED 2
#define TIME_UPDATE_MS (60UL * 60 * 1000)  // 1 hour
InternetServices net;
Clock clockObj;
WifiController* wifi;
DeepSleep deepSleep;

bool updateTime() {
  struct tm now;
  if (!net.getTime(now)) return false;
  clockObj.setTime(now);
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED,OUTPUT);
  Serial.println("WiFi connecting...");
  wifi = new WifiController();

  if (wifi->connect()) {
    Serial.println("WiFi connected!");
    Serial.println(WiFi.localIP());

    if (!updateTime()) {
      Serial.println("No network time, trying again");
      deepSleep.sleep(0,5);
    }
    Serial.println(clockObj.toStringHMS());


    myDisplay.begin();
    myDisplay.setBrightness(1);

  } else {
      Serial.println("WiFi connection failed");
      deepSleep.sleep(0,5);
  }
}

void loop() {
  if (clockObj.needsUpdate(TIME_UPDATE_MS)) {
    updateTime();  // keeps the old time if it fails
  }

  delay(1500);
  digitalWrite(LED,HIGH);
  // myDisplay.setText(clockObj.toStringHM(' ').c_str());
  // myDisplay.update();
  delay(1500);
  digitalWrite(LED,LOW);
  Serial.println(clockObj.toStringHMS());
  Serial.println(clockObj.toStringHM());

  myDisplay.setText(clockObj.toStringHM().c_str());
  myDisplay.update();

  // deepSleep.sleep(0,20);
}