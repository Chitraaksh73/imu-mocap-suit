# Stage 4 - two IMUs driving the right forearm and hand bones of a Blender MetaRig.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import bpy
import serial
import threading
import math

# ---------- SERIAL ----------
ser = serial.Serial('COM5', 115200, timeout=1)  # CHANGE PORT
# ---------- METARIG ----------
arm = bpy.data.objects["MetaRig"]
hand = arm.pose.bones["hand.R"]
fore = arm.pose.bones["forearm.R"]
hand.rotation_mode = 'XYZ'
fore.rotation_mode = 'XYZ'
# ---------- SERIAL THREAD ----------
def read_serial():
    while True:
        try:
            line = ser.readline().decode().strip()
            if not line:
                continue
            sid, roll, pitch = map(float, line.split(","))
            if int(sid) == 0:
                # HAND
                hand.rotation_euler[0] = math.radians(roll)
                hand.rotation_euler[1] = math.radians(pitch)
            elif int(sid) == 1:
                # FOREARM
                fore.rotation_euler[0] = math.radians(roll)
                fore.rotation_euler[1] = math.radians(pitch)
        except:
            pass
# ---------- START THREAD ----------
threading.Thread(target=read_serial, daemon=True).start()
