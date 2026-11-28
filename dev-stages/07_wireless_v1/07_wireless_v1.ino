// Stage 7 - first wireless version: eight IMUs sent as UDP broadcast packets over Wi-Fi.
// Part of the development history - see firmware/ for the final version.

#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

#define SDA_PIN 21
#define SCL_PIN 22

#define MUX_ADDR 0x70
#define MPU_ADDR 0x68

// ---------- WIFI ----------
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WiFiUDP udp;
const int udpPort = 4210;

// ---------- MUX ----------
void muxSelect(uint8_t ch) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
  delayMicroseconds(300);
}

// ---------- MPU ----------
int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2);
  return (Wire.read() << 8) | Wire.read();
}

void wakeMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(20);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("ESP32 BOOTING");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  // Reset MUX
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(100);
  Serial.println("MUX OK");

  // Wake all MPUs
  for (int i = 0; i < 8; i++) {
    muxSelect(i);
    wakeMPU();
  }
  Serial.println("MPUs OK");

  // ---------- WIFI ----------
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - startAttempt < 10000) {  // 10s timeout
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi CONNECTED");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    udp.begin(udpPort);
  } else {
    Serial.println("\nWiFi FAILED (continuing anyway)");
  }
}

void loop() {
  for (int id = 0; id < 8; id++) {

    muxSelect(id);

    float ax = read16(0x3B);
    float ay = read16(0x3D);
    float az = read16(0x3F);

    float norm = sqrt(ax*ax + ay*ay + az*az);
    ax /= norm;
    ay /= norm;
    az /= norm;

    float roll  = atan2(ay, az) * 180.0 / PI;
    float pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / PI;

    char packet[50];
    snprintf(packet, sizeof(packet), "%d,%.2f,%.2f", id, roll, pitch);

    if (WiFi.status() == WL_CONNECTED) {
      udp.beginPacket("255.255.255.255", udpPort);
      udp.write((uint8_t*)packet, strlen(packet));
      udp.endPacket();
    }

    // DEBUG (you WILL see this)
    Serial.println(packet);
  }

  delay(15);
}
