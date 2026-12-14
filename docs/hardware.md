# Hardware

[Back to README](../README.md)

## Components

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

## Pinout

| ESP32 pin | Direction | Connects to | Notes |
| --- | --- | --- | --- |
| VIN | Power out | + rail | 5 V from USB |
| GND | Ground | − rail | Common ground |
| D34 | Analog input | Voltage divider midpoint | ADC1, input-only; still usable with WiFi |
| D27 | Output | DHT11 + | Driven HIGH as a 3.3 V supply |
| D14 | Data input | DHT11 OUT | |
| D25 | Output | Relay S | HIGH = relay active |
| D26 | Output | Buzzer + | 2000 Hz tone, 100 ms pulse |

## Prototype

The current build on a breadboard: ESP32 DevKit V1, MQ-2 gas sensor, DHT11,
relay module, buzzer, and the 5 V fan.

<img src="product.jpg" alt="Breadboard prototype with ESP32, gas sensor, relay, buzzer, and fan" width="360">

See the [wiring guide](wiring.md) for the step-by-step connections.
