#include <Wire.h>

const uint8_t MPU_ADDR = 0x68;
const uint8_t REG_PWR_MGMT_1 = 0x6B;
const uint8_t REG_ACCEL_XOUT_H = 0x3B;
const int r_pin = 14;  //D5
const int g_pin = 12;  //D6
const int b_pin = 13;  //D7
int16_t readInt16() {
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  return (int16_t)((hi << 8) | lo);  // signed 16-bit
}

unsigned long ini_time;

void rgb_colours(unsigned long colour_rpin, unsigned long colour_gpin, unsigned long colour_bpin) {
  analogWrite(r_pin, map(colour_rpin, 0, 255, 0, 1023));
  analogWrite(g_pin, map(colour_gpin, 0, 255, 0, 1023));
  analogWrite(b_pin, map(colour_bpin, 0, 255, 0, 1023));
}
void setup() {
  Serial.begin(115200);
  Wire.begin(4, 5);
  Wire.beginTransmission(MPU_ADDR);  // chip starts asleep: write 0 to wake it
  Wire.write(REG_PWR_MGMT_1);
  Wire.write(0);
  Wire.endTransmission(true);

  pinMode(r_pin, OUTPUT);
  pinMode(g_pin, OUTPUT);
  pinMode(b_pin, OUTPUT);

  Serial.print("time,");
  Serial.print("ax,");
  Serial.print("ay,");
  Serial.print("az,");
  Serial.print("gx,");
  Serial.print("gy,");
  Serial.print("gz,");
  Serial.println("temp");
  ini_time = millis();
}

void loop() {
  if (Serial.available()){
    char sl_avl=Serial.read();
    if (sl_avl == 'R') {
      Serial.println("Restarting SEQUENCE INITIATING");
      Serial.print("IN");
      for (int i=5;i>0;i--){
        Serial.print(i);
        delay(200);
      }
      ESP.restart();
    }
  }

  unsigned long time_diff = millis() - ini_time;
  if (time_diff <= 10000) {
    rgb_colours((255 - (time_diff / 100)), (time_diff / 100), (time_diff / 100));
  } else if (time_diff <= 30000) {
    rgb_colours(0, 255, 0);

    Wire.beginTransmission(MPU_ADDR);
    Wire.write(REG_ACCEL_XOUT_H);
    Wire.endTransmission(false);
    if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14, (uint8_t) true) != 14) {
      Serial.println("read failed");
      delay(500);
      return;
    }

    int16_t ax = readInt16();
    int16_t ay = readInt16();
    int16_t az = readInt16();
    int16_t temp = readInt16();  // temperature, skipped today
    int16_t gx = readInt16();
    int16_t gy = readInt16();
    int16_t gz = readInt16();

    Serial.print(millis());
    Serial.print(",");
    Serial.print(ax);
    Serial.print(",");
    Serial.print(ay);
    Serial.print(",");
    Serial.print(az);
    Serial.print(",");

    Serial.print(gx);
    Serial.print(",");
    Serial.print(gy);
    Serial.print(",");
    Serial.print(gz);
    Serial.print(",");
    Serial.println(temp);
    delay(100);
  } else {
    rgb_colours(0, 0, 0);
  }
}