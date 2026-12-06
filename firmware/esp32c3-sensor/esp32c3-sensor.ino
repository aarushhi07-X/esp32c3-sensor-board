// Firmware for the ESP32-C3 sensor board (KiCad design v1.0)
// Runs unchanged on the Wokwi custom board and on the real PCB.

#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include "Adafruit_SHT31.h"

// ---- Pins, from the schematic ----
const int PIN_LED  = 3;   // D2 status LED through R7 (330 ohm)
const int PIN_BOOT = 9;   // SW2 BOOT button, pressed = LOW
// J2 pin 3 goes to GPIO4 and J2 pin 4 to GPIO5. The SHT31 module's
// pins run VIN, GND, SCL, SDA, so SCL lands on GPIO4 and SDA on GPIO5.
const int PIN_SCL = 4;
const int PIN_SDA = 5;

// ---- Settings ----
float tempLimit = 31.5;          // alert above this, deg C
float humLimit  = 80.0;          // alert above this, %RH
const char* WIFI_SSID = "Wokwi-GUEST";   // Wokwi's simulated network; use your own on the real board
const char* WIFI_PASS = "";
const char* THINGSPEAK_KEY = "";         // optional: paste a ThingSpeak Write API Key to log online

Adafruit_SHT31 sht31;
unsigned long lastRead = 0, lastSend = 0, lastBlink = 0, ledOffAt = 0;
bool alertOn = false, fastMode = false, lastButton = HIGH;
float lastT = NAN, lastH = NAN;

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  Serial.println("\nESP32-C3 Sensor Board v1.0");

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!sht31.begin(0x44)) {
    Serial.println("SHT31 not found at 0x44. Check the sensor on J2.");
    while (true) { digitalWrite(PIN_LED, !digitalRead(PIN_LED)); delay(100); }
  }
  Serial.println("SHT31 found at 0x44");

  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  Serial.print("Wi-Fi: connecting");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(250); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED) Serial.println(" connected, IP " + WiFi.localIP().toString());
  else Serial.println(" not connected, running offline");
  Serial.println("Press BOOT to switch between 3 s and 1 s readings.");
}

void sendOnline(float t, float h) {
  if (strlen(THINGSPEAK_KEY) == 0 || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = String("http://api.thingspeak.com/update?api_key=") + THINGSPEAK_KEY +
               "&field1=" + String(t, 1) + "&field2=" + String(h, 1);
  http.begin(url);
  int code = http.GET();
  Serial.printf("  -> ThingSpeak: HTTP %d\n", code);
  http.end();
}

void loop() {
  unsigned long now = millis();

  // BOOT button: falling edge toggles the reading speed
  bool btn = digitalRead(PIN_BOOT);
  if (lastButton == HIGH && btn == LOW) {
    fastMode = !fastMode;
    Serial.println(fastMode ? "Mode: fast (1 s)" : "Mode: normal (3 s)");
  }
  lastButton = btn;

  // Read the sensor
  if (now - lastRead >= (fastMode ? 1000UL : 3000UL)) {
    lastRead = now;
    float t = sht31.readTemperature();
    float h = sht31.readHumidity();
    if (isnan(t) || isnan(h)) {
      Serial.println("Sensor read failed");
    } else {
      lastT = t; lastH = h;
      bool wasAlert = alertOn;
      alertOn = (t > tempLimit) || (h > humLimit);
      Serial.printf("T=%.1f C  RH=%.1f %%%s\n", t, h, alertOn ? "  ALERT" : "");
      if (alertOn && !wasAlert) Serial.println("  Alert: reading above the limit");
      if (!alertOn && wasAlert) Serial.println("  Back to normal");
      if (!alertOn) { digitalWrite(PIN_LED, HIGH); ledOffAt = now + 120; }  // one blink per reading
    }
  }

  // Status LED: fast flashing while in alert, otherwise the short reading blink
  if (alertOn) {
    if (now - lastBlink >= 150) { lastBlink = now; digitalWrite(PIN_LED, !digitalRead(PIN_LED)); }
  } else if (ledOffAt && now >= ledOffAt) {
    digitalWrite(PIN_LED, LOW); ledOffAt = 0;
  }

  // Log online every 20 s (ThingSpeak's free limit is one update per 15 s)
  if (!isnan(lastT) && now - lastSend >= 20000UL) {
    lastSend = now;
    sendOnline(lastT, lastH);
  }
  delay(10);
}
