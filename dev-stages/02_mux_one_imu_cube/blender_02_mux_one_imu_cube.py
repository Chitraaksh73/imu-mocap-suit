# Stage 2 - first test of the TCA9548A I2C multiplexer: one MPU9250 behind the mux rotating a cube in Blender over USB serial.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import serial
import bpy
import math
ser = serial.Serial('COM5', 115200)  # CHANGE COM PORT
cube = bpy.data.objects["Cube"]
def update():
    try:
        line = ser.readline().decode().strip()
        pitch, roll = map(float, line.split(","))
        cube.rotation_euler[0] = math.radians(pitch)
        cube.rotation_euler[1] = math.radians(roll)
    except:
        pass
    return 0.02  # 50 Hz
bpy.app.timers.register(update)
