# IMU Motion Capture Suit - Blender receiver (final)
#
# Listens for "id,roll,pitch" UDP packets on port 4210 and applies them to the
# bones of a Blender MetaRig named "MetaRig". Socket polling runs on Blender's
# main thread via bpy.app.timers (~50 Hz), which keeps Blender stable.
#
# How to run: open your scene in Blender -> Scripting tab -> open this file -> Run Script.
# The PC and the ESP32 must be on the same Wi-Fi network.

import bpy
import socket
import math

# ================= UDP CONFIG =================
UDP_IP = "0.0.0.0"   # listen on all interfaces
UDP_PORT = 4210

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setblocking(False)          # NON-BLOCKING (important)
sock.bind((UDP_IP, UDP_PORT))

print("UDP listener started")

# ================= METARIG =================
arm = bpy.data.objects["MetaRig"]

bones = {
    0: arm.pose.bones["spine.006"],
    1: arm.pose.bones["spine.003"],
    2: arm.pose.bones["upper_arm.R"],
    3: arm.pose.bones["forearm.R"],
    4: arm.pose.bones["hand.R"],
    5: arm.pose.bones["upper_arm.L"],
    6: arm.pose.bones["forearm.L"],
    7: arm.pose.bones["hand.L"],
}

for b in bones.values():
    b.rotation_mode = 'XYZ'

# ================= STATE =================
latest = {}                 # last received values
roll_offset = {}
pitch_offset = {}
calibrated = set()

# ================= SAFE UPDATE LOOP =================
def update_bones():
    # ---- READ ALL AVAILABLE UDP PACKETS ----
    while True:
        try:
            data, _ = sock.recvfrom(1024)
            sid, roll, pitch = map(float, data.decode().split(","))
            latest[int(sid)] = (roll, pitch)
        except BlockingIOError:
            break
        except Exception:
            break

    # ---- APPLY DATA TO BONES (MAIN THREAD) ----
    for sid, (roll, pitch) in latest.items():

        if sid not in calibrated:
            roll_offset[sid] = roll
            pitch_offset[sid] = pitch
            calibrated.add(sid)
            print(f"Calibrated MPU {sid}")
            continue

        roll -= roll_offset[sid]
        pitch -= pitch_offset[sid]

        if sid in bones:
            bone = bones[sid]
            bone.rotation_euler[0] = math.radians(roll)
            bone.rotation_euler[1] = math.radians(pitch)

    return 0.02   # 50 Hz (safe + smooth)

# ================= START =================
bpy.app.timers.register(update_bones)
