# Stage 1 - one MPU9250 on the right wrist, read with the MPU9250_asukiaaa library; complementary filter (accel + gyro) -> roll,pitch over USB serial.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import bpy
import serial
import threading
import math
ser = serial.Serial('COM5', 115200, timeout=1)  # CHANGE COM PORT
arm = bpy.data.objects["MetaRig"]
bone = arm.pose.bones["hand.R"]
bone.rotation_mode = 'XYZ'
def read_serial():
    while True:
        try:
            line = ser.readline().decode().strip()
            if line:
                roll, pitch = map(float, line.split(","))
                bone.rotation_euler[0] = math.radians(roll)
                bone.rotation_euler[1] = math.radians(pitch)
        except:
            pass
threading.Thread(target=read_serial, daemon=True).start()
