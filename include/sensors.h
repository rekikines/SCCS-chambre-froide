#pragma once
#include <Arduino.h>

struct SensorData {
  float tempStorage = NAN;  // DS18B20 (reference)
  bool  tempValid   = false;
  float tempAmb     = NAN;  // DHT22
  float humidity    = NAN;
  bool  doorOpen    = false;
  int   light       = 0;    // LDR 0..4095
  bool  lightOn     = false;
};

void sensorsBegin();
void sensorsUpdate(SensorData &d);   // non bloquant
