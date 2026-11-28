// Stage 6 - all eight IMUs (head, chest, both upper arms, forearms and hands) streaming over USB serial.
// Part of the development history - see firmware/ for the final version.

#include <Wire.h>
#include <math.h>

#define SDA_PIN 21
#define SCL_PIN 22

#define MUX_ADDR 0x70
#define MPU_ADDR 0x68

// ---------- MUX SELECT ----------
void muxSelect(uint8_t ch) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
  delayMicroseconds(300);
}

// ---------- READ 16-BIT ----------
int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  return (Wire.read() << 8) | Wire.read();
}

// ---------- WAKE MPU ----------
void wakeMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);   // PWR_MGMT_1
  Wire.write(0x00);   // Wake up
  Wire.endTransmission();
  delay(20);
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  delay(2000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  // Reset MUX
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(100);

  // Wake all 8 MPUs
  for (int i = 0; i < 8; i++) {
    muxSelect(i);
    wakeMPU();
  }
}

// ---------- LOOP ----------
void loop() {

  for (int id = 0; id < 8; id++) {

    muxSelect(id);

    float ax = read16(0x3B);
    float ay = read16(0x3D);
    float az = read16(0x3F);

    // Normalize accel
    float norm = sqrt(ax * ax + ay * ay + az * az);
    ax /= norm;
    ay /= norm;
    az /= norm;

    // Compute tilt
    float roll  = atan2(ay, az) * 180.0 / PI;
    float pitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;

    // Send to Blender
    Serial.print(id);
    Serial.print(",");
    Serial.print(roll);
    Serial.print(",");
    Serial.println(pitch);
  }
  delay(15); // ~60 Hz total for all 8
}
