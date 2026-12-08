#include "GasDetectorApp.h"

#include <Wire.h>

#include "config.h"

using gasalarm::GasLevel;

GasDetectorApp::GasDetectorApp()
    : gasSensor_(cfg::PIN_GAS, cfg::GAS_DIVIDER_RATIO, cfg::GAS_SAMPLES),
      climateSensor_(cfg::PIN_DHT, cfg::DHT_MAX_FAILS),
      fan_(cfg::PIN_RELAY, cfg::RELAY_ACTIVE_LOW),
      buzzer_(cfg::PIN_BUZZER),
      display_(cfg::LCD_COLS, cfg::LCD_ROWS),
      cloud_({cfg::CLOUD_RETRY_MS, cfg::CLOUD_CONNECT_TIMEOUT_MS}),
      gasClassifier_({cfg::GAS_WARN_MV, cfg::GAS_DANGER_MV, cfg::GAS_HYST_MV}),
      temperatureSwitch_(cfg::TEMP_FAN_ON_C, cfg::TEMP_FAN_OFF_C),
      warmup_(cfg::MQ2_WARMUP_MS),
      beeps_{{cfg::BEEP_WARN_PERIOD_MS, cfg::BEEP_WARN_ON_MS},
             {cfg::BEEP_DANGER_PERIOD_MS, cfg::BEEP_DANGER_ON_MS}},
      gasTimer_(cfg::GAS_INTERVAL_MS),
      climateTimer_(cfg::CLIMATE_INTERVAL_MS),
      displayTimer_(cfg::DISPLAY_INTERVAL_MS),
      logTimer_(cfg::LOG_INTERVAL_MS),
      publishTimer_(cfg::PUBLISH_INTERVAL_MS) {}

void GasDetectorApp::begin() {
  // Outputs first, so the fan and buzzer stay off while booting.
  fan_.begin();
  buzzer_.begin();

  Serial.begin(cfg::SERIAL_BAUD);
  Serial.println("\n[app] Gas Detector starting");

  const uint32_t now = millis();
  warmup_.start(now);
  gasTimer_.start(now);
  climateTimer_.start(now);
  displayTimer_.start(now);
  logTimer_.start(now);
  publishTimer_.start(now);

  gasSensor_.begin();
  climateSensor_.begin();

  Wire.begin(cfg::PIN_SDA, cfg::PIN_SCL);
  const uint8_t lcdAddress = display_.begin(cfg::LCD_ADDR_CANDIDATES, cfg::LCD_ADDR_COUNT);
  if (lcdAddress) {
    Serial.printf("[display] LCD found at 0x%02X\n", lcdAddress);
    display_.showMessage("Gas Detector", "Starting...");
  } else {
    Serial.println("[display] no LCD at 0x27/0x3F - check SDA/SCL wiring");
  }

  cloud_.onFanOverride([this](bool forcedOn) {
    fanForced_ = forcedOn;
    Serial.printf("[app] fan override: %s\n", forcedOn ? "ON" : "auto");
  });
  cloud_.onMute([this]() {
    if (mute_.request(gasClassifier_.level())) Serial.println("[app] buzzer muted");
  });
  cloud_.begin();

  sampleGas(now);
  refreshState(now);
}

void GasDetectorApp::loop() {
  const uint32_t now = millis();

  if (gasTimer_.due(now)) sampleGas(now);
  if (climateTimer_.due(now)) sampleClimate();

  applyOutputs(now);
  refreshState(now);

  if (displayTimer_.due(now)) display_.render(state_);
  if (logTimer_.due(now)) logStatus();
  if (publishTimer_.due(now)) cloud_.publish(state_);

  cloud_.loop(now);
}

void GasDetectorApp::sampleGas(uint32_t nowMs) {
  gasMv_ = gasSensor_.readMilliVolts();

  // No gas alarms until the MQ-2 heater has stabilised.
  const bool wasArmed = warmup_.done();
  if (!warmup_.update(nowMs)) return;
  if (!wasArmed) Serial.println("[app] MQ-2 warm-up done, gas alarms armed");

  const GasLevel previous = gasClassifier_.level();
  const GasLevel level = gasClassifier_.update(gasMv_);
  mute_.update(level);

  if (level == previous) return;
  Serial.printf("[app] gas level %s -> %s (%d mV)\n", gasalarm::toString(previous),
                gasalarm::toString(level), gasMv_);
  if (level == GasLevel::Danger) cloud_.raiseGasAlert(gasMv_);
  if (level == GasLevel::Normal) cloud_.clearGasAlert();
}

void GasDetectorApp::sampleClimate() {
  climateSensor_.sample();

  if (climateSensor_.valid()) {
    temperatureSwitch_.update(climateSensor_.temperatureC());
  } else {
    temperatureSwitch_.reset();  // no valid temperature: it can't request the fan
  }

  const bool faulted = climateSensor_.faulted();
  if (faulted && !climateFaultReported_) Serial.println("[app] DHT22 read failed - check wiring");
  climateFaultReported_ = faulted;
}

void GasDetectorApp::applyOutputs(uint32_t nowMs) {
  const GasLevel level = gasClassifier_.level();
  fan_.set(gasalarm::fanShouldRun(level, temperatureSwitch_.isOn(), fanForced_));
  buzzer_.set(gasalarm::buzzerShouldSound(level, mute_.muted(), nowMs, beeps_));
}

void GasDetectorApp::refreshState(uint32_t nowMs) {
  state_.warmingUp = !warmup_.done();
  state_.warmupRemainingS = (warmup_.remainingMs(nowMs) + 999) / 1000;
  state_.gasMv = gasMv_;
  state_.gasLevel = gasClassifier_.level();
  state_.climateValid = climateSensor_.valid();
  state_.climateFault = climateSensor_.faulted();
  state_.temperatureC = climateSensor_.temperatureC();
  state_.humidityPct = climateSensor_.humidityPct();
  state_.fanOn = fan_.isOn();
  state_.fanForced = fanForced_;
  state_.buzzerMuted = mute_.muted();
  state_.wifiConnected = cloud_.wifiConnected();
  state_.cloudConnected = cloud_.cloudConnected();
}

void GasDetectorApp::logStatus() const {
  // name:value pairs - readable in the Serial Monitor and usable by plotters.
  const gasalarm::DeviceState &s = state_;
  Serial.printf("gas_mV:%d level:%s temp_C:%.1f hum_pct:%.1f fan:%d wifi:%d cloud:%d%s\n",
                s.gasMv, s.warmingUp ? "WARMUP" : gasalarm::toString(s.gasLevel),
                s.climateValid ? s.temperatureC : NAN, s.climateValid ? s.humidityPct : NAN,
                s.fanOn ? 1 : 0, s.wifiConnected ? 1 : 0, s.cloudConnected ? 1 : 0,
                s.buzzerMuted ? " (muted)" : "");
}
