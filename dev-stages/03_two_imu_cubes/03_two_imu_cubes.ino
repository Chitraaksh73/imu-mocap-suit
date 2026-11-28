// Stage 3 - two MPU9250s with the same I2C address on separate mux channels, each rotating its own cube.
// Part of the development history - see firmware/ for the final version.

#include <Wire.h>
#include <math.h>
#define SDA_PIN 21
#define SCL_PIN 22
#define MUX_ADDR 0x70
#define MPU_ADDR 0x68
void mux(uint8_t ch) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
  delay(3);
}
int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  return (Wire.read() << 8) | Wire.read();
}
void wakeIMU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(50);
}
void setup() {
  Serial.begin(115200);
  delay(2000);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  // reset mux
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(50);
  // wake both IMUs
  mux(0); wakeIMU();
  mux(1); wakeIMU();
}
void loop() {
  for (int id = 0; id < 2; id++) {
    mux(id);
    float ax = read16(0x3B);
    float ay = read16(0x3D);
    float az = read16(0x3F);
    float norm = sqrt(ax*ax + ay*ay + az*az);
    ax /= norm; ay /= norm; az /= norm;
    float roll  = atan2(ay, az) * 180.0 / PI;
    float pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / PI;
    Serial.print(id);
    Serial.print(",");
    Serial.print(pitch);
    Serial.print(",");
    Serial.println(roll);
  }
  delay(20); // ~50Hz total
}
