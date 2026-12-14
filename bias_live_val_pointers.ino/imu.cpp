#include "imu.h"
#include <Wire.h>
#include <math.h>


const uint8_t MPU_ADDR = 0x68;
const uint8_t REG_PWR_MGMT_1 = 0x6B;
const uint8_t REG_ACCEL_XOUT_H = 0x3B;
const float ACCEL_SCALE = 16384.0;
const float RAD_TO_DEGREE = 180.0 / PI;


void initializeMPU() {
  Wire.begin(4, 5);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_PWR_MGMT_1);
  Wire.write(0);
  Wire.endTransmission(true);
}


int16_t readInt16() {
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();

  return (int16_t)((hi << 8) | lo);
}


AngleData calculateAccelAngles(const SensorData &data) {

  float ax = data.ax / ACCEL_SCALE;
  float ay = data.ay / ACCEL_SCALE;
  float az = data.az / ACCEL_SCALE;

  AngleData angles;

  angles.roll =
    atan2(ay, az) * RAD_TO_DEGREE;

  angles.pitch =
    atan2(-ax, sqrt(ay * ay + az * az)) * RAD_TO_DEGREE;

  return angles;
}

bool readSensor(SensorData *data) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)14, (uint8_t) true) != 14) {
    return false;
  }

  data->ax = readInt16();
  data->ay = readInt16();
  data->az = readInt16();
  data->temp = readInt16();

  data->gx = readInt16();
  data->gy = readInt16();
  data->gz = readInt16();

  return true;
}
