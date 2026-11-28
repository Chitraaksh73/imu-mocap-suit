// IMU Motion Capture Suit - final wireless firmware (ESP32)
//
// Reads 8 x MPU9250 through a TCA9548A I2C multiplexer (one sensor per channel,
// all at address 0x68), computes roll/pitch from the accelerometer, subtracts the
// pose captured at start-up, and broadcasts "id,roll,pitch" over Wi-Fi as UDP
// packets on port 4210.
//
// Before flashing: set your Wi-Fi name and password below.
// Hold the starting pose still for ~1 s after power-on while it calibrates.

#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

// ================= PINS =================
#define SDA_PIN 21
#define SCL_PIN 22

// ================= I2C =================
#define MUX_ADDR 0x70
#define MPU_ADDR 0x68

// ================= WIFI =================
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WiFiUDP udp;
const int UDP_PORT = 4210;

// ================= CALIBRATION =================
float roll_offset[8];
float pitch_offset[8];
bool calibrated = false;

// ================= MUX =================
void muxSelect(uint8_t ch) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
  delayMicroseconds(300);
}

// ================= MPU =================
int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  return (Wire.read() << 8) | Wire.read();
}

void wakeMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);   // PWR_MGMT_1
  Wire.write(0x00);   // Wake up
  Wire.endTransmission();
  delay(20);
}

void readAngles(float &roll, float &pitch) {
  float ax = read16(0x3B);
  float ay = read16(0x3D);
  float az = read16(0x3F);

  float norm = sqrt(ax*ax + ay*ay + az*az);
  ax /= norm;
  ay /= norm;
  az /= norm;

  roll  = atan2(ay, az) * 180.0 / PI;
  pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / PI;
}

// ================= SETUP =================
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

  // Wake all MPUs
  for (int i = 0; i < 8; i++) {
    muxSelect(i);
    wakeMPU();
  }

  // -------- INITIAL POSE CALIBRATION --------
  Serial.println("Calibrating initial pose...");
  delay(1000);   // stay still

  for (int i = 0; i < 8; i++) {
    muxSelect(i);
    readAngles(roll_offset[i], pitch_offset[i]);
  }

  calibrated = true;
  Serial.println("Calibration complete.");

  // -------- WIFI --------
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.println(WiFi.localIP());
    udp.begin(UDP_PORT);
  } else {
    Serial.println("\nWiFi failed (check hotspot)");
  }
}

// ================= LOOP =================
void loop() {

  if (!calibrated) return;

  for (int id = 0; id < 8; id++) {

    muxSelect(id);

    float roll, pitch;
    readAngles(roll, pitch);

    // ---- relative motion ----
    roll  -= roll_offset[id];
    pitch -= pitch_offset[id];

    // ---- send UDP ----
    char packet[40];
    snprintf(packet, sizeof(packet), "%d,%.2f,%.2f", id, roll, pitch);

    if (WiFi.status() == WL_CONNECTED) {
      udp.beginPacket("255.255.255.255", UDP_PORT);
      udp.write((uint8_t*)packet, strlen(packet));
      udp.endPacket();
    }

    // Optional debug
    Serial.println(packet);
  }

  delay(15);   // ~60 Hz total
}
