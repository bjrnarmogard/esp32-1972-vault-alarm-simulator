/*
 * 1972 Bank Vault EOL Alarm Bypass Simulator (ESP32 + Blynk IoT)
 * Simulates a supervised End-of-Line (EOL) alarm loop using a series
 * voltage divider (R1 & R2) and a parallel bypass potentiometer (R_pot).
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

void setup() {
  Serial.begin(115200);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  delay(1500);                 // Allow voltage divider reading to stabilize
}

void loop() {
  Blynk.run();

  int adcValue = analogRead(sensorPin);

  // Idle state on 3.3V with equal R1 & R2 (10 kOhm) is ~2048 (1.65V).
  // Trigger alarm if loop voltage leaves the tolerance window (1800 - 2300):
  if ((adcValue < 1800 || adcValue > 2300) && !alarmTriggered) {
    Serial.println("ALARM! Vault EOL loop tampered!");
    Blynk.logEvent("value_alarm", "INTRUSION ALERT! Bank vault alarm loop tampered!");
    alarmTriggered = true;
  }

  // Automatically re-arm and resolve Blynk event once loop returns to normal (~2048):
  if (adcValue >= 1950 && adcValue <= 2150 && alarmTriggered) {
    delay(2000);
    Blynk.resolveEvent("value_alarm");
    alarmTriggered = false;
    Serial.println("System re-armed.");
  }

  delay(50);
}
