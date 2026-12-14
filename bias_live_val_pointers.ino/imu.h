#pragma once
#include <Arduino.h>

struct SensorData {
  int16_t ax, ay, az;
  int16_t temp;
  int16_t gx, gy, gz;
};

struct AngleData {
  float roll;
  float pitch;
};
void initializeMPU();
bool readSensor(SensorData *data);
AngleData calculateAccelAngles(const SensorData &data);
