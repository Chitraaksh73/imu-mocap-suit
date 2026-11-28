# Stage 3 - two MPU9250s with the same I2C address on separate mux channels, each rotating its own cube.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import serial
import bpy
import math
ser = serial.Serial('COM5', 115200)
cube0 = bpy.data.objects["Cube_0"]
cube1 = bpy.data.objects["Cube_1"]
def update():
    try:
        line = ser.readline().decode().strip()
        id, pitch, roll = map(float, line.split(","))
        if int(id) == 0:
            cube0.rotation_euler[0] = math.radians(pitch)
            cube0.rotation_euler[1] = math.radians(roll)
        elif int(id) == 1:
            cube1.rotation_euler[0] = math.radians(pitch)
            cube1.rotation_euler[1] = math.radians(roll)
    except:
        pass
    return 0.01
bpy.app.timers.register(update)
