# Blynk Dashboard Setup

[Back to README](../README.md) · [Hardware](hardware.md) · [Wiring](wiring.md)

The firmware connects to Blynk IoT (`blynk.cloud`). Only the template,
datastreams, and widgets need to be created in the Blynk Console.

## 1. Fill in the credentials

All secrets live in `src/secrets.h`, which is git-ignored. Start from the
template:

```powershell
Copy-Item src/secrets.example.h src/secrets.h
```

| Define | Where to get it |
| --- | --- |
| `WIFI_SSID`, `WIFI_PASS` | Your 2.4 GHz WiFi network (the ESP32 cannot join 5 GHz) |
| `BLYNK_TEMPLATE_ID` | Blynk Console → Template → Info |
| `BLYNK_TEMPLATE_NAME` | Blynk Console → Template → Info |
| `BLYNK_AUTH_TOKEN` | Blynk Console → Devices → your device → Auth Token |

## 2. Create the template

1. Open <https://blynk.cloud> → **Templates** → **New Template**.
2. Name it `Gas Safety Monitor`, set Hardware to `ESP32` and Connection to
   `WiFi`.
3. Open the **Datastreams** tab and add the datastreams below.

## 3. Datastreams

| Virtual Pin | Name | Data type | Min | Max | Units | Access |
| --- | --- | --- | --- | --- | --- | --- |
| V0 | Gas | Integer | 0 | 4095 | – | Read only |
| V1 | Temperature | Double | 0 | 100 | °C | Read only |
| V2 | Humidity | Double | 0 | 100 | % | Read only |
| V3 | Status | String | – | – | – | Read only |
| V4 | Fan | Integer | 0 | 1 | – | Read only |
| V5 | Manual Fan | Integer | 0 | 1 | – | Read & Write |

Keep the data types exactly as listed; a mismatch shows up as empty widgets.

V0 is the raw ADC value (0–4095), not a ppm measurement. The alarm threshold is
`GAS_THRESHOLD` in `src/main.cpp`.

## 4. Dashboard widgets

| Widget | Datastream | Notes |
| --- | --- | --- |
| Gauge | V0 | 0–4095 |
| Gauge | V1 | 0–100 °C |
| Gauge | V2 | 0–100 % |
| Labeled Value / Label | V3 | `SAFE`, `DANGER: GAS`, `DANGER: TEMP`, `DANGER: GAS + TEMP` |
| LED | V4 | Lit when the fan/relay is on |
| Switch | V5 | Manual fan on/off |

A screenshot of the finished dashboard is in the
[README](../README.md#dashboard).

How V5 behaves: switching it on forces the fan on. During a gas or temperature
alarm the fan stays on and the buzzer sounds even if the switch is off — safety
always wins.

## 5. Connect the device

1. Template → **Devices** → **New Device** → **From Template**.
2. Copy the Auth Token into `src/secrets.h`.
3. Flash the board: `pio run -t upload` (or the Upload button in VS Code).
4. Open the Serial Monitor at 115200 baud. You should see `WiFi connected`
   followed by `Blynk connected`.
5. Open the mobile dashboard. The device should come online within a few
   seconds.

## 6. Troubleshooting

- **`Blynk not connected, retrying in background`** — wrong auth token or
  template ID, or WiFi is not connected. The device still runs offline and the
  local alarm stays active.
- **`Invalid auth token` in Serial** — the token does not belong to the
  template.
- **No data on the dashboard** — check the datastream data types (Integer vs
  Double vs String) and make sure the virtual pins match.
- **Device shows offline** — confirm the board is on 2.4 GHz WiFi and that the
  template ID and auth token are correct.
- **Free-plan message quota** — the firmware publishes every 2 seconds. Raise
  `timer.setInterval(2000L, sensorTask)` to `10000L` to reduce usage.
