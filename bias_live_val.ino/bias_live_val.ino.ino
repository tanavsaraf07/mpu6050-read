
#include <Wire.h>
#include <math.h>

// ---------------- HARDWARE CONFIGURATION ----------------

const uint8_t MPU_ADDR = 0x68;
const uint8_t REG_PWR_MGMT_1 = 0x6B;
const uint8_t REG_ACCEL_XOUT_H = 0x3B;

const int r_pin = 14;
const int g_pin = 12;
const int b_pin = 13;

const int CALIBRATION_SAMPLES = 500;
const float GYRO_SCALE = 131.0;
const float ACCEL_SCALE = 16384.0;
const float RAD_TO_DEGREE = 180.0 / PI;

// ---------------- DATA STRUCTURE ----------------

struct SensorData {
  int16_t ax, ay, az;
  int16_t temp;
  int16_t gx, gy, gz;
};

struct AngleData {
  float roll;
  float pitch;
};

// ---------------- GLOBAL VARIABLES ----------------

float bias_gx = 0;
float bias_gy = 0;
float bias_gz = 0;

unsigned long time_ini = 0;
bool sensorReady = false;


struct filter {
  float alpha;
  float roll;
  float pitch;
  filter(float a)
    : alpha(a) {
    roll = 0;
    pitch = 0;
  }

  void comp_filter(float del_t, float gx, float gy, const AngleData &acc_angles) {
    AngleData gyr_ang;
    gyr_ang.roll = gx * del_t + roll;
    gyr_ang.pitch = gy * del_t + pitch;
    roll = alpha * gyr_ang.roll + (1 - alpha) * acc_angles.roll;
    pitch = alpha * gyr_ang.pitch + (1 - alpha) * acc_angles.pitch;
  }
};

filter al098(0.98);
filter al090(0.90);
// ---------------- RGB LED ----------------

void rgb_colours(int red, int green, int blue) {
  analogWrite(r_pin, map(red, 0, 255, 0, 1023));
  analogWrite(g_pin, map(green, 0, 255, 0, 1023));
  analogWrite(b_pin, map(blue, 0, 255, 0, 1023));
}

// ---------------- SENSOR INITIALIZATION ----------------

void initializeMPU() {
  Wire.begin(4, 5);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_PWR_MGMT_1);
  Wire.write(0);
  Wire.endTransmission(true);
}

// ---------------- SENSOR READING ----------------

int16_t readInt16() {
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();

  return (int16_t)((hi << 8) | lo);
}

bool readSensor(SensorData &data) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false);

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)14, (uint8_t) true) != 14) {
    return false;
  }

  data.ax = readInt16();
  data.ay = readInt16();
  data.az = readInt16();
  data.temp = readInt16();

  data.gx = readInt16();
  data.gy = readInt16();
  data.gz = readInt16();

  return true;
}

// ---------------- GYROSCOPE CALIBRATION ----------------

bool calibrateGyro() {

  SensorData data;

  bias_gx = 0;
  bias_gy = 0;
  bias_gz = 0;

  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {

    if (!readSensor(data)) {
      Serial.println("Calibration read failed");
      return false;
    }

    bias_gx += data.gx;
    bias_gy += data.gy;
    bias_gz += data.gz;

    delay(10);
  }

  bias_gx /= CALIBRATION_SAMPLES;
  bias_gy /= CALIBRATION_SAMPLES;
  bias_gz /= CALIBRATION_SAMPLES;

  Serial.println("Gyro calibration complete");

  return true;
}

// ---------------- GYROSCOPE PROCESSING ----------------

void processGyro(const SensorData &data,
                 float &gx, float &gy, float &gz) {

  gx = (data.gx - bias_gx) / GYRO_SCALE;
  gy = (data.gy - bias_gy) / GYRO_SCALE;
  gz = (data.gz - bias_gz) / GYRO_SCALE;
}

// ---------------- ACCELEROMETER ANGLES ----------------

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

// ---------------- TIMING ----------------

float calculateDT() {

  unsigned long time_now = micros();

  float dt = (time_now - time_ini) / 1000000.0;

  time_ini = time_now;

  return dt;
}

// ---------------- SERIAL RESET ----------------

void checkSerialCommand() {

  if (Serial.available()) {

    char command = Serial.read();

    if (command == 'R' || command == 'r') {

      Serial.println("Restarting sequence");

      rgb_colours(255, 0, 0);

      for (int i = 5; i > 0; i--) {
        Serial.println(i);
        delay(1000);
      }

      ESP.restart();
    }
  }
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  pinMode(r_pin, OUTPUT);
  pinMode(g_pin, OUTPUT);
  pinMode(b_pin, OUTPUT);

  initializeMPU();

  rgb_colours(0, 0, 255);

  Serial.println("Keep sensor stationary. Calibrating gyro...");

  sensorReady = calibrateGyro();

  if (!sensorReady) {
    Serial.println("Sensor initialization failed");
    rgb_colours(255, 0, 0);
    return;
  }
  SensorData initialData;

  if (!readSensor(initialData)) {
    Serial.println("Initial sensor read failed");
    sensorReady = false;
    return;
  }
  AngleData start = calculateAccelAngles(initialData);
  al098.roll = start.roll;
  al098.pitch = start.pitch;
  al090.roll = start.roll;
  al090.pitch = start.pitch;
  time_ini = micros();

  rgb_colours(0, 255, 0);

  Serial.println("Initialization complete");
}

// ---------------- MAIN LOOP ----------------

void loop() {

  checkSerialCommand();

  if (!sensorReady) {
    delay(1000);
    return;
  }

  SensorData data;

  if (!readSensor(data)) {
    Serial.println("Sensor read failed");
    return;
  }

  float gx, gy, gz;

  processGyro(data, gx, gy, gz);

  float dt = calculateDT();

  AngleData accAngles = calculateAccelAngles(data);
  al098.comp_filter(dt, gx, gy, accAngles);
  al090.comp_filter(dt, gx, gy, accAngles);
  Serial.print(al098.roll);
  Serial.print(",");
  Serial.print(al098.pitch);
  Serial.print(",");
  Serial.print(al090.roll);
  Serial.print(",");
  Serial.println(al090.pitch);

  delay(10);
}
