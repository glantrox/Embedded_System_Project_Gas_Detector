#define BLYNK_PRINT Serial

#include <Arduino.h>
#include "secrets.h"  // WiFi + Blynk credentials, must come before Blynk headers
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
const int BUZZER_PIN = 26;
const int RELAY_PIN = 25;
const int DHT_POWER_PIN = 27;
const int DHT_DATA_PIN = 14;
const int GAS_PIN = 34;

const int GAS_THRESHOLD = 1500;   // adjust after calibration
const float TEMP_THRESHOLD = 35.0;
const int RELAY_ON = HIGH;        // use LOW if the fan logic is inverted
const int RELAY_OFF = (RELAY_ON == HIGH) ? LOW : HIGH;

// ---------------------------------------------------------------------------
// Blynk virtual pins (must match the datastreams in the template)
//   V0 gas raw reading | V1 temperature | V2 humidity
//   V3 status text     | V4 fan state   | V5 manual fan override
// ---------------------------------------------------------------------------

DHT dht(DHT_DATA_PIN, DHT11);
BlynkTimer timer;

bool danger = false;
bool fanManual = false;  // dashboard switch on V5
bool fanOn = false;

void applyOutputs() {
  fanOn = danger || fanManual;
  digitalWrite(RELAY_PIN, fanOn ? RELAY_ON : RELAY_OFF);

  if (danger) {
    tone(BUZZER_PIN, 2000, 100);
  } else {
    noTone(BUZZER_PIN);
  }
}

const char* statusText(bool gasAlarm, bool tempAlarm) {
  if (gasAlarm && tempAlarm) return "DANGER: GAS + TEMP";
  if (gasAlarm) return "DANGER: GAS";
  if (tempAlarm) return "DANGER: TEMP";
  return "SAFE";
}

void sensorTask() {
  const int gas = analogRead(GAS_PIN);
  const float temp = dht.readTemperature();
  const float hum = dht.readHumidity();
  const bool dhtOk = !isnan(temp) && !isnan(hum);

  const bool gasAlarm = gas > GAS_THRESHOLD;
  const bool tempAlarm = dhtOk && temp > TEMP_THRESHOLD;
  const char* status = statusText(gasAlarm, tempAlarm);
  danger = gasAlarm || tempAlarm;

  applyOutputs();

  if (dhtOk) {
    Serial.printf("Gas: %d | Temp: %.1f C | Humidity: %.1f %% | %s\n",
                  gas, temp, hum, status);
  } else {
    Serial.printf("Gas: %d | DHT read failed | %s\n", gas, status);
  }

  // Blynk drops writes while offline, so only push when the link is up.
  if (!Blynk.connected()) {
    return;
  }

  Blynk.virtualWrite(V0, gas);
  if (dhtOk) {
    Blynk.virtualWrite(V1, temp);
    Blynk.virtualWrite(V2, hum);
  }
  Blynk.virtualWrite(V3, status);
  Blynk.virtualWrite(V4, fanOn ? 1 : 0);
}

// Dashboard switch on V5 forces the fan on until it is switched off again.
// A real alarm still wins, so the fan can never be turned off during danger.
BLYNK_WRITE(V5) {
  fanManual = param.asInt() != 0;
  applyOutputs();
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V5);  // restore the switch state after a reconnect
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.printf("Connecting to WiFi \"%s\"", WIFI_SSID);
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 15000) {
    Serial.print('.');
    delay(250);
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi not connected, running offline");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  pinMode(DHT_POWER_PIN, OUTPUT);
  digitalWrite(DHT_POWER_PIN, HIGH);
  delay(1000);  // let the DHT11 stabilize after power-up

  dht.begin();
  Serial.println("Gas safety monitor started");

  connectWiFi();

  // Non-blocking connect: safety logic keeps running even without the cloud.
  Blynk.config(BLYNK_AUTH_TOKEN);
  if (Blynk.connect(5000)) {
    Serial.println("Blynk connected");
  } else {
    Serial.println("Blynk not connected, retrying in background");
  }

  timer.setInterval(2000L, sensorTask);  // DHT11 needs at least 2 s between reads
}

void loop() {
  Blynk.run();   // reconnect + incoming dashboard commands
  timer.run();   // sensor sampling and uploads
}
