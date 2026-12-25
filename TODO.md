# TODO

Tasks are in no particular order.

## Shared libraries
- [x] Move shared code from `Common/src` into its own folders under `Common/lib`
- [x] Add a `library.json` to every library in `Common/lib`, listing its dependencies
- [x] Move the status LED and the general InfluxDB code into `Common`
- [ ] Discuss which other parts should move into `Common`
- [ ] Make the device config code general and move it to `Common`, once a second project needs it

## Header files
- [x] Give every class a header: `.h` only for clock, display and LED; `.h` + `.cpp` for internet and InfluxDB
- [x] Never `#include` a `.cpp` file (Clock still does; it is frozen and no longer builds)
- [ ] Rename `temperature_sensor calibration.h` (space in the name) and move its data into a `.cpp`

## Only the libraries each project needs
- [x] Point Temperature and Sandbox at `../Common/lib` only, not `../Common` as well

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
- [ ] Set up PlatformIO tests that run on the computer, without a device
- [ ] Test config parsing, sensor type names, calibration offsets and the InfluxDB message format

## Automatic builds
- [x] Check that Temperature and Sandbox both build today
- [x] Add a `pre-push` git hook in `.githooks/` that builds both and stops the push if one fails (skip it when no code or `platformio.ini` changed)
- [x] Turn the hook on with `git config core.hooksPath .githooks`, and note this in `CLAUDE.md`
- [ ] Optional, later: also build on GitHub after each push

## Temperature bugs
- [ ] Likely crash on first boot when no config is stored (`cfg->oled` in `main.cpp`)
- [ ] `wifi` is used before it is created
- [ ] InfluxDB errors such as 401 or 500 are treated as success, so readings are lost
- [ ] Stored config is ignored when GitHub is unreachable at power-up
- [ ] Slow config downloads can trigger the 60 s watchdog and cause a restart loop
- [ ] Log messages from devices with a space in their name are rejected
- [ ] Every wake waits up to 5 s for a serial connection

## Temperature accuracy (nodes agree within 0.2 °C)
- [ ] Run all nodes side by side and measure how much they differ
- [ ] Try reading the sensor before Wi-Fi is turned on, to reduce heating
- [ ] Power the sensor only while measuring, so it does not warm itself (needs the sensor wired to a switchable pin; see `PowerSwitch` in `archive/2025`)
- [ ] Support calibration offsets per device for all sensor types (only BME280 has them)
