# Stage 6 - all eight IMUs (head, chest, both upper arms, forearms and hands) streaming over USB serial.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import bpy
import serial
import threading
import math

# ---------- SERIAL ----------
ser = serial.Serial('COM5', 115200, timeout=1)

# ---------- METARIG ----------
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

# ---------- SERIAL THREAD ----------
def read_serial():
    while True:
        try:
            line = ser.readline().decode().strip()
            if not line:
                continue

            sid, roll, pitch = map(float, line.split(","))
            sid = int(sid)

            if sid in bones:
                bone = bones[sid]
                bone.rotation_euler[0] = math.radians(roll)
                bone.rotation_euler[1] = math.radians(pitch)

        except:
            pass

# ---------- START THREAD ----------
threading.Thread(target=read_serial, daemon=True).start()
