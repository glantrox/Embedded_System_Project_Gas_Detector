# Wiring Guide

[Back to README](../README.md) · [Hardware and pinout](hardware.md)

> **Warning:** always unplug the USB cable before moving wires.

## 1. Power rails

1. VIN to the + rail (red).
2. GND to the − rail (blue).
3. Bridge the top + rail to the bottom + rail.
4. Bridge the top − rail to the bottom − rail.

The rail line is split in the middle of the breadboard, so the two halves are
not connected by default. Never connect the + rail directly to the − rail.

All modules share the same ground. The MQ-2 heater, relay, and fan run from the
5 V rail; the ESP32 3.3 V pin cannot supply them.

## 2. MQ-2

| MQ-2 pin | Connection |
| --- | --- |
| VCC | + rail |
| GND | − rail |
| AO | Voltage divider |
| DO | Not used |

Each module pin must sit in a different breadboard row.

## 3. Analog voltage divider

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

## 4. DHT11

| Module pin | Connection |
| --- | --- |
| + / VCC | D27 |
| OUT / DATA | D14 |
| − / GND | − rail |

Follow the labels on the module, because pin order differs between brands.

## 5. Relay module

| Module pin | Connection |
| --- | --- |
| S | D25 |
| + | + rail |
| − | − rail |

S, +, and − must be in different rows. The module needs no extra resistor.

The firmware assumes an active-HIGH relay (`RELAY_ON = HIGH`). Some modules are
active-LOW; if the fan behaves inverted, set `RELAY_ON` to `LOW` in
`src/main.cpp`.

## 6. Fan

| Point | Connection |
| --- | --- |
| Relay COM | + rail |
| Relay NO | Fan red wire |
| Relay NC | Empty |
| Fan black wire | − rail |

Power path: + rail → COM → NO (when the relay is active) → fan → − rail.

NO and NC positions differ between modules. With status SAFE and Manual Fan
OFF, the fan must be off. If it runs, move the red wire to the other terminal.

## 7. Buzzer

| Buzzer pin | Connection |
| --- | --- |
| + | D26 |
| − | − rail |

Use a passive buzzer; the firmware drives it with a 2000 Hz tone for 100 ms.
