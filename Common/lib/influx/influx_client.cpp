#include "influx_client.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "logger.h"

InfluxClient::InfluxClient(const char* host, const char* org, const char* token)
  : _host(host), _org(org), _token(token) {}

boolean InfluxClient::isConnected() {
    if (WiFi.status() != WL_CONNECTED) {
        logger.println("WiFi not connected");
        return false;
    }
    return true;
}

boolean InfluxClient::write(const String& bucket, const String& lines) {
    if (!isConnected()) {
        return false;
    }

    HTTPClient http;
    String url = String(_host) + "/api/v2/write?org=" + _org + "&bucket=" + bucket + "&precision=s";
    http.begin(url);
    http.addHeader("Authorization", String("Token ") + _token);
    http.addHeader("Content-Type", "text/plain");

    int code = http.POST(lines);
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

boolean InfluxClient::sendLog(const String& message, const String& name) {
    if (!isConnected()) {
        return false;
    }

    logger.println(message);
    return write("esp32logs", buildLogPayload(message, name));
}

String InfluxClient::buildLogPayload(const String& message, const String& name) {
    String safe = message;
    safe.replace("\"", "\\\""); // escape quotes

    return "logs,name=" + name + " message=\"" + safe + "\"";
}
