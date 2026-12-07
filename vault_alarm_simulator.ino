/*
 * 1972 Bank Vault EOL Alarm Bypass Simulator (ESP32 + Blynk IoT)
 * Pure non-blocking implementation using only BlynkTimer (no delay(), no millis()).
 */

#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "1972 Vault Alarm Simulator"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

const int sensorPin = 35;      // GPIO 35 (ADC1 input, Wi-Fi safe)
bool alarmTriggered = false;   // Prevents duplicate push alerts
int tolerance = 250;           // Default tolerance window around 2048
int normalTicks = 0;           // Counts 50 ms ticks in normal range (40 ticks = 2 sec)

BlynkTimer timer;

// Optional: Switch between 1972 Mode (±17%) and High-Security Mode (±3%) via Virtual Pin V0
BLYNK_WRITE(V0) {
  if (param.asInt() == 1) {
    tolerance = 60;            // High-Security Mode (±3%)
    Serial.println("Mode: HIGH-SECURITY (+/- 3%)");
  } else {
    tolerance = 350;           // 1972 ADT Vault Mode (±17%)
    Serial.println("Mode: 1972 VAULT (+/- 17%)");
  }
}

void checkAlarmLoop() {
  int adcValue = analogRead(sensorPin);

  // Trigger alarm if loop voltage leaves the active tolerance window:
  if ((adcValue < (2048 - tolerance) || adcValue > (2048 + tolerance)) && !alarmTriggered) {
    Serial.println("ALARM! Vault EOL loop tampered!");
    Blynk.logEvent("value_alarm", "INTRUSION ALERT! Bank vault alarm loop tampered!");
    alarmTriggered = true;
    normalTicks = 0;
  }

  // Re-arm after 40 consecutive 50 ms checks (2 seconds) inside the normal window (1850 - 2200):
  if (adcValue >= 1850 && adcValue <= 2200 && alarmTriggered) {
    normalTicks++;
    if (normalTicks >= 40) {
      Blynk.resolveEvent("value_alarm");
      alarmTriggered = false;
      normalTicks = 0;
      Serial.println("System re-armed.");
    }
  } else {
    normalTicks = 0;
  }
}

void setup() {
  Serial.begin(115200);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(50L, checkAlarmLoop); // Runs every 50 ms via BlynkTimer
}

void loop() {
  Blynk.run();
  timer.run();
}
