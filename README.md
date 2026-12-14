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

## How it works

Every 2 seconds the firmware reads both sensors and publishes the values to
Blynk. Gas above 1500 raw counts or temperature above 35 °C triggers the fan and
buzzer; outside an alarm the fan follows the Blynk switch. The alarm logic runs
locally and does not depend on the network.

Thresholds, timing, and the manual override are explained in
[Usage and configuration](docs/usage.md).

## Documentation

| Document | Contents |
| --- | --- |
| [Hardware](docs/hardware.md) | Components, ESP32 pinout, prototype photo |
| [Wiring guide](docs/wiring.md) | Step-by-step breadboard wiring and voltage divider |
| [Blynk setup](docs/blynk-setup.md) | Template, datastreams, widgets, auth token |
| [Usage and configuration](docs/usage.md) | Behavior, thresholds, troubleshooting, limitations |

## Quick start

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or Core CLI)
- USB driver for the ESP32 board
- A 2.4 GHz WiFi network (the ESP32 cannot join 5 GHz networks)
- A Blynk IoT account and template — see [Blynk setup](docs/blynk-setup.md)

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

## Project layout

```text
.
├── platformio.ini
├── README.md
├── docs
│   ├── blynk-setup.md      Blynk template and dashboard setup
│   ├── hardware.md         Components, pinout, prototype
│   ├── usage.md            Behavior, configuration, troubleshooting
│   ├── wiring.md           Step-by-step wiring guide
│   ├── blynk-dashboard.png Dashboard screenshot
│   └── product.jpg         Breadboard prototype
└── src
    ├── main.cpp            Firmware
    ├── secrets.example.h   Credential template
    └── secrets.h           Local credentials (git-ignored)
```
