/*
 * Multi-Sensor Test Code for Final Project
 * Sensors: MPU-6500 + DS18B20 + MAX30102 + KY-018 LDR
 * Optimized for Serial Plotter
 * No LCD for now
 */

#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

//  Pin Definitions 
#define DS18B20_PIN     4      // KY-001 DS18B20
#define LDR_PIN         A0     // KY-018 Light Sensor

//  Sensor Objects 
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
MAX30105 particleSensor;
Adafruit_MPU6050 mpu;

// Heartbeat Variables
const byte RATE_SIZE = 5;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
long irValue = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  Serial.println("=== Multi Sensor System Test ===");
  Serial.println("Format: Temp(°C), Light(%), HeartIR, BPM, AccelX(g), AccelY(g), AccelZ(g), Tremor");
  Serial.println("==================================================");

  // Initialize DS18B20
  ds18b20.begin();

  // Initialize MPU-6500
  if (!mpu.begin()) {
    Serial.println("MPU6500 Failed! Check wiring (A4 SDA, A5 SCL)");
  } else {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  // Initialize MAX30102 Heartbeat Sensor
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 Failed! Check wiring (3.3V recommended)");
  } else {
    particleSensor.setup();
    particleSensor.setPulseAmplitudeRed(0x0A);   // Lower brightness
  }

  Serial.println("All sensors initialized. Start testing...");
  Serial.println("==================================================");
}

void loop() {
  // DS18B20 Temperature
  ds18b20.requestTemperatures();
  float temperature = ds18b20.getTempCByIndex(0);
  if (temperature == DEVICE_DISCONNECTED_C) temperature = -99.0;

  // KY-018 Light Sensor 
  int ldrRaw = analogRead(LDR_PIN);
  int lightPercent = map(ldrRaw, 1023, 0, 0, 100);   // 0 = dark, 100 = bright

  // MAX30102 Heartbeat 
  irValue = particleSensor.getIR();

  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 250 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;

      long averageBPM = 0;
      for (byte x = 0; x < RATE_SIZE; x++) averageBPM += rates[x];
      averageBPM /= RATE_SIZE;
      beatsPerMinute = averageBPM;
    }
  }

  //MPU-6500 Accelerometer + Tremor 
  sensors_event_t a, g, temp;
  float accX = 0, accY = 0, accZ = 0, tremor = 0;
  
  if (mpu.getEvent(&a, &g, &temp)) {
    accX = a.acceleration.x / 9.81;
    accY = a.acceleration.y / 9.81;
    accZ = a.acceleration.z / 9.81;
    tremor = abs(accX) + abs(accY) + abs(accZ);   // Simple tremor indicator
  }

  // Output for Serial Plotter
  // Format: Temp, Light%, IR, BPM, AccelX, AccelY, AccelZ, Tremor
  Serial.print(temperature, 2);           Serial.print(",");
  Serial.print(lightPercent);             Serial.print(",");
  Serial.print(irValue);                  Serial.print(",");
  Serial.print(beatsPerMinute, 1);        Serial.print(",");
  Serial.print(accX, 2);                  Serial.print(",");
  Serial.print(accY, 2);                  Serial.print(",");
  Serial.print(accZ, 2);                  Serial.print(",");
  Serial.println(tremor, 2);

  // Human readable info (for Serial Monitor)
  Serial.print("Temp: "); Serial.print(temperature, 2); Serial.print("°C | ");
  Serial.print("Light: "); Serial.print(lightPercent); Serial.print("% | ");
  Serial.print("IR: "); Serial.print(irValue);
  Serial.print(" | BPM: "); Serial.print(beatsPerMinute, 1);
  Serial.print(" | Tremor: "); Serial.println(tremor, 2);

  delay(200);   // Fast enough for Plotter, not too fast for MAX30102
}
