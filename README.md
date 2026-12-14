# Gas Safety Monitor — ESP32 + Blynk

Firmware for an ESP32 DevKit V1 that monitors combustible gas with an analog MQ-2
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

### Components

| No | Component | Qty | Notes |
| --- | --- | --- | --- |
| 1 | ESP32 DOIT DevKit V1 (30-pin) | 1 | CP210x USB chip |
| 2 | MQ-2 gas sensor module | 1 | VCC, GND, DO, AO pins |
| 3 | DHT11 3-pin module | 1 | Blue sensor |
| 4 | 1-channel relay module | 1 | S, +, − pins; NO, COM, NC terminals |
| 5 | 5 V DC fan | 1 | Red and black wires |
| 6 | Passive buzzer | 1 | Needs a `tone()` signal |
| 7 | 10 kΩ resistor | 2 | Voltage divider for the MQ-2 AO pin |
| 8 | Breadboard | 1 | Power rails split in the middle |
| 9 | Jumper wires | as needed | |
| 10 | Micro-USB data cable | 1 | Power and upload |

### Pinout

| ESP32 pin | Direction | Connects to | Notes |
| --- | --- | --- | --- |
| VIN | Power out | + rail | 5 V from USB |
| GND | Ground | − rail | Common ground |
| D34 | Analog input | Voltage divider midpoint | ADC1, input-only; still usable with WiFi |
| D27 | Output | DHT11 + | Driven HIGH as a 3.3 V supply |
| D14 | Data input | DHT11 OUT | |
| D25 | Output | Relay S | HIGH = relay active |
| D26 | Output | Buzzer + | 2000 Hz tone, 100 ms pulse |

### Prototype

The current build on a breadboard: ESP32 DevKit V1, MQ-2 gas sensor, DHT11,
relay module, buzzer, and the 5 V fan.

<img src="docs/product.jpg" alt="Breadboard prototype with ESP32, gas sensor, relay, buzzer, and fan" width="360">

## Wiring

> **Warning:** always unplug the USB cable before moving wires.

### 1. Power rails

1. VIN to the + rail (red).
2. GND to the − rail (blue).
3. Bridge the top + rail to the bottom + rail.
4. Bridge the top − rail to the bottom − rail.

The rail line is split in the middle of the breadboard, so the two halves are
not connected by default. Never connect the + rail directly to the − rail.

All modules share the same ground. The MQ-2 heater, relay, and fan run from the
5 V rail; the ESP32 3.3 V pin cannot supply them.

### 2. MQ-2

| MQ-2 pin | Connection |
| --- | --- |
| VCC | + rail |
| GND | − rail |
| AO | Voltage divider |
| DO | Not used |

Each module pin must sit in a different breadboard row.

### 3. Analog voltage divider

The MQ-2 AO output can reach 5 V, but the ESP32 ADC accepts at most 3.3 V. Two
10 kΩ resistors halve the voltage before it reaches D34.

```text
MQ-2 AO ---- [R1 10k] ----+---- D34
                          |
                        [R2 10k]
                          |
                        − rail
```

One end of R1, the wire to D34, and one end of R2 sit on the same row. At 5 V on
AO, D34 sees 2.5 V (about 3100 raw counts), which is safe for the ESP32.

A 10 kΩ resistor is brown-black-orange-gold (4-band) or
brown-black-black-red-brown (5-band). Resistors have no polarity.

### 4. DHT11

| Module pin | Connection |
| --- | --- |
| + / VCC | D27 |
| OUT / DATA | D14 |
| − / GND | − rail |

Follow the labels on the module, because pin order differs between brands.

### 5. Relay module

| Module pin | Connection |
| --- | --- |
| S | D25 |
| + | + rail |
| − | − rail |

S, +, and − must be in different rows. The module needs no extra resistor.

The firmware assumes an active-HIGH relay (`RELAY_ON = HIGH`). Some modules are
active-LOW; if the fan behaves inverted, set `RELAY_ON` to `LOW` in
`src/main.cpp`.

### 6. Fan

| Point | Connection |
| --- | --- |
| Relay COM | + rail |
| Relay NO | Fan red wire |
| Relay NC | Empty |
| Fan black wire | − rail |

Power path: + rail → COM → NO (when the relay is active) → fan → − rail.

NO and NC positions differ between modules. With status SAFE and Manual Fan
OFF, the fan must be off. If it runs, move the red wire to the other terminal.

### 7. Buzzer

| Buzzer pin | Connection |
| --- | --- |
| + | D26 |
| − | − rail |

Use a passive buzzer; the firmware drives it with a 2000 Hz tone for 100 ms.

## How it works

Every 2 seconds the firmware:

1. Reads the gas sensor (`analogRead`) and the DHT11.
2. Sets `danger` when gas is above `GAS_THRESHOLD` or temperature is above
   `TEMP_THRESHOLD`.
3. Turns the fan on and beeps the buzzer while in danger.
4. Outside danger, the fan follows the manual switch on Blynk V5.
5. Logs one line to the Serial Monitor and publishes values to Blynk when
   connected.

`GAS_THRESHOLD` is compared against the raw ADC value, not ppm. Because of the
10 kΩ/10 kΩ divider, the ADC tops out at roughly 3100 counts when AO reaches
5 V. Watch the serial output in clean air and near a gas source, then set the
threshold between the two readings.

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
