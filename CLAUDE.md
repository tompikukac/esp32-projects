# ESP32 projects

## Purpose
This is the only repository for all of the owner's ESP32 work. It is a collection of independent projects that share
common code, not one product. New ESP32 projects are added here as new folders, not as separate repos.

## Development setup
- PlatformIO with the Arduino framework, in C++.
- Visual Studio Code is used for editing, compiling, uploading and debugging.
- Each project folder is its own PlatformIO project with its own `platformio.ini`, and is uploaded to a device separately.

## Layout
- `Common/`: code shared between projects. Not meant to be uploaded.
  - `lib/`: one folder per library, each with a `library.json`: `logger`, `deepsleep`, `internet`, `wifi`, `clock`,
    `display` (LED matrix), `oled`, `sensor`, `led` (status LED), `influx` (InfluxDB),
    `settings` (network addresses and I2C pins)
- `Temperature/`: sensor nodes that send readings to InfluxDB, shown in Grafana.
- `Sandbox/`: for trying out hardware and code on a device.
- `archive/`: old projects kept for reference, by year. Not built or maintained. `archive/2025` is `tesszt2`, the
  ESP8266 predecessor of Temperature.
- `Clock/`: LED matrix clock. No new features planned, but it must keep building.

Any change in `Common` must be compatible with every project that uses it (Temperature, Sandbox, Clock and future ones).
Update the projects in the same change if needed, and build all of them. Add new projects to `.githooks/pre-push`.

Projects use the shared libraries through `lib_extra_dirs = ../Common/lib` and include them by file name only, for example
`#include "logger.h"`. List the outside libraries they need in the project's `lib_deps`, using the groups from
`Common/versions.ini`.

Never `#include` a `.cpp` file. Small classes can live entirely in a `.h`; larger ones use `.h` + `.cpp`.

## Scope
- Active: Temperature, Sandbox, and future projects (displays, maybe others).
- Main goal: reliable temperature readings. Nodes placed side by side should differ by at most 0.2 °C. This is agreement
  between nodes, not accuracy against a true value; there is no reference thermometer.
- Nodes run on USB / mains power, so battery life is not a design goal.

## Working rules
- Ask for approval before any extensive work, including long investigations.
- Never remove code, files or libraries just because they look unused. Some are placeholders or kept for later. Ask first.
- Ask before uploading to a device.
- Never commit or print credentials.

## Commands (from the repo root)
- Build: `pio run -d Temperature`
- Upload the dev build: `pio run -d Temperature -t upload`, or the Upload button in VS Code. For testing on a board: it
  writes to the bucket `esp32-dev` and wakes every 30 s (`Temperature/src/environment.h`).
- Upload production to a real node: `./deploy-prod.sh`. It shows which device is connected and asks for confirmation.
  Any other upload of `prod` is refused by `Temperature/prod_guard.py`.
- Serial monitor: `pio device monitor -b 115200`
- Environments (`-e`): Temperature has `dev` (default) and `prod`; Clock, Sandbox and Common have one, named after the project.
  `tests` runs on the computer. `default_envs` in `platformio.ini` is used without `-e`; if it is missing, all of them are.

A `pre-push` git hook in `.githooks/` runs all tests and builds Temperature, Sandbox and Clock when code changed, and stops
the push if one fails. When only files in `config/nodes` changed, it runs just the tests.
Turn it on once per computer with `git config core.hooksPath .githooks`.

Platform and library versions are exact and live in one file, `Common/versions.ini`. Projects load it with
`extra_configs` and use the groups they need, such as `${versions.sensor_libs}`. Change versions only there. Keep helper
libraries first in each group, or PlatformIO downloads a second, newer copy.

Tests run on the computer, without a device: `./run-tests.sh` runs all of them, `pio test -d Common -e tests` only those
for `Common`. They need a C++ compiler on the computer (`xcode-select --install`). Tests are in `Common/test/test_<library>` and
`Temperature/test`. The stand-ins for the Arduino, ESP32 and sensor libraries are in `Common/test/fakes`. The Temperature
tests also check every file in `config/nodes`. LED, OLED and LED matrix have
no tests, because they only pass calls on to the hardware libraries.

## Temperature
- All work happens in `setup()`, which ends in deep sleep. `loop()` is unused.
- A normal wake reads the sensors before it turns Wi-Fi on, so the radio does not warm them. After a power-up, or without
  a stored config, Wi-Fi and the config download come first.
- Device config is `Temperature/config/nodes/<MAC without colons>.json`, applied on top of `default.json`.
- `Temperature/config/devices/` is the old format, for nodes that still run code from before 2026-12-26. Do not change or
  delete it until every node is upgraded (see `TODO.md`). Until then, make changes for those nodes there too.
- Devices download it from the `main` branch on GitHub at power-up or when none is stored, so pushing a config to `main`
  is a live change. Timer wakes use the copy stored on the device.
- `deviceName` is used for log messages. Each entry in `sensors` needs a `name` (its name in InfluxDB) and a `type`.
- To make sensors agree, set `temperatureOffset` (°C), `humidityOffset` (%) or `pressureOffset` (hPa) in the sensor's
  entry, for example `"temperatureOffset": -0.3`. They are added to its readings. This is the only place for offsets.
- One device can have several sensors if their I2C addresses differ. SHT30 and SHT40 both use 0x44.
- Keep JSON keys, stored preference keys and InfluxDB measurement/field names stable. Deployed devices and dashboards
  depend on them.
- `Temperature/Docker/` holds the InfluxDB and Grafana setup, including dashboards.

## Sensors
- SHT30, SHT40, BME280 and BME680, created by `createSensor()` in `Common/lib/sensor/sensor_factory.cpp`.
- To add one, subclass `TemperatureSensor`, then update `sensor_type.h` and the factory.
- I2C uses SDA=GPIO5 and SCL=GPIO6, set in `Common/lib/settings/i2c_pins.h`. Missing values are NaN.

## Local secret files (ignored by git)
- `secrets.h` in the repo root: Wi-Fi name and password, and the InfluxDB token, for all projects. Copy it from
  `secrets.h.example`. Projects find it through `${versions.secrets_flags}` in `build_flags`; use `#include "secrets.h"`.
- `Temperature/Docker/.env`: copy from `.env.example`. It stays next to `docker-compose.yml`, where Docker looks for it.
