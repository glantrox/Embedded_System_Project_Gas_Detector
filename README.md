# Gas Detector — ESP32 DevKit V1 (30-pin) + Blynk

Monitors gas (MQ-2) and temperature/humidity (DHT22), shows them on a 16x2 I2C LCD,
runs a fan through a relay and sounds a buzzer on gas alarms, and reports to Blynk.
The local alarm never depends on the network.

## Layout

```
include/
  config.h            All pins, thresholds and timings. Tune the system here.
  secrets.h           Blynk + Wi-Fi credentials (gitignored; copy secrets.example.h)
lib/GasAlarm/         Decision logic. Pure C++, no Arduino → unit-tested on the computer
  GasClassifier       MQ-2 mV → NORMAL / WARN / DANGER, with hysteresis
  Hysteresis          On/off dead-band switch (temperature → fan)
  AlarmPolicy         Fan rule, buzzer beep patterns, mute latch
  Timing              PeriodicTimer, Warmup (millis() wrap-safe)
  DeviceState         Snapshot passed to the display, the log and the cloud
src/
  main.cpp            setup()/loop() only
  app/GasDetectorApp  Owns all modules; read → decide → act → show/publish
  drivers/            Hardware access: GasSensor, ClimateSensor (DHT22), DigitalOutput
  ui/StatusDisplay    LCD rendering
  net/CloudLink       Wi-Fi + Blynk (the only file that includes Blynk)
test/native/          Unity tests for lib/GasAlarm
```

Dependencies only point inwards: `app` uses `drivers`, `ui`, `net` and `GasAlarm`;
`GasAlarm` depends on nothing. To add a sensor, write a driver in `src/drivers/`,
add its fields to `DeviceState`, and wire it up in `GasDetectorApp`. To change the cloud,
replace `CloudLink`. Nothing else has to change.

## Pins

| Part | GPIO |
|---|---|
| MQ-2 AOUT (via 10k/20k divider) | 34 |
| DHT22 DATA | 4 |
| LCD SDA / SCL | 21 / 22 |
| Relay IN (fan) | 26 |
| Buzzer (through NPN transistor) | 25 |

## Commands

| Task | Command |
|---|---|
| Build firmware | `pio run` |
| Upload | `pio run -t upload` |
| Serial monitor | `pio device monitor` |
| Unit tests (on this computer, no board needed) | `pio test -e native` |

## Blynk setup

1. Create a template "Gas Detector" (hardware ESP32, connection WiFi) with these datastreams:

   | Pin | Name | Type | Widget |
   |---|---|---|---|
   | V0 | Gas | Integer 0–5000, mV | Gauge / Chart |
   | V1 | Temperature | Double, °C | Gauge / Chart |
   | V2 | Humidity | Double, % | Gauge / Chart |
   | V3 | Gas Status | Integer 0–2 (0 Normal, 1 Warn, 2 Danger) | Label / LED |
   | V4 | Fan | Integer 0–1 | LED |
   | V5 | Fan Override | Integer 0–1 | Switch |
   | V6 | Mute | Integer 0–1 | Button (Push mode) |

2. Add an event with code `gas_danger` and enable notifications.
3. Create a device from the template and put its template ID, name and auth token, plus
   your Wi-Fi name and password, in `include/secrets.h`. The ESP32 only supports 2.4 GHz Wi-Fi.

## Tuning

`GAS_WARN_MV` / `GAS_DANGER_MV` in `config.h` are starting guesses. Watch `gas_mV:` in the
serial monitor in clean air and near gas (an unlit lighter), then set the thresholds between
the two readings. If the fan behaves inverted, set `RELAY_ACTIVE_LOW = false`.
