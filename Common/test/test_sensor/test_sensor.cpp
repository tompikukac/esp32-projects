#include <unity.h>
#include <vector>
#include "sensor_factory.h"
#include "sensor_math.h"
#include "fake_sensor_chip.h"

void setUp() { fakeChip = FakeChip(); Wire = TwoWire(); fakeMillis() = 0; }
void tearDown() {}

// A sensor that returns the given samples one after the other.
class ScriptedSensor : public TemperatureSensor {
public:
  explicit ScriptedSensor(std::vector<TemperatureData> s, bool starts = true) : samples(s), starts(starts) {}
  size_t next = 0;
protected:
  bool beginImpl() override { return starts; }
  TemperatureData readImpl() override { return samples[next++ % samples.size()]; }
private:
  std::vector<TemperatureData> samples;
  bool starts;
};

static TemperatureData readOnce(ScriptedSensor s) { s.begin(); return s.read(); }
static float mean(std::vector<float> v) { return trimmedMean(v.data(), v.size()); }

// --- calculations ---

void test_sea_level_pressure() {
  TEST_ASSERT_FLOAT_WITHIN(0.01, 1013.25, seaLevelPressureHpa(101325, 0));
  TEST_ASSERT_FLOAT_WITHIN(0.1, 1013.25, seaLevelPressureHpa(100129.4, 100));  // standard atmosphere at 100 m
}

void test_trimmed_mean() {
  TEST_ASSERT_EQUAL_FLOAT(3, mean({1, 2, 3, 4, 5}));
  TEST_ASSERT_EQUAL_FLOAT(21, mean({21, 21, 80, 21, 21}));
  TEST_ASSERT_EQUAL_FLOAT(-4, mean({-5, -4, -3, -2, -30}));
  TEST_ASSERT_EQUAL_FLOAT(2, mean({1, 3}));
  TEST_ASSERT_EQUAL_FLOAT(4, mean({NAN, 2, NAN, 4, 6}));
  TEST_ASSERT_FLOAT_IS_NAN(mean({NAN, NAN}));
  TEST_ASSERT_FLOAT_IS_NAN(mean({}));
}

void test_offsets_are_added_but_missing_values_stay_missing() {
  TemperatureData r = TemperatureData(20, 50) + TemperatureData(0.5, NAN, 1);
  TEST_ASSERT_EQUAL_FLOAT(20.5, r.temperature);
  TEST_ASSERT_EQUAL_FLOAT(50, r.humidity);
  TEST_ASSERT_FLOAT_IS_NAN(r.pressure);
}

// --- what all sensors share ---

void test_read_averages_five_samples() {
  ScriptedSensor s({{20, 40}, {21, 41}, {22, 42}, {23, 43}, {60, 90}});
  s.begin();
  TemperatureData r = s.read();
  TEST_ASSERT_EQUAL_FLOAT(22, r.temperature);
  TEST_ASSERT_EQUAL_FLOAT(42, r.humidity);
  TEST_ASSERT_FLOAT_IS_NAN(r.pressure);
  TEST_ASSERT_EQUAL_UINT(5, s.next);
  TEST_ASSERT_EQUAL_UINT32(800, millis());
}

void test_read_survives_two_bad_samples() {
  TEST_ASSERT_EQUAL_FLOAT(21, readOnce(ScriptedSensor({{-100, 40}, {21, 40}, {}, {21, 40}, {21, 40}})).temperature);
}

void test_read_fails_with_three_bad_samples() {
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{21, 40}, {}, {}, {}, {21, 40}})).isValid());
}

void test_read_drops_impossible_values() {
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{-40.1, 40}})).isValid());
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{85.1, 40}})).isValid());
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{21, -1}})).isValid());
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{21, 101}})).isValid());
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{21, 40, 299}})).isValid());
  TEST_ASSERT_FALSE(readOnce(ScriptedSensor({{21, 40, 1101}})).isValid());
  TEST_ASSERT_TRUE(readOnce(ScriptedSensor({{-15, 100, 1000}})).isValid());
}

void test_read_adds_the_offset() {
  ScriptedSensor s({{20, 40}});
  s.begin();
  s.setOffsets(TemperatureData(-0.3));
  TEST_ASSERT_EQUAL_FLOAT(19.7, s.read().temperature);
}

void test_no_reading_when_not_started() {
  ScriptedSensor s({{20, 40}}, false);
  TEST_ASSERT_FALSE(s.begin());
  TEST_ASSERT_FALSE(s.isStarted());
  TEST_ASSERT_FALSE(s.read().isValid());
  TEST_ASSERT_EQUAL_UINT(0, s.next);
}

// --- sensor types ---

void test_type_names() {
  for (SensorType t : {SensorType::SHT30, SensorType::SHT40, SensorType::BME280, SensorType::BME680}) {
    TEST_ASSERT_TRUE(t == SensorTypeHelper::sensorTypeFromString(SensorTypeHelper::sensorTypeToString(t)));
  }
  TEST_ASSERT_TRUE(SensorType::Unknown == SensorTypeHelper::sensorTypeFromString("sht40"));
  TEST_ASSERT_TRUE(SensorType::Unknown == SensorTypeHelper::sensorTypeFromString(nullptr));
}

void test_factory_creates_the_right_sensor() {
  TEST_ASSERT_NOT_NULL(dynamic_cast<SHT30Sensor*>(createSensor(SensorType::SHT30, Wire)));
  TEST_ASSERT_NOT_NULL(dynamic_cast<SHT40Sensor*>(createSensor(SensorType::SHT40, Wire)));
  TEST_ASSERT_NOT_NULL(dynamic_cast<BME280Sensor*>(createSensor(SensorType::BME280, Wire)));
  TEST_ASSERT_NOT_NULL(dynamic_cast<BME680Sensor*>(createSensor(SensorType::BME680, Wire)));
  TEST_ASSERT_NULL(createSensor(SensorType::Unknown, Wire));
}

static void checkSensor(SensorType type, int address, bool hasPressure) {
  const char* name = SensorTypeHelper::sensorTypeToString(type);
  setUp();
  TemperatureSensor* s = createSensor(type, Wire);
  TEST_ASSERT_TRUE_MESSAGE(s->begin(), name);
  TEST_ASSERT_EQUAL_INT_MESSAGE(5, Wire.sda, name);
  TEST_ASSERT_EQUAL_INT_MESSAGE(6, Wire.scl, name);
  TEST_ASSERT_EQUAL_INT_MESSAGE(address, fakeChip.address, name);

  TemperatureData r = s->read();
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001, 21.5, r.temperature, name);
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001, 45, r.humidity, name);
  if (hasPressure) TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.01, seaLevelPressureHpa(98000), r.pressure, name);
  else TEST_ASSERT_TRUE_MESSAGE(isnan(r.pressure), name);

  fakeChip.readWorks = false;
  TEST_ASSERT_FALSE_MESSAGE(s->read().isValid(), name);

  setUp();
  fakeChip.beginFailures = -1;
  TEST_ASSERT_FALSE_MESSAGE(createSensor(type, Wire)->begin(), name);
}

void test_every_sensor_reads_and_reports_failures() {
  checkSensor(SensorType::SHT30, 0x44, false);
  checkSensor(SensorType::SHT40, 0, false);
  checkSensor(SensorType::BME280, 0x76, true);
  checkSensor(SensorType::BME680, 0x77, true);
}

void test_every_sensor_retries_when_starting() {
  for (SensorType type : {SensorType::SHT30, SensorType::SHT40, SensorType::BME280, SensorType::BME680}) {
    const char* name = SensorTypeHelper::sensorTypeToString(type);
    setUp();
    TEST_ASSERT_TRUE_MESSAGE(createSensor(type, Wire)->begin(), name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(1, fakeChip.beginCalls, name);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(0, millis(), "no delay when the first try works");

    setUp();
    fakeChip.beginFailures = 4;
    TEST_ASSERT_TRUE_MESSAGE(createSensor(type, Wire)->begin(), name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, fakeChip.beginCalls, name);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(800, millis(), name);

    setUp();
    fakeChip.beginFailures = 5;
    TEST_ASSERT_FALSE_MESSAGE(createSensor(type, Wire)->begin(), name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(5, fakeChip.beginCalls, name);
  }
}

void test_every_sensor_uses_its_offsets() {
  for (SensorType type : {SensorType::SHT30, SensorType::SHT40, SensorType::BME280, SensorType::BME680}) {
    for (bool beforeBegin : {true, false}) {
      setUp();
      TemperatureSensor* s = createSensor(type, Wire);
      if (beforeBegin) s->setOffsets(TemperatureData(-0.5, 2));
      s->begin();
      if (!beforeBegin) s->setOffsets(TemperatureData(-0.5, 2));
      TemperatureData r = s->read();
      TEST_ASSERT_FLOAT_WITHIN(0.001, 21, r.temperature);
      TEST_ASSERT_FLOAT_WITHIN(0.001, 47, r.humidity);
    }
  }
}

void test_start_attempts_and_delay_can_be_set() {
  fakeChip.beginFailures = -1;
  TEST_ASSERT_FALSE(createSensor(SensorType::SHT40, Wire)->begin(3, 50));
  TEST_ASSERT_EQUAL_INT(3, fakeChip.beginCalls);
  TEST_ASSERT_EQUAL_UINT32(100, millis());
  setUp();
  fakeChip.beginFailures = 1;
  TEST_ASSERT_FALSE(createSensor(SensorType::SHT40, Wire)->begin(1));
  TEST_ASSERT_EQUAL_UINT32(0, millis());
}

void test_bme680_measures_once_per_sample() {
  BME680Sensor s(Wire);
  s.begin();
  s.read();
  TEST_ASSERT_EQUAL_INT(5, fakeChip.measurements);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_sea_level_pressure);
  RUN_TEST(test_trimmed_mean);
  RUN_TEST(test_offsets_are_added_but_missing_values_stay_missing);
  RUN_TEST(test_read_averages_five_samples);
  RUN_TEST(test_read_survives_two_bad_samples);
  RUN_TEST(test_read_fails_with_three_bad_samples);
  RUN_TEST(test_read_drops_impossible_values);
  RUN_TEST(test_read_adds_the_offset);
  RUN_TEST(test_no_reading_when_not_started);
  RUN_TEST(test_type_names);
  RUN_TEST(test_factory_creates_the_right_sensor);
  RUN_TEST(test_every_sensor_reads_and_reports_failures);
  RUN_TEST(test_every_sensor_retries_when_starting);
  RUN_TEST(test_every_sensor_uses_its_offsets);
  RUN_TEST(test_start_attempts_and_delay_can_be_set);
  RUN_TEST(test_bme680_measures_once_per_sample);
  return UNITY_END();
}
