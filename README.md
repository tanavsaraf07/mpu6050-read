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
