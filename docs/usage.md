# Usage and Configuration

[Back to README](../README.md) · [Blynk setup](blynk-setup.md)

## How it works

Every 2 seconds the firmware:

1. Reads the gas sensor (`analogRead`) and the DHT11.
2. Sets `danger` when gas is above `GAS_THRESHOLD` or temperature is above
   `TEMP_THRESHOLD`.
3. Turns the fan on and beeps the buzzer while in danger.
4. Outside danger, the fan follows the manual switch on Blynk V5.
5. Logs one line to the Serial Monitor and publishes values to Blynk when
   connected.

The alarm logic lives on the board, so it does not depend on WiFi or Blynk.
If the connection drops, the device keeps running and retries in the background.

`GAS_THRESHOLD` is compared against the raw ADC value, not ppm. Because of the
10 kΩ/10 kΩ divider, the ADC tops out at roughly 3100 counts when AO reaches
5 V. Watch the serial output in clean air and near a gas source, then set the
threshold between the two readings.

## Manual fan override

The switch on Blynk V5 forces the fan on until it is switched off again. During
a gas or temperature alarm the fan stays on and the buzzer sounds even if the
switch is off — safety always wins.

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
