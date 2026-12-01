/*
  BadBreath.ino - Bad Breath Competition firmware (Arduino version)

  Board : any Arduino board with a Qwiic connector
  Sensor: SparkFun Bad Breath Gas Sensor GM-512B (Qwiic, I2C 0x56)

  Does exactly what micropython/main.py does, so bad_breath_dashboard.html
  works unchanged. The board just streams data; all game logic lives in the
  laptop page. Serial lines, 115200 baud:
    D,<raw>        sensor reading 0..1023 (average of 4 reads), 10x per second
    E,<message>    error / status

  Wiring: just the Qwiic cable from the sensor to the board.

  NOTE: if your board was running MicroPython, uploading this sketch replaces it. To go back to
  the MicroPython version you have to flash MicroPython again.
*/

#include <Wire.h>

// ---------------------------------------------------------------------------
// 1 = use SparkFun's library (Library Manager: search "SparkFun GM-X02",
//     install "SparkFun Qwiic Gas Sensor GM-X02B" + "SparkFun Toolkit").
// 0 = read the sensor's ADC directly over I2C (no library needed).
// If the #include below gives a "No such file" error, either copy the
// #include line from File > Examples > SparkFun Qwiic Gas Sensor GM-X02B >
// Example01, or set this to 0.
#define USE_SPARKFUN_LIBRARY 1
// ---------------------------------------------------------------------------

#if USE_SPARKFUN_LIBRARY
#include <SparkFun_GMX02B.h>  // http://librarymanager/All#SparkFun_Qwiic_Gas_Sensor_GM-X02B
SfeGM512BArd gasSensor;       // GM-512B "bad breath" board, default address 0x56
#endif

const uint8_t SENSOR_ADDR = 0x56;
const unsigned long SAMPLE_MS = 100;  // 10 Hz stream
const int READS_PER_SAMPLE = 4;       // average 4 reads, like main.py

// ---- sensor access --------------------------------------------------------

bool useLibrary = USE_SPARKFUN_LIBRARY;  // switches to direct reads if the library won't start

bool sensorAnswers(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool sensorBegin() {
#if USE_SPARKFUN_LIBRARY
  // begin() may return true/false, or a SparkFun Toolkit error code where 0 = OK.
  // They're told apart by size (bool is 1 byte, the error code is 4), which works on every Arduino board.
  auto result = gasSensor.begin();
  bool ok = (sizeof(result) == sizeof(bool)) ? (bool)result : (result == 0);
  if (ok) return true;
  if (sensorAnswers(SENSOR_ADDR)) {
    Serial.println("E,library begin() failed but the sensor answers at 0x56 - reading it directly instead");
    useLibrary = false;
    return true;
  }
  return false;
#else
  return sensorAnswers(SENSOR_ADDR);
#endif
}

// Print what's on the I2C bus, to tell wiring/power problems from settings problems.
void printDiagnostics() {
#ifdef ARDUINO_BOARD
  Serial.println("E,board selected in IDE: " ARDUINO_BOARD " - check this matches your board");
#endif
  String found;
  for (uint8_t a = 1; a < 127; a++) {
    if (sensorAnswers(a)) {
      char buf[8];
      snprintf(buf, sizeof buf, " 0x%02X", a);
      found += buf;
    }
  }
  if (found.length()) {
    Serial.println("E,I2C devices found:" + found);
  } else {
    Serial.println("E,no I2C devices found - check the Qwiic cable, that the sensor's red power LED is on, and the board selected in the IDE");
  }
}

// One 10-bit reading, 0..1023 (higher = more gas). Returns -1 on I2C error.
int readRaw() {
#if USE_SPARKFUN_LIBRARY
  if (useLibrary) {
    gasSensor.readMeasurement();
    return gasSensor.getRaw();
  }
#endif
  // ADC101C021: conversion result register 0x00, 2 bytes:
  // [alert | 3 reserved | D9..D0 | 2 zero bits]
  Wire.beginTransmission(SENSOR_ADDR);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(SENSOR_ADDR, (uint8_t)2) != 2) return -1;
  uint16_t word = ((uint16_t)Wire.read() << 8) | Wire.read();
  return (word >> 2) & 0x3FF;
}

// ---- main -----------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  Wire.begin();  // Qwiic port

  int tries = 0;
  while (!sensorBegin()) {
    Serial.println("E,sensor not found at 0x56 - check Qwiic cable");
    if (tries++ % 5 == 0) printDiagnostics();  // first time, then every 5 s
    delay(1000);
  }
  Serial.println(useLibrary ? "E,ready (SparkFun library)" : "E,ready (direct I2C)");
}

void loop() {
  static unsigned long lastSample = 0;
  unsigned long now = millis();
  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;

  long sum = 0;
  for (int i = 0; i < READS_PER_SAMPLE; i++) {
    int raw = readRaw();
    if (raw < 0) {
      Serial.println("E,i2c read failed");
      return;
    }
    sum += raw;
  }
  Serial.print("D,");
  Serial.println((float)sum / READS_PER_SAMPLE, 1);
}
