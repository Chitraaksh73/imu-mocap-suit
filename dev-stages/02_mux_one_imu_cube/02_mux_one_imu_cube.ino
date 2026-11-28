// Stage 2 - first test of the TCA9548A I2C multiplexer: one MPU9250 behind the mux rotating a cube in Blender over USB serial.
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
  delay(5);
}
int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  return (Wire.read() << 8) | Wire.read();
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
  mux(0);
  // wake IMU
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(100);
}
void loop() {
  mux(0);
  float ax = read16(0x3B);
  float ay = read16(0x3D);
  float az = read16(0x3F);
  // normalize
  float norm = sqrt(ax*ax + ay*ay + az*az);
  ax /= norm;
  ay /= norm;
  az /= norm;
  // tilt angles
  float roll  = atan2(ay, az) * 180.0 / PI;
  float pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / PI;
  // send CSV
  Serial.print(pitch);
  Serial.print(",");
  Serial.println(roll);
  delay(20); // ~50 Hz
}
