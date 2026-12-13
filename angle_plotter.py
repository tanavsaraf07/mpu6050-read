
import serial
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation

# ==========================================
# 1. SERIAL CONNECTION
# ==========================================

ser = serial.Serial('COM6', 115200, timeout=0)
ser.reset_input_buffer()

# Persistent buffer for incomplete serial lines
serial_buffer = ""

# ==========================================
# 2. FIGURE SETUP
# ==========================================

fig, ax = plt.subplots(figsize=(7, 7))

ax.set_xlim(-1.5, 1.5)
ax.set_ylim(-1.5, 1.5)
ax.set_aspect('equal')
ax.grid(True)

ax.set_title("MPU6050 - Artificial Horizon")
ax.set_xlabel("X")
ax.set_ylabel("Y")

# Horizon line: create only once
horizon, = ax.plot([], [], linewidth=3, color='blue')

# Fixed reference symbol
ax.plot([-0.3, 0.3], [0, 0], 'r--', linewidth=2)
ax.plot([0, 0], [-0.08, 0.08], 'r-', linewidth=2)

# Angle display
angle_text = ax.text(
    -1.4, 1.3, '',
    fontsize=11
)

# Original horizon endpoints
x = np.array([-1.0, 1.0])
y = np.array([0.0, 0.0])

# ==========================================
# 3. READ LATEST SERIAL MEASUREMENT
# ==========================================

def read_latest():

    global serial_buffer

    waiting = ser.in_waiting

    if waiting == 0:
        return None

    # Read all currently available bytes
    data = ser.read(waiting).decode('utf-8', errors='ignore')

    serial_buffer += data

    # Separate complete lines
    lines = serial_buffer.split('\n')

    # Keep the incomplete final fragment for next update
    serial_buffer = lines[-1]

    complete_lines = lines[:-1]

    if not complete_lines:
        return None

    # Use the newest complete measurement
    latest_line = complete_lines[-1].strip()

    try:
        values = latest_line.split(',')

        if len(values) != 2:
            return None

        roll = float(values[0])
        pitch = float(values[1])

        return roll, pitch

    except ValueError:
        return None


# ==========================================
# 4. UPDATE HORIZON
# ==========================================

def update(frame):

    result = read_latest()

    if result is None:
        return horizon, angle_text

    roll, pitch = result

    # Convert degrees to radians
    theta = np.radians(roll)

    # Rotate horizon
    x_rot = x * np.cos(theta) - y * np.sin(theta)
    y_rot = x * np.sin(theta) + y * np.cos(theta)

    # Translate vertically according to pitch
    displacement = pitch / 90.0

    y_rot += displacement

    # Update existing line
    horizon.set_data(x_rot, y_rot)

    # Update displayed angles
    angle_text.set_text(
        f"Roll: {roll:.2f} deg\n"
        f"Pitch: {pitch:.2f} deg"
    )

    return horizon, angle_text


# ==========================================
# 5. START LIVE ANIMATION
# ==========================================

ani = animation.FuncAnimation(
    fig,
    update,
    interval=20,
    blit=False,
    cache_frame_data=False
)

plt.tight_layout()
plt.show()

# ==========================================
# 6. CLOSE SERIAL CONNECTION
# ==========================================

ser.close()
