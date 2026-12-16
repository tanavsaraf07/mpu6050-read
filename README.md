## Day 6 (Mon, Dec 14): Splitting the IMU code, references vs pointers

### What I built
- Split the IMU code into its own files:
  - `imu.h`: `SensorData`, `AngleData`, and the signatures of `initializeMPU`, `readSensor`, `calculateAccelAngles`.
  - `imu.cpp`: the function bodies, `readInt16` (private to this file) and the IMU-only constants (`MPU_ADDR`, `REG_PWR_MGMT_1`, `REG_ACCEL_XOUT_H`, `ACCEL_SCALE`, `RAD_TO_DEGREE`).
  - Main sketch: calibration, bias globals, `processGyro`, the complementary filters (α = 0.98 and 0.90), setup and loop.
- Moved the `Serial.print` calls out of the filter into `loop()`, so the filter only does maths.
- Result: flashed and tested with the Python viewer. Both horizons show, and roll and pitch respond in both directions, same as before the split.

### What I learned
- **.h vs .cpp:** the header is the menu (declarations: structs, signatures). The `.cpp` is the kitchen (the one place a function body lives). Bodies in a header get pasted into every includer, causing duplicate definitions at link time.
- **`#pragma once`** stops a header being pasted twice (no struct redefinition).
- **`imu.cpp` needs its own `#include <Wire.h>`**: each `.cpp` is compiled separately and only knows what it includes.
- **Linker error `undefined reference`:** the function was declared in the header but no compiled file had its body. (I hit this when `readSensor` was missing from `imu.cpp`.)
- **Reference vs pointer vs copy:**
  - Copy: a new duplicate; changes don't affect the original.
  - Reference (`T &x`): an alias to the original; can't be null; the call looks normal: `f(x)`.
  - Pointer (`T *x`): holds an address; can be null; use `x->member`; call with `f(&x)`.
  - `const T &x` avoids the copy and blocks modification.
- The call must match the declaration: `&` in a declaration means "reference", `&` in an expression means "address of".

### Experiment (not committed)
Rewrote `readSensor` to take `SensorData *data` (`data->ax`, called as `readSensor(&data)`). It behaved identically.

### Next
Day 7: continue from here.

## Day 5: filter struct, and two alpha values side by side

### What I did
- I put the filter into a `struct`. It keeps its own `alpha`, `roll` and
  `pitch`. A constructor sets `alpha`. In `setup()` I set the start angle
  from the first accelerometer reading.
- `comp_filter` is now a function inside the struct. In `loop()` I only
  pass in what is new each time: `dt`, the gyro values, and the
  accelerometer angles (`const &`).
- I made two filter objects, one with alpha 0.98 and one with alpha 0.90.
  Both get the same sensor data, so I can compare them fairly.
- I made calibration faster: `delay(100)` became `delay(10)`. It takes
  about 5 seconds now, not 50.
- The Python script now shows two live horizons and one chart of roll for
  both filters. (I wrote the serial reading part. The new plot layout was
  written with AI help.)

### The shake test
I pushed the board back and forth along Y without tilting it.
(`Translational_y_accn.png`)
- Both filters still showed roll moving, even though the board did not tilt.
- Alpha 0.90 moved about +/-15 degrees. Alpha 0.98 moved about +/-5 degrees.

### Why this happened
- The accelerometer feels gravity AND any push. My roll formula
  (`atan2(ay, az)`) thinks gravity is the only force. A sideways push adds
  to `ay`, so the roll comes out wrong.
- The gyro measures how fast the board turns, not pushes. So a push does
  not fool it.
- The filter mixes the two. Alpha 0.90 trusts the accelerometer more, so
  more of the push gets through.

### Why not just use alpha = 1?
- A gyro alone drifts. On Day 2 my X gyro was off by about -1.85 deg/s,
  which is about -530 degrees in 5 minutes if I do nothing.
- Alpha close to 1 fixes that drift very slowly.
- So: low alpha lets shaking in. High alpha fixes drift slowly. I need
  a number in the middle.

### Still to do
- G0: outside reviewer (message on 15 Dec).
- `delay(10)` in the main loop makes the sample rate uneven. (15 Dec)
- Calibration should check that the board is still.
## Day 4: cleaning up the filter code

### What I did
- I changed `comp_filter` so it does not use global variables any more.
- Everything it needs is now passed in: the time step, the gyro values, the
  accelerometer angles, alpha, and the filtered angle.
- I tested it on the board. It works the same as before.
- Roll and pitch both move the right way when I tilt the board.
- I tried alpha = 0.9, 0.98 and 0.995 (screenshots are in this repo).

### Why the old code was a problem
The old function used two global variables (`filteredAngles` and `alpha`)
that were not in its brackets. If I called it twice with different alpha
values, both calls would change the same variable. So I could not compare
two filters at the same time. Now the function shows all its inputs, so
nothing is hidden.

### Things I can explain
- **Reference (`&`):** the function can change my variable.
  `readSensor` uses `&` because it must fill my data.
- **`const &`:** the function can read my variable but not change it.
  If I try to change it, the compiler gives an error.
- **By value:** the function gets its own copy. I use this for small
  numbers like `alpha` and `del_t`.
- **`micros()` timing:** `time_now - time_ini` still works when `micros()`
  wraps around, because the numbers are unsigned.
- **Waking the sensor:** the MPU6050 starts asleep. Writing 0 to register
  `0x6B` clears the sleep bit.
- **`endTransmission(false)`:** this sends a repeated START. It keeps the
  I2C bus so I can write the register address and then read, in one go.

### Still to fix
- `acc_angles` should be `const AngleData &`. At the moment it is only
  `AngleData &`.
- The loop still uses `delay(10)`, so the rate is not fixed. (Day 7)
- Calibration takes about 50 seconds. I want to make it faster.
- G0 still needs: a reviewer, and my explanation of why the accelerometer
  is noisy and the gyro drifts.
# MPU6050 Attitude Estimation using ESP8266

A hands-on embedded systems project implementing real-time roll and pitch estimation using an MPU6050 IMU and an ESP8266 NodeMCU.

The project explores raw inertial sensor data, gyroscope calibration, accelerometer-based angle estimation, time-dependent gyroscope integration, and complementary filtering. A Python-based visualiser provides a live artificial-horizon-style representation of the estimated orientation.

## 1. Project Overview

The MPU6050 combines:
- A **3-axis accelerometer**, which measures acceleration along three axes, including gravity.
- A **3-axis gyroscope**, which measures angular velocity around three axes.

Neither sensor provides a perfect orientation estimate independently.

This project implements a complementary filter to combine their measurements and estimate the board's roll and pitch angles in real time.

### Objectives

- Interface an MPU6050 with an ESP8266 over I2C.
- Understand and process raw accelerometer and gyroscope readings.
- Calibrate gyroscope offsets.
- Estimate tilt using accelerometer measurements.
- Integrate angular velocity using measured time intervals.
- Implement a complementary filter in embedded firmware.
- Visualise the resulting angles using Python and Matplotlib.

## 2. Hardware and Software

### Hardware

| Component | Specification |
|---|---|
| Microcontroller | ESP8266 NodeMCU |
| IMU | MPU6050 (GY-521 module) |
| Communication | I2C |
| Computer | Windows PC |

### Software and libraries

- Arduino IDE
- ESP8266 Arduino Core
- Wire library
- Python 3
- NumPy
- Matplotlib
- PySerial

Install the Python dependencies:

```bash
pip install numpy matplotlib pyserial
```

## 3. Hardware Connections

| MPU6050 | ESP8266 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | D2 (GPIO 4) |
| SCL | D1 (GPIO 5) |

The MPU6050 is accessed using I2C address `0x68`.

## 4. Understanding the Sensor Data

The MPU6050 provides raw 16-bit measurements.

For the configured measurement ranges:

**Accelerometer: ±2g**

\[
a = \frac{\text{raw acceleration}}{16384}
\]

**Gyroscope: ±250°/s**

\[
\omega = \frac{\text{raw angular velocity}}{131}
\]

The accelerometer provides information about the direction of gravity when the sensor is stationary or moving with sufficiently low linear acceleration.

The gyroscope measures angular velocity rather than angular position. Therefore, angular displacement must be obtained through integration.

## 5. Accelerometer-Based Angle Estimation

The accelerometer can estimate orientation relative to gravity.

The implemented equations are:

\[
Roll_{acc} =
\operatorname{atan2}(a_y,a_z)
\]

\[
Pitch_{acc} =
\operatorname{atan2}
\left(
-a_x,\sqrt{a_y^2+a_z^2}
\right)
\]

The results are converted from radians to degrees.

**Limitation:** Accelerometer-derived tilt is affected by linear acceleration and sensor noise. The current angle convention also has a limited tilt range and does not represent unrestricted 360° orientation.

## 6. Gyroscope Calibration and Integration

Even when stationary, a gyroscope may report a small non-zero angular velocity. This is called gyroscope bias or offset.

To compensate for this:

1. Collect multiple gyroscope readings while the sensor is stationary.
2. Calculate the average reading for each axis.
3. Subtract the corresponding bias from subsequent measurements.

The angular displacement is then estimated through numerical integration:

\[
\theta_{gyro}(t)
=
\theta_{gyro}(t-\Delta t)
+
\omega(t)\Delta t
\]

The time interval is calculated using `micros()` rather than assuming a perfectly constant sampling interval.

This is important because the actual time between successive sensor readings can vary.

## 7. Complementary Filter

The accelerometer and gyroscope have complementary limitations.

| Accelerometer | Gyroscope |
|---|---|
| Provides an absolute gravity reference | Provides responsive angular motion |
| Susceptible to noise and linear acceleration | Accumulates integration drift |
| Does not accumulate integration error | Does not directly provide absolute orientation |

The complementary filter combines both estimates:

\[
\theta_f =
\alpha\theta_{gyro}
+
(1-\alpha)\theta_{acc}
\]

Where:

- \(\theta_f\): filtered angle
- \(\theta_{gyro}\): integrated gyroscope estimate
- \(\theta_{acc}\): accelerometer-derived angle
- \(\alpha\): filter weighting factor

The current implementation uses:

\[
\boxed{\alpha=0.98}
\]

This gives greater weight to the gyroscope's short-term response while retaining accelerometer-based correction to limit long-term drift.

The filter is implemented independently for roll and pitch.

## 8. Embedded Implementation

The ESP8266 firmware is responsible for the complete sensor-processing pipeline:

1. Initialise the MPU6050.
2. Calibrate gyroscope bias.
3. Read accelerometer and gyroscope measurements.
4. Convert raw readings into physical units.
5. Calculate accelerometer-based angles.
6. Calculate the elapsed time between readings.
7. Integrate gyroscope angular velocity.
8. Apply the complementary filter.
9. Transmit filtered roll and pitch through Serial.

Serial output format:

```text
roll,pitch
-32.03,-84.20
-32.02,-84.20
-32.04,-84.21
```

The serial connection uses a baud rate of `115200`.

## 9. Python Visualisation

A separate Python script receives the filtered angles from the ESP8266 over serial communication.

The visualiser uses:
- PySerial for serial communication.
- NumPy for coordinate transformations.
- Matplotlib for graphical rendering and animation.

The artificial-horizon-style display represents:

- **Roll:** Rotation of the horizon line.
- **Pitch:** Vertical displacement of the horizon line.
- **Reference marker:** A fixed central reference.

The visualisation is a separate display layer. Sensor processing and complementary filtering remain on the ESP8266.

The pitch-to-display displacement is currently a visual scaling choice, not a calibrated physical measurement.

## 10. Validation and Testing

The following tests are intended to evaluate the implementation:

| Test | What it checks | Status |
|---|---|---|
| Stationary sensor | Stability and noise | To be documented |
| Roll movement | Roll-axis response | Axis mapping verified |
| Pitch movement | Pitch-axis response | Axis mapping verified |
| Combined movement | Simultaneous roll and pitch response | Pending |
| Live visualisation | Display follows filtered measurements | Initial prototype working |
| Long-duration stationary test | Residual gyro drift | Pending |

Actual test results and plots should be added here as validation progresses.

## 11. Project Structure

Suggested repository organisation:

```text
MPU6050-Attitude-Estimation/
│
├── firmware/
│   └── mpu6050_complementary_filter.ino
│
├── visualisation/
│   └── attitude_display.py
│
├── results/
│   └── plots/
│
├── media/
│   └── demonstration.mp4
│
└── README.md
```

## 12. Current Limitations and Future Improvements

- Accelerometer-based angle estimation is affected by linear acceleration.
- Gyroscope bias may vary with temperature and time.
- The current angle representation is limited and is not a complete 3D orientation solution.
- The visualiser's pitch scaling and rotation direction may require calibration.
- Long-duration drift and dynamic-motion performance still require further testing.

Possible future improvements include:
- Testing different complementary filter weighting factors.
- Improving calibration and noise characterisation.
- Implementing a quaternion-based orientation estimator.
- Extending the system to full 3D attitude estimation.

## 13. Learning Outcomes

This project focuses on understanding the engineering behind an IMU-based orientation estimation system rather than simply obtaining angle readings.

Key concepts explored:

- I2C communication and register-level sensor interfacing.
- Raw sensor data interpretation.
- Gyroscope bias and calibration.
- Numerical integration and sampling intervals.
- Accelerometer-based tilt estimation.
- Sensor fusion using complementary filtering.
- Serial communication between embedded hardware and Python.
- Real-time graphical visualisation.

---

**Project status:** Complementary filter implemented; validation and documentation of experimental results in progress.
