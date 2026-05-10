/*
 * Final Multi-Sensor System Test Code
 * Updated for MH-Sensor Light Module (4 pins)
 */

#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ================== Pin Definitions ==================
#define DS18B20_PIN     4      // Gikfun DS18B20
#define LIGHT_AO_PIN    A0     // MH-Sensor AO (Analog Output)
#define LIGHT_DO_PIN    3      // MH-Sensor DO (Digital Output) - 可選

// ================== Sensor Objects ==================
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
MAX30105 particleSensor;
Adafruit_MPU6050 mpu;

// Heartbeat variables (same as before)
const byte RATE_SIZE = 5;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  Serial.println("=== Final System Test - MH Light Sensor ===");

  ds18b20.begin();
  pinMode(LIGHT_DO_PIN, INPUT);

  if (!mpu.begin()) Serial.println("MPU6500 Failed!");
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) Serial.println("MAX30102 Failed!");

  Serial.println("System Ready! Testing...");
}

void loop() {
  // 1. Temperature
  ds18b20.requestTemperatures();
  float tempC = ds18b20.getTempCByIndex(0);
  if (tempC == DEVICE_DISCONNECTED_C) tempC = -99.0;

  // 2. MH Light Sensor
  int lightRaw = analogRead(LIGHT_AO_PIN);
  int lightPercent = map(lightRaw, 1023, 0, 0, 100);
  int digitalLight = digitalRead(LIGHT_DO_PIN);   // 0 = 亮, 1 = 暗 (視調節)

  // 3. Heartbeat (MAX30102)
  long irValue = particleSensor.getIR();
  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    beatsPerMinute = 60 / (delta / 1000.0);
    // ... (average BPM code same as before)
  }

  // 4. MPU-6500 (simplified)
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float tremor = abs(a.acceleration.x) + abs(a.acceleration.y) + abs(a.acceleration.z);

  // Plotter Output
  Serial.print(tempC, 2); Serial.print(",");
  Serial.print(lightPercent); Serial.print(",");
  Serial.print(irValue); Serial.print(",");
  Serial.print(beatsPerMinute, 1); Serial.print(",");
  Serial.print(a.acceleration.x / 9.81, 2); Serial.print(",");
  Serial.print(a.acceleration.y / 9.81, 2); Serial.print(",");
  Serial.print(a.acceleration.z / 9.81, 2); Serial.print(",");
  Serial.println(tremor, 2);

  // Human readable
  Serial.print("Temp: "); Serial.print(tempC, 2); Serial.print("C | ");
  Serial.print("Light: "); Serial.print(lightPercent); Serial.print("% | ");
  Serial.print("IR: "); Serial.print(irValue);
  Serial.print(" | BPM: "); Serial.print(beatsPerMinute, 1);
  Serial.print(" | Tremor: "); Serial.println(tremor, 2);

  delay(200);
}