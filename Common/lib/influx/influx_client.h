#pragma once
#include <Arduino.h>

// Sends data to InfluxDB 2. Projects build their own data lines, see
// Temperature/src/influxdb_controller.h for an example.
class InfluxClient {
public:
  InfluxClient(const char* host, const char* org, const char* token, const char* logBucket = "esp32logs");

  // Writes one or more lines in InfluxDB line protocol.
  // Returns true only if InfluxDB confirmed that the data was stored.
  boolean write(const String& bucket, const String& lines);

  // Writes a log message to the log bucket.
  boolean sendLog(const String& message, const String& name);

protected:
  // Also logs a message when Wi-Fi is not connected.
  boolean isConnected();

  // Escapes characters that have a special meaning in tag values, such as spaces in names.
  static String escapeTag(const String& value);

private:
  const char* _host;
  const char* _org;
  const char* _token;
  const char* _logBucket;

  String buildLogPayload(const String& message, const String& name);
};
