
#include <Wire.h>
#include <math.h>
#include "imu.h"
// ---------------- HARDWARE CONFIGURATION ----------------


const int r_pin = 14;
const int g_pin = 12;
const int b_pin = 13;

const int CALIBRATION_SAMPLES = 500;
const float GYRO_SCALE = 131.0;


// ---------------- GLOBAL VARIABLES ----------------

float bias_gx = 0;
float bias_gy = 0;
float bias_gz = 0;

unsigned long time_ini = 0;
const unsigned long interval = 10000;
unsigned long last_micros;
bool sensorReady = false;
bool DEBUG_MODE = true;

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
    } else if (command == 'D' || command == 'd') {
      if (DEBUG_MODE) {
        DEBUG_MODE = false;
      } else {
        DEBUG_MODE = true;
      }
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
  if (DEBUG_MODE) {
    Serial.print(bias_gx);
    Serial.print(",");
    Serial.print(bias_gy);
    Serial.print(",");
    Serial.println(bias_gz);
  }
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
  last_micros = time_ini;
  rgb_colours(0, 255, 0);

  Serial.println("Initialization complete");
}

// ---------------- MAIN LOOP ----------------

void loop() {
  checkSerialCommand();
  if (micros() - last_micros >= interval) {


    last_micros += interval;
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

    unsigned long true_interval = micros() - time_ini;
    float dt = calculateDT();

    processGyro(data, gx, gy, gz);
    AngleData accAngles = calculateAccelAngles(data);

    al098.comp_filter(dt, gx, gy, accAngles);
    al090.comp_filter(dt, gx, gy, accAngles);
    if (DEBUG_MODE) {
      Serial.println(true_interval);

    } else {

      Serial.print(al098.roll);
      Serial.print(",");
      Serial.print(al098.pitch);
      Serial.print(",");
      Serial.print(al090.roll);
      Serial.print(",");
      Serial.println(al090.pitch);
    }
  }
}
