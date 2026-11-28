# Stage 7 - first wireless version: eight IMUs sent as UDP broadcast packets over Wi-Fi.
# Run inside Blender (Scripting tab). Part of the development history - see blender/ for the final version.

import bpy
import socket
import threading
import math

# ---------- UDP SETTINGS ----------
UDP_IP = ""  # listen on all interfaces
UDP_PORT = 4210

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))
sock.setblocking(True)
print("UDP listener started on port", UDP_PORT)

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

# ---------- UDP THREAD ----------
def udp_listener():
    while True:
        try:
            data, _ = sock.recvfrom(1024)
            line = data.decode().strip()
            sid, roll, pitch = map(float, line.split(","))
            sid = int(sid)
            if sid in bones:
                bone = bones[sid]
                bone.rotation_euler[0] = math.radians(roll)
                bone.rotation_euler[1] = math.radians(pitch)
        except Exception as e:
            pass

# ---------- START THREAD ----------
threading.Thread(target=udp_listener, daemon=True).start()
