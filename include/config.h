#pragma once

#include <stddef.h>
#include <stdint.h>

// All hardware and tuning settings in one place. Nothing else in the project
// hard-codes a pin, threshold or interval.
namespace cfg {

// ---------------------------------------------------------------------------
// Pins (ESP32 DevKit V1, 30-pin) - must match the wiring doc
// ---------------------------------------------------------------------------
inline constexpr uint8_t PIN_GAS    = 34;  // MQ-2 AOUT via 10k/20k divider (ADC1, input-only)
inline constexpr uint8_t PIN_DHT    = 4;   // DHT22 DATA
inline constexpr uint8_t PIN_SDA    = 21;  // I2C SDA (LCD)
inline constexpr uint8_t PIN_SCL    = 22;  // I2C SCL (LCD)
inline constexpr uint8_t PIN_RELAY  = 26;  // Relay IN (fan)
inline constexpr uint8_t PIN_BUZZER = 25;  // Buzzer (through NPN transistor), active HIGH

// Most 5V relay modules switch ON when IN is LOW. If the fan runs when it
// should be off (and vice versa), change this to false.
inline constexpr bool RELAY_ACTIVE_LOW = true;

// ---------------------------------------------------------------------------
// LCD
// ---------------------------------------------------------------------------
inline constexpr uint8_t LCD_COLS = 16;
inline constexpr uint8_t LCD_ROWS = 2;
// Probed at boot; these are the two common PCF8574 backpack addresses.
inline constexpr uint8_t LCD_ADDR_CANDIDATES[] = {0x27, 0x3F};
inline constexpr size_t LCD_ADDR_COUNT = sizeof(LCD_ADDR_CANDIDATES);

// ---------------------------------------------------------------------------
// MQ-2 gas sensor
// ---------------------------------------------------------------------------
// Divider: AOUT -> 10k -> GPIO34 -> 20k -> GND, so sensor V = pin V * 30/20.
inline constexpr float GAS_DIVIDER_RATIO = 1.5f;
inline constexpr uint8_t GAS_SAMPLES = 16;     // ADC samples averaged per reading
inline constexpr uint32_t MQ2_WARMUP_MS = 60UL * 1000UL;  // heater warm-up before alarms arm

// Thresholds are the MQ-2 module's AOUT voltage in millivolts (0-5000).
// STARTING VALUES ONLY: watch the Serial Monitor in clean air, then near gas
// (an unlit lighter), and set these between the two readings.
inline constexpr int GAS_WARN_MV   = 1500;
inline constexpr int GAS_DANGER_MV = 2500;
inline constexpr int GAS_HYST_MV   = 150;

// ---------------------------------------------------------------------------
// Temperature -> fan
// ---------------------------------------------------------------------------
inline constexpr float TEMP_FAN_ON_C  = 32.0f;
inline constexpr float TEMP_FAN_OFF_C = 30.0f;
inline constexpr uint8_t DHT_MAX_FAILS = 3;  // failed reads in a row before "DHT ERR"

// ---------------------------------------------------------------------------
// Timing (milliseconds)
// ---------------------------------------------------------------------------
inline constexpr uint32_t GAS_INTERVAL_MS     = 250;
inline constexpr uint32_t CLIMATE_INTERVAL_MS = 2500;  // DHT22 needs >= 2 s between reads
inline constexpr uint32_t DISPLAY_INTERVAL_MS = 500;
inline constexpr uint32_t LOG_INTERVAL_MS     = 1000;
inline constexpr uint32_t PUBLISH_INTERVAL_MS = 2000;

// When Blynk is offline, retry this often. Each attempt can pause the loop for
// a few seconds; the relay and buzzer keep their current state meanwhile.
inline constexpr uint32_t CLOUD_RETRY_MS           = 30000;
inline constexpr uint32_t CLOUD_CONNECT_TIMEOUT_MS = 2000;

// Buzzer patterns
inline constexpr uint32_t BEEP_WARN_PERIOD_MS   = 2000;
inline constexpr uint32_t BEEP_WARN_ON_MS       = 150;
inline constexpr uint32_t BEEP_DANGER_PERIOD_MS = 400;
inline constexpr uint32_t BEEP_DANGER_ON_MS     = 200;

// ---------------------------------------------------------------------------
// Serial
// ---------------------------------------------------------------------------
inline constexpr uint32_t SERIAL_BAUD = 115200;

}  // namespace cfg
