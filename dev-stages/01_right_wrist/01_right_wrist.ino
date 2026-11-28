// Stage 1 - one MPU9250 on the right wrist, read with the MPU9250_asukiaaa library; complementary filter (accel + gyro) -> roll,pitch over USB serial.
// Part of the development history - see firmware/ for the final version.

#include <Wire.h>
#include <MPU9250_asukiaaa.h>
MPU9250_asukiaaa mpu;
// Complementary filter variables
float roll = 0.0;
float pitch = 0.0;
unsigned long lastTime = 0;
void setup() {
  Serial.begin(115200);
  delay(2000);
  // ESP32 I2C pins
  Wire.begin(21, 22);
  // Initialize MPU9250 (Accel + Gyro only)
  mpu.setWire(&Wire);
  mpu.beginAccel();
  mpu.beginGyro();
  Serial.println("MPU9250 ready");
  lastTime = millis();
}
void loop() {
  // Update sensor data
  mpu.accelUpdate();
  mpu.gyroUpdate();
  // Read accelerometer (g)
  float ax = mpu.accelX();
  float ay = mpu.accelY();
  float az = mpu.accelZ();
  // Read gyroscope (deg/sec)
  float gx = mpu.gyroX();
  float gy = mpu.gyroY();
  // Time delta
  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;
  lastTime = now;
  // Accelerometer angles (degrees)
  float accelRoll  = atan2(ay, az) * 180.0 / PI;
  float accelPitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;
  // Complementary filter
  roll  = 0.98 * (roll  + gx * dt) + 0.02 * accelRoll;
  pitch = 0.98 * (pitch + gy * dt) + 0.02 * accelPitch;
  // Send to Blender (CSV)
  Serial.print(roll);
  Serial.print(",");
  Serial.println(pitch);
  delay(10);  // ~100 Hz
}
