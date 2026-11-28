# IMU Motion Capture Suit

A low-cost, wearable motion capture suit built from **8 × MPU9250 IMUs**, a **TCA9548A I²C multiplexer** and an **ESP32**. It streams body orientation over **Wi-Fi (UDP)** and animates a rigged 3D character in **Blender** in real time.

Built as our final-year B.E. (ECE) major project at Jyothy Institute of Technology, Bengaluru (VTU, 2025–26). Commercial mocap suits cost lakhs; this one is built from hobby-grade parts and open-source tools.

<p align="center">
  <img src="images/hand-sensor.jpg" width="32%" alt="IMU mounted on the hand">
  <img src="images/demo-1.jpg" width="32%" alt="Hand motion driving a model in real time">
  <img src="images/sensor-placement.png" width="32%" alt="Sensor placement on the body">
</p>

---

## How it works

![Pipeline](images/pipeline.jpg)

1. **Sensing:** eight MPU9250 IMUs are mounted on the head, chest, both upper arms, both forearms and both hands.
2. **Multiplexing:** every MPU9250 has the same I²C address (`0x68`), so each one sits on its own channel of a TCA9548A multiplexer (`0x70`). The ESP32 selects channels 0–7 in turn on a single I²C bus.
3. **Orientation:** for each sensor, the ESP32 reads raw accelerometer registers, normalises the gravity vector and computes **roll and pitch**. At power-on it records the starting pose of every sensor and sends motion *relative* to it, so the wearer's natural stance becomes the zero point.
4. **Wireless:** each reading is sent as a small UDP broadcast packet, `id,roll,pitch`, on port `4210`.
5. **Animation:** a Python script inside Blender listens on that port and rotates the matching bone of the character's rig. Polling runs on Blender's main thread through `bpy.app.timers` (about 50 Hz) to keep Blender stable.

![System architecture](images/system-architecture.jpg)

## Hardware

| Part | Qty | Notes |
|---|---|---|
| ESP32 dev board | 1 | I²C on GPIO21 (SDA) / GPIO22 (SCL) |
| MPU9250 IMU breakout | 8 | AD0 low, address `0x68` |
| TCA9548A I²C multiplexer | 1 | A0–A2 low, address `0x70` |
| Wiring, straps / mounts, 5 V USB power | – | Common ground for everything |

### Sensor map

| Mux channel / ID | Body part | Blender bone |
|---|---|---|
| 0 | Head | `spine.006` |
| 1 | Chest | `spine.003` |
| 2 | Right upper arm | `upper_arm.R` |
| 3 | Right forearm | `forearm.R` |
| 4 | Right hand | `hand.R` |
| 5 | Left upper arm | `upper_arm.L` |
| 6 | Left forearm | `forearm.L` |
| 7 | Left hand | `hand.L` |

**Wiring:** ESP32 3.3 V/GND → TCA9548A VIN/GND; ESP32 GPIO21/22 → TCA9548A SDA/SCL. Each MPU9250's SDA/SCL goes to the matching SDx/SCx channel of the mux, with power and ground shared.

## Repository layout

```
firmware/mocap_wireless/   Final ESP32 firmware (8 IMUs, Wi-Fi UDP, pose calibration)
blender/                   Final Blender receiver script
dev-stages/                Step-by-step development history, 1 IMU -> 8 IMUs -> wireless
docs/project-report.pdf    Full project report
images/                    Photos and diagrams
```

## Running it

**1. Flash the ESP32**
- Open `firmware/mocap_wireless/mocap_wireless.ino` in the Arduino IDE with the ESP32 board package installed.
- Set `ssid` and `password` to your Wi-Fi network or phone hotspot, then upload.
- Power on and **hold the starting pose still for about 1 second** while it calibrates.

**2. Set up Blender**
- Add a human armature (enable the Rigify add-on → *Add → Armature → Human (Meta-Rig)*) and **rename the object to `MetaRig`**.
- Parent a humanoid mesh to it with automatic weights.
- Connect the PC to the same Wi-Fi network as the ESP32.

**3. Run the receiver**
- In Blender, open the *Scripting* tab, load `blender/mocap_receiver_udp.py` and click *Run Script*.
- Move, and the character follows.

## Development journey

The suit was built up one step at a time; each stage is kept in `dev-stages/` with its firmware and Blender script.

| Stage | What it proved |
|---|---|
| 01 Right wrist | One IMU over USB serial, complementary filter (accel + gyro) |
| 02 Mux + cube | TCA9548A switching works; one IMU rotates a cube |
| 03 Two cubes | Two same-address IMUs read independently through the mux |
| 04 Right arm | First IMUs driving real rig bones (forearm + hand) |
| 05 Both arms | 4 IMUs, both forearms and hands |
| 06 Wired, 8 IMUs | Full upper body over USB serial |
| 07 Wireless v1 | Same data over Wi-Fi UDP broadcast |
| Final | Start-up pose calibration + main-thread-safe Blender updates |

## Limitations and next steps

- **Roll and pitch only:** the final version uses the accelerometer, so rotation around the vertical axis (yaw) isn't tracked. Next: fuse gyro + magnetometer (Madgwick/Mahony) and send quaternions.
- **Upper body only:** adding thigh and shin sensors needs a second multiplexer or a second I²C bus.
- **Accelerometer during fast moves:** quick movements add acceleration on top of gravity. Gyro fusion (as in stage 01) smooths this.
- **Hardware:** a custom PCB and a battery pack would replace breadboards and loose wires.

## Team

- Chirag Buddivanth G
- Chitraaksh C.A.
- Hithesh M
- Karanam Naveen Kumar

Guided by **Mrs. Smita Agrawal**, Assistant Professor, Dept. of ECE, Jyothy Institute of Technology, Bengaluru.
