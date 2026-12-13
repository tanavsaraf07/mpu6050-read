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
