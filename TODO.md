# TODO

Tasks are in no particular order.

## Shared libraries
- [x] Move shared code from `Common/src` into its own folders under `Common/lib`
- [x] Add a `library.json` to every library in `Common/lib`, listing its dependencies
- [x] Move the status LED and the general InfluxDB code into `Common`
- [x] Discuss which other parts should move into `Common`
- [x] Keep platform and library versions in one shared file, `Common/versions.ini`
- [x] Keep the Wi-Fi details and InfluxDB token in one file in the repo root, `secrets.h`, ignored by git
- [x] Put the InfluxDB address, router address and DNS server in one shared settings file
- [x] Define the I2C pins (SDA 5, SCL 6) once, instead of in all four sensors and the OLED
- [x] Sea-level pressure: one shared function, `sensor_math.h`, instead of a copy in BME280 and BME680
- [x] Averaging (`calcAVG`): goes into the shared `TemperatureSensor` class, see "Temperature accuracy"
- [x] Growing retry delay: write it in `Common` next to deep sleep, see "Temperature bugs"
- [x] Device config: decided to leave it in Temperature

## Header files
- [x] Give every class a header: `.h` only for clock, display and LED; `.h` + `.cpp` for internet and InfluxDB
- [x] Never `#include` a `.cpp` file
- [x] Rename `temperature_sensor calibration.h` (space in the name) and move its data into a `.cpp`

## Only the libraries each project needs
- [x] Point Temperature, Sandbox and Clock at `../Common/lib` only, not `../Common` as well

## Versions
- [x] Set an exact ESP32 platform version in each active `platformio.ini` (6.5.0 is installed now)
- [x] Set exact library versions instead of `^` ranges

## Passwords
- [x] Stop tracking `Common/lib/wifi/wifi_config.cpp`, keep the local copy, and fix the path in `Common/.gitignore`
- [x] Make `wifi_config.cpp.example` a usable template
- [x] Move the passwords in `Temperature/Docker/docker-compose.yml` to `.env`, and add the keys to `.env.example`

## Password changes (owner, later)
- [ ] Change the Wi-Fi password and upload to all devices again
- [ ] Change the InfluxDB and Grafana passwords
- [ ] Add `INFLUXDB_ADMIN_PASSWORD` and `GRAFANA_ADMIN_PASSWORD` to `.env` on the NAS before restarting Docker there
- [ ] Create a write-only InfluxDB token for the devices (they use the admin token now)

## Tests
Tests run on the computer, without a device. Small fakes stand in for the Arduino, Wi-Fi, web and sensor libraries. They check our own logic, not real hardware, timing or accuracy.
- [x] Add a dev build of Temperature with its own InfluxDB bucket, `esp32-dev`
- [ ] Owner: create the bucket on the NAS: add the two passwords to `.env` (see "Password changes"), `git pull`, then run `compose-up.sh`
- [ ] Later, when a device is available: run the dev build of Temperature on a real node and check Wi-Fi, config download, sensor reading, sending and sleep over a few wakes. None of the 2026 cleanup has run on a device yet
- [x] Owner: install Apple's command line tools (`xcode-select --install`), needed to compile the tests
- [x] Set up the tests in `Common/test`, run with `pio test -d Common -e tests`
- [x] influx: message format, names with spaces, 204 is success, 401 and 500 are failures, no Wi-Fi
- [x] sensor: calibration offsets, missing values, sensor type names, creating the right sensor, BME680 measures only once
- [x] internet: number of attempts, failed and empty downloads, watchdog reset before each attempt
- [x] Temperature config: reading the JSON, and using the stored config when a download fails
- [x] wifi: fixed or automatic address, 15 s timeout, device ID format
- [x] clock: time calculation and formatting
- [x] deepsleep, logger, Temperature's InfluxDB message, and all device config files in `Temperature/config/devices`
- [x] Run the tests in the `pre-push` hook, also when only a device config changed

## Automatic builds
- [x] Check that Temperature and Sandbox both build today
- [x] Add a `pre-push` git hook in `.githooks/` that builds both and stops the push if one fails (skip it when no code or `platformio.ini` changed)
- [x] Turn the hook on with `git config core.hooksPath .githooks`, and note this in `CLAUDE.md`

## Temperature bugs
- [x] Likely crash on first boot when no config is stored (`cfg->oled` in `main.cpp`)
- [x] `wifi` is used before it is created
- [x] InfluxDB errors such as 401 or 500 are treated as success, so readings are lost
- [x] Stored config is ignored when GitHub is unreachable at power-up
- [x] Slow config downloads can trigger the 60 s watchdog and cause a restart loop
- [x] Log messages from devices with a space in their name are rejected
- [x] After a failure, wait longer each time (10 s, 20 s, 40 s, up to the normal sleep time) instead of always 10 s, so a lasting error does not keep the board warm
- [x] "Force loading config" is always logged as `default-device`. Use the stored name, or the device ID if there is none
- [x] "WiFi connection failed" is sent over the Wi-Fi that just failed, so it is always lost. Remember the failure and send it after the next successful connection
- [x] A failed reading is always logged as "BME280 read failed". Log the actual sensor type
- [x] BME680 measures twice per reading: `readPressure()` starts a new measurement. Use `bme.pressure` from the first one, which measures temperature, pressure and humidity together. Not caused by warm-up: only the gas heater warms the sensor, and it is off. If gas readings are turned on later, read the temperature before turning the heater on
- [x] If Wi-Fi fails at power-up, the new config is not downloaded until the next restart. Remember the download and do it on the next wake with Wi-Fi

## Clock bugs (in `Common`)
- [x] If the network time cannot be loaded, `getTime()` returns random values and Clock shows a wrong time. Report the failure and try again
- [x] Clock gets the time only once, at start. It drifts, and jumps to a wrong time after about 49.7 days, when `millis()` starts again from 0. Get the time again regularly, now once an hour

## Upgrade all devices to the new config format
New code reads `Temperature/config/nodes`, old code reads `Temperature/config/devices`. Push `config/nodes` to `main` before uploading, or the device finds no config.
- [ ] Upload the new code to each device with `./deploy-prod.sh`, and check that its readings arrive under the same name as before:
  - [ ] Nappali
  - [ ] Haloszoba ablak
  - [ ] Haloszoba
  - [ ] Kert (BME280: note the chip ID, see "Temperature accuracy")
  - [ ] Furdoszoba
  - [ ] PC
  - [ ] Kamra
  - [ ] Vera
  - [ ] test-device-1
  - [ ] test-device-Foxtrot
- [ ] When all are done: delete the old configs in `Temperature/config/devices`, and their note in `CLAUDE.md`
- [ ] Two sensors of the same type on one device (such as two SHT40): add optional `sda` and `scl` pins per sensor, when there is a board to test

## Temperature execution time
Goal: shorter wakes, so the board warms up less and readings are more accurate. A normal wake now has about 11 s of fixed waiting, plus the time to connect and send.
- [x] Log how long each stage takes: one `Timing:` line in the serial output before every sleep
- [ ] Read the `Timing:` lines of a few wakes on a real device, before shortening the waits
- [ ] Start and serial waits (2 s + up to 5 s on every normal wake). They are there on purpose: without them a failing node wakes and sleeps again too fast for VS Code to upload new code. So do not just shorten them:
  - [ ] Detect whether a computer is connected (a computer sends a USB signal every millisecond, a charger does not). Write it in `Common`
  - [ ] Test the detection on a device: computer with and without the serial monitor open, charger, and a computer that is asleep
  - [ ] Power-up, replug or reset: keep today's long wait (12-17 s), with a computer or a charger
  - [ ] Normal wake with a computer: wait at least as long as today, so an upload can start
  - [ ] Normal wake on a charger: no start or serial wait. Saves up to about 7 s
  - [ ] Check on a device that uploading still works while the node keeps failing
  - Emergency way in, works with any code: hold BOOT while pressing reset or plugging in
- [ ] Wi-Fi: 2 s wait after connecting. Try without it
- [ ] End: about 1.7 s for LED blinking, disconnecting and going to sleep. This is after the measurement, so it matters least

## Temperature accuracy (nodes agree within 0.2 °C)
- [ ] Run all nodes side by side and measure how much they differ
- [x] Read the sensors before Wi-Fi is turned on, to reduce heating. Only after a power-up, or without a stored config, Wi-Fi and the config download come first
- [ ] Check on a device how much this helps. Do the side-by-side comparison only with devices that have this code
- [ ] Power the sensor only while measuring, so it does not warm itself (needs the sensor wired to a switchable pin; see `PowerSwitch` in `archive/2025`)
- [x] Support calibration offsets for all sensor types, per sensor in the device config
- [ ] Set the offsets in `Temperature/config/nodes` after the side-by-side comparison
- [ ] Find the devices with these two BME280 chips (the new code prints `BME280 chip ID` in the serial output), and add the values to the sensor in `Temperature/config/nodes`. Do this when uploading to the device, because the new code no longer has these corrections. `Kert` is probably one of them:

  | Chip ID | Temperature | Humidity | Pressure |
  |---|---|---|---|
  | 3896736704 | +0.15 °C | +9.0 % (check, unusually high) | -0.5 hPa |
  | 3049729653 | +0.05 °C | -0.1 % | -0.38 hPa |

### Lost from the old BME280 code (`Temperature/src/bme280_sensor.*`)
Suggestion: add these once in the shared `TemperatureSensor` class, so all four sensor types get them.
- [x] Averaging: `read()` takes several samples and averages them without the highest and lowest (see `calcAVG` in `archive/2025/src/Utils.cpp`). The old code averaged 5 samples, 1 s apart; the shared version takes 5, 0.2 s apart
- [x] Range checks: drop impossible values. The old limits were -40 to 85 °C, 0 to 100 % and 300 to 1100 hPa. At least 3 of 5 samples must be good
- [x] Start retries: `begin()` tries up to 5 times, for all sensors

### Possible BME280 problem (confirm on a device)
- [ ] The reading is probably taken before the first measurement with our settings (8x averaging, filter X4) is finished, so it comes from the library's startup settings (16x, no filter). The filter also has no effect with one reading per wake.
  - Check: on one device, compare a reading taken right after `begin()` with one taken 100 ms later
  - Suggestion: wait about 100 ms after `setSampling()`, or use forced mode (`MODE_FORCED` with `takeForcedMeasurement()`), which waits for a new measurement each time and lets the sensor sleep in between, so it warms up less. Turn the filter off and use the shared averaging instead
