import serial
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque

# ==========================================
# 1. SETTINGS AND SERIAL CONNECTION
# ==========================================

PORT = 'COM6'
BAUD = 115200
HISTORY = 300          # strip chart length in samples

ser = serial.Serial(PORT, BAUD, timeout=0)
ser.reset_input_buffer()
serial_buffer = ""

# Newest readings for the strip chart
roll_a = deque(maxlen=HISTORY)   # alpha 0.98
roll_b = deque(maxlen=HISTORY)   # alpha 0.90

# ==========================================
# 2. FIGURE SETUP
# ==========================================

fig = plt.figure(figsize=(10, 8))
grid = fig.add_gridspec(2, 2, height_ratios=[3, 1.3])
ax_a = fig.add_subplot(grid[0, 0])
ax_b = fig.add_subplot(grid[0, 1])
ax_s = fig.add_subplot(grid[1, :])

# Original horizon endpoints
x = np.array([-1.0, 1.0])
y = np.array([0.0, 0.0])


def make_horizon(ax, title):
    ax.set_xlim(-1.5, 1.5)
    ax.set_ylim(-1.5, 1.5)
    ax.set_aspect('equal')
    ax.grid(True)
    ax.set_title(title)
    line, = ax.plot([], [], linewidth=3, color='blue')
    ax.plot([-0.3, 0.3], [0, 0], 'r--', linewidth=2)   # fixed reference
    ax.plot([0, 0], [-0.08, 0.08], 'r-', linewidth=2)
    text = ax.text(-1.4, 1.3, '', fontsize=11)
    return line, text


line_a, text_a = make_horizon(ax_a, "alpha = 0.98")
line_b, text_b = make_horizon(ax_b, "alpha = 0.90")

# Strip chart of roll for both filters
curve_a, = ax_s.plot([], [], color='blue', label='alpha 0.98')
curve_b, = ax_s.plot([], [], color='orange', label='alpha 0.90')
ax_s.set_xlim(0, HISTORY)
ax_s.set_ylim(-10, 10)
ax_s.set_xlabel("samples (newest on the right)")
ax_s.set_ylabel("roll (deg)")
ax_s.grid(True)
ax_s.legend(loc="upper left")

# ==========================================
# 3. READ ALL COMPLETE LINES FROM SERIAL
# ==========================================

def read_all():
    """Return a list of (roll_a, pitch_a, roll_b, pitch_b) tuples."""
    global serial_buffer

    waiting = ser.in_waiting
    if waiting == 0:
        return []

    serial_buffer += ser.read(waiting).decode('utf-8', errors='ignore')

    lines = serial_buffer.split('\n')
    serial_buffer = lines[-1]          # keep the unfinished last piece

    rows = []
    for line in lines[:-1]:
        parts = line.strip().split(',')
        if len(parts) != 4:            # skips text such as "Gyro calibration complete"
            continue
        try:
            rows.append(tuple(float(p) for p in parts))
        except ValueError:
            continue
    return rows

# ==========================================
# 4. DRAW ONE HORIZON
# ==========================================

def draw_horizon(line, text, roll, pitch):
    theta = np.radians(roll)
    x_rot = x * np.cos(theta) - y * np.sin(theta)
    y_rot = x * np.sin(theta) + y * np.cos(theta) + pitch / 90.0
    line.set_data(x_rot, y_rot)
    text.set_text(f"Roll: {roll:.2f} deg\nPitch: {pitch:.2f} deg")

# ==========================================
# 5. UPDATE EVERYTHING EACH FRAME
# ==========================================

def update(frame):
    rows = read_all()
    if not rows:
        return line_a, line_b, curve_a, curve_b

    for ra, pa, rb, pb in rows:        # every reading goes on the strip chart
        roll_a.append(ra)
        roll_b.append(rb)

    ra, pa, rb, pb = rows[-1]          # horizons show only the newest
    draw_horizon(line_a, text_a, ra, pa)
    draw_horizon(line_b, text_b, rb, pb)

    xs = range(len(roll_a))
    curve_a.set_data(xs, roll_a)
    curve_b.set_data(xs, roll_b)

    low = min(min(roll_a), min(roll_b))
    high = max(max(roll_a), max(roll_b))
    ax_s.set_ylim(low - 5, high + 5)

    return line_a, line_b, curve_a, curve_b


ani = animation.FuncAnimation(
    fig, update, interval=20, blit=False, cache_frame_data=False
)

plt.tight_layout()
plt.show()

ser.close()