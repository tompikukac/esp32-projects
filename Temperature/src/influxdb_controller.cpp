#include "influxdb_controller.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "logger.h"

InfluxController::InfluxController(const char* host, const char* org, const char* bucket, const char* token)
  : _host(host), _org(org), _bucket(bucket), _token(token) {}

boolean InfluxController::send(const TemperatureData& data, const String& name) {
    if (WiFi.status() != WL_CONNECTED) {
        logger.println("WiFi not connected");
        return false;
    }

    HTTPClient http;
    String url = String(_host) + "/api/v2/write?org=" + _org + "&bucket=" + _bucket + "&precision=s";
    http.begin(url);
    http.addHeader("Authorization", String("Token ") + _token);
    http.addHeader("Content-Type", "text/plain");

    String payload = buildPayload(data, name);
    logger.println("Sending to InfluxDB: " + payload);

    int code = http.POST(payload);
    if (code > 0) {
        logger.printf("InfluxDB response: %d\n", code);
        http.end();
        return true;
    } else {
        logger.printf("InfluxDB POST error: %s\n", http.errorToString(code).c_str());
        http.end();
        return false;
    }
}

boolean InfluxController::sendLog(const String& message, const String& name) {
    if (WiFi.status() != WL_CONNECTED) {
        logger.println("WiFi not connected");
        return false;
    }

    logger.println(message);

    HTTPClient http;
    String url = String(_host) + "/api/v2/write?org=" + _org + "&bucket=esp32logs&precision=s";

    http.begin(url);
    http.addHeader("Authorization", String("Token ") + _token);
    http.addHeader("Content-Type", "text/plain");

    String payload = buildLogPayload(message, name);

    int code = http.POST(payload);
    if (code > 0) {
        logger.printf("InfluxDB log response: %d\n", code);
        http.end();
        return true;
    } else {
        logger.printf("InfluxDB POST error: %s\n", http.errorToString(code).c_str());
        http.end();
        return false;
    }
}

String InfluxController::buildPayload(const TemperatureData& data, const String& name) {
    String safeName = name;
    safeName.replace(" ", "\\ ");
    String payload = "environment,name=" + safeName;
    bool firstField = true;

    if (!isnan(data.temperature)) {
        payload += (firstField ? " " : ",");
        payload += "temperature=" + String(data.temperature, 2);
        firstField = false;
    }

    if (!isnan(data.humidity)) {
        payload += (firstField ? " " : ",");
        payload += "humidity=" + String(data.humidity, 2);
        firstField = false;
    }

    if (!isnan(data.pressure)) {
        payload += (firstField ? " " : ",");
        payload += "pressure=" + String(data.pressure, 2);
        firstField = false;
    }

    if (!isnan(data.gas_resistance)) {
        payload += (firstField ? " " : ",");
        payload += "gas=" + String(data.gas_resistance, 2);
        firstField = false;
    }

    return payload;
}

String InfluxController::buildLogPayload(const String& message, const String& name) {
    String safe = message;
    safe.replace("\"", "\\\""); // escape quotes

    return "logs,name=" + name + " message=\"" + safe + "\"";
}
