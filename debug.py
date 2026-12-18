import serial
import time
import csv

PORT = "COM6"        # change to your port (check Arduino IDE > Tools > Port)
BAUD = 115200
DURATION = 300       # seconds
OUTFILE = "gaps.csv"

ser = serial.Serial(PORT, BAUD, timeout=1)
time.sleep(2)                    # let the board settle after the port opens
ser.reset_input_buffer()

# 1. Make sure the board is in debug mode.
#    In normal mode a line has commas; in debug mode it is one integer.
line = ser.readline().decode(errors="ignore").strip()
line = ser.readline().decode(errors="ignore").strip()   # read twice: first may be partial
if "," in line:
    ser.write(b"D")              # toggle into debug mode
    time.sleep(0.2)
    ser.reset_input_buffer()

# 2. Record
valid = 0
skipped = 0
start = time.time()

with open(OUTFILE, "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["sample_index", "gap_us"])

    while time.time() - start < DURATION:
        raw = ser.readline().decode(errors="ignore").strip()
        try:
            gap = int(raw)
        except ValueError:
            skipped += 1
            continue
        writer.writerow([valid, gap])
        valid += 1

ser.close()
print("valid lines:", valid)
print("skipped lines:", skipped)