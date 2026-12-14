# Gas Safety Monitor — ESP32 + Blynk

Firmware for an ESP32 DevKit V1 that monitors combustible gas with an analog MQ
sensor and temperature/humidity with a DHT11. When gas or temperature crosses a
threshold, it switches on a relay-driven fan and sounds a buzzer. Readings,
status, and a manual fan override are available on a Blynk IoT dashboard.

The local alarm runs on the board itself, so it keeps working even when WiFi or
Blynk is down.

## Dashboard

The Blynk dashboard shows live gas, temperature, and humidity readings, the
current safety status, the fan state, and the manual fan switch.

![Blynk dashboard with gas, temperature, humidity, status, fan, and manual fan widgets](docs/blynk-dashboard.png)

## Features

- Gas and temperature alarm with configurable thresholds
- Relay-controlled fan and buzzer output
- Blynk telemetry (V0–V4) and manual fan switch (V5)
- Non-blocking main loop using `BlynkTimer`
- Offline-safe startup and automatic reconnect
- Credentials kept out of the repository via a git-ignored `secrets.h`

## Hardware

| Part | Notes |
| --- | --- |
| ESP32 DOIT DevKit V1 (30-pin) | Main controller |
| MQ-series gas sensor | Analog output, 5 V heater supply |
| DHT11 | Temperature and humidity |
| 1-channel relay module | Drives the fan |
| Buzzer | 2 kHz alarm tone |
| 5 V power supply | Enough current for the ESP32, relay, and sensor heater |

### Pinout

| Signal | ESP32 pin | Notes |
| --- | --- | --- |
| Gas sensor AOUT | GPIO34 | ADC1, input-only; raw range 0–4095 |
| DHT11 DATA | GPIO14 | 10 kΩ pull-up to 3.3 V recommended |
| DHT11 VCC | GPIO27 | Driven HIGH in firmware to power the sensor |
| Relay IN | GPIO25 | Active HIGH by default |
| Buzzer | GPIO26 | Tone 2000 Hz, 100 ms pulse on alarm |

### Wiring notes

- Connect all grounds together. The MQ sensor heater draws more current than
  the ESP32 3.3 V pin can supply, so power it from 5 V.
- GPIO34 is input-only, which is fine for the analog sensor.
- The DHT11 is powered from GPIO27 so the firmware can power-cycle it. If you
  wire VCC to 3.3 V permanently, keep `DHT_POWER_PIN` driven HIGH.
- If the relay turns on when it should be off, change `RELAY_ON` to `LOW` in
  `src/main.cpp`.

### Prototype

The current build on a breadboard: ESP32 DevKit V1, MQ gas sensor, DHT11, relay
module, buzzer, and the 5 V fan.

<img src="docs/product.jpg" alt="Breadboard prototype with ESP32, gas sensor, relay, buzzer, and fan" width="360">

## How it works

Every 2 seconds the firmware:

1. Reads the gas sensor (`analogRead`) and the DHT11.
2. Sets `danger` when gas is above `GAS_THRESHOLD` or temperature is above
   `TEMP_THRESHOLD`.
3. Turns the fan on and beeps the buzzer while in danger.
4. Outside danger, the fan follows the manual switch on Blynk V5.
5. Logs one line to the Serial Monitor and publishes values to Blynk when
   connected.

`GAS_THRESHOLD` is compared against the raw ADC value, not ppm. Watch the
serial output in clean air and near a gas source, then set the threshold
between the two readings.

## Project layout

```text
.
├── platformio.ini
├── README.md
├── BLYNK_SETUP.md          Dashboard and datastream setup
├── docs
│   ├── blynk-dashboard.png Dashboard screenshot
│   └── product.jpg       Breadboard prototype
└── src
    ├── main.cpp            Firmware
    ├── secrets.example.h   Credential template
    └── secrets.h           Local credentials (git-ignored)
```

## Getting started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or Core CLI)
- USB driver for the ESP32 board
- A 2.4 GHz WiFi network (the ESP32 cannot join 5 GHz networks)
- A Blynk IoT account and template — see [BLYNK_SETUP.md](BLYNK_SETUP.md)

### Setup

1. Clone the repository and open the folder in VS Code.
2. Create your local credentials file:

   ```powershell
   Copy-Item src/secrets.example.h src/secrets.h
   ```

   On macOS/Linux use `cp src/secrets.example.h src/secrets.h`.

3. Fill in `src/secrets.h` with your WiFi name/password and Blynk template ID,
   template name, and auth token.
4. Adjust `upload_port` in `platformio.ini` if your board is not on `COM7`.

### Build and flash

| Task | Command |
| --- | --- |
| Build | `pio run` |
| Upload | `pio run -t upload` |
| Serial monitor | `pio device monitor` |
| Build + upload + monitor | `pio run -t upload -t monitor` |

Expected serial output after flashing:

```text
Gas safety monitor started
Connecting to WiFi "your-ssid"
WiFi connected, IP: 192.168.1.50
Blynk connected
Gas: 812 | Temp: 28.4 C | Humidity: 61.0 % | SAFE
```

## Blynk datastreams

| Pin | Name | Type | Range | Access |
| --- | --- | --- | --- | --- |
| V0 | Gas | Integer | 0–4095 | Read only |
| V1 | Temperature | Double | 0–100 °C | Read only |
| V2 | Humidity | Double | 0–100 % | Read only |
| V3 | Status | String | – | Read only |
| V4 | Fan | Integer | 0–1 | Read only |
| V5 | Manual Fan | Integer | 0–1 | Read & Write |

Full console steps, widget suggestions, and troubleshooting are in
[BLYNK_SETUP.md](BLYNK_SETUP.md).

## Configuration

| Setting | Default | Location |
| --- | --- | --- |
| `GAS_THRESHOLD` | `1500` (raw ADC) | `src/main.cpp` |
| `TEMP_THRESHOLD` | `35.0` °C | `src/main.cpp` |
| `RELAY_ON` | `HIGH` | `src/main.cpp` |
| Sample interval | `2000` ms | `timer.setInterval(...)` in `setup()` |

The DHT11 needs at least 2 seconds between reads, so do not lower the interval
below 2000 ms.

## Troubleshooting

| Symptom | Likely cause |
| --- | --- |
| `WiFi not connected, running offline` | Wrong SSID/password, or a 5 GHz network |
| `Blynk not connected, retrying in background` | Wrong template ID or auth token, or no WiFi |
| `Invalid auth token` in Serial | Auth token does not belong to the template |
| `DHT read failed` | Missing pull-up, bad wiring, or sensor not powered |
| Fan works backwards | Set `RELAY_ON` to `LOW` |
| Dashboard stays empty | Datastream types or virtual pins do not match |
| Device goes offline after a while | Free-plan message quota; increase the sample interval |

## Limitations

- The gas reading is a raw ADC value, not a calibrated ppm measurement.
- The DHT11 is a low-cost sensor with roughly ±2 °C and ±5 % RH accuracy.
- This version has no LCD; readings are available on Serial and Blynk.
