#define BLYNK_TEMPLATE_ID "TMPL3CnQ5A9pe"
#define BLYNK_TEMPLATE_NAME "Smart Fan"

#include "secrets.h"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ---------- Pins ----------
#define ONE_WIRE_BUS D2 // DS18B20 Data pin
#define FAN_PIN D5      // NPN Transistor Base pin

// ---------- Sensor Setup ----------
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// ---------- Variables & Timers ----------
BlynkTimer timer;
float temperatureThreshold = 25.0; // Default starting threshold

// ---------- Sync State on Reboot ----------
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V4);
}

// ---------- Update Threshold from Dashboard ----------
BLYNK_WRITE(V4) {
  temperatureThreshold = param.asFloat();
  Serial.print("New Temperature Threshold from Blynk: ");
  Serial.print(temperatureThreshold);
  Serial.println(" °C");
}

// ---------- Main Control Logic ----------
void sendSensorData() {
  sensors.requestTemperatures();
  float temperature = sensors.getTempCByIndex(0);

  if (temperature == DEVICE_DISCONNECTED_C) {
    Serial.println("DS18B20 sensor not detected! Check wiring.");
    return;
  }

  int fanSpeed = 0;   // Dashboard Percentage (0-100%)
  int pwmValue = 0;   // Target standard PWM (0-1023)

  // 1. Fan OFF if below or equal to threshold
  if (temperature <= temperatureThreshold) {
    fanSpeed = 0;
    pwmValue = 0;
  }
  // 2. Fan MAX if temperature is 45°C or hotter
  else if (temperature >= 45.0) {
    fanSpeed = 100;
    pwmValue = 1023;
  }
  // 3. Dynamic Ramping (between Threshold and 30°C)
  else {
    // Map temperature to a 25% - 100% fan speed (300 = 30.0°C * 10)
    fanSpeed = map((int)(temperature * 10), (int)(temperatureThreshold * 10), 300, 25, 100);

    // Map the 0-100% speed scale to the 0-1023 ESP8266 PWM scale
    pwmValue = map(fanSpeed, 0, 100, 0, 1023);
  }

  // --- INVERTED LOGIC FOR NPN TRANSISTOR ---
  // Because the NPN transistor inverts the signal:
  // NodeMCU 1023 (HIGH) = NPN ON = MOSFET Gate pulled to GND = FAN OFF
  // NodeMCU 0 (LOW) = NPN OFF = MOSFET Gate pulled to 12V = FAN ON FULL
  int invertedPWM = 1023 - pwmValue;

  // Send the inverted signal to the FAN_PIN
  analogWrite(FAN_PIN, invertedPWM);

  // Send normal, non-inverted data to Blynk Dashboard so it looks correct to you
  Blynk.virtualWrite(V0, temperature);
  Blynk.virtualWrite(V3, fanSpeed);
  Blynk.virtualWrite(V4, temperatureThreshold);

  // Print to Serial Monitor
  Serial.print("Temp: ");
  Serial.print(temperature);
  Serial.print(" °C | Threshold: ");
  Serial.print(temperatureThreshold);
  Serial.print(" °C | Fan Speed: ");
  Serial.print(fanSpeed);
  Serial.print("% | Standard PWM: ");
  Serial.print(pwmValue);
  Serial.print(" | Inverted Output: ");
  Serial.println(invertedPWM);
}

void setup() {
  Serial.begin(115200);

  // Initialize Fan Pin
  pinMode(FAN_PIN, OUTPUT);
  analogWriteRange(1023);
  analogWriteFreq(1000);

  // Start at 1023 so the fan is OFF on boot (inverted logic)
  analogWrite(FAN_PIN, 1023);

  // Start DS18B20 Sensor
  sensors.begin();
  Serial.println("\nSmart Fan Starting...");

  // Connect to Wi-Fi and Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(2000L, sendSensorData);
}

void loop() {
  Blynk.run();
  timer.run();
}
