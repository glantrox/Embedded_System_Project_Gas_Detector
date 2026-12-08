// Gas & temperature monitor - ESP32 DevKit V1 (30-pin) + Blynk
// See README.md for the module layout and setup.

#include <Arduino.h>

#include "app/GasDetectorApp.h"

static GasDetectorApp app;

void setup() { app.begin(); }

void loop() { app.loop(); }
