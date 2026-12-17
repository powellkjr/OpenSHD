# Motion and orientation in Wokwi

## Six-axis MPU6050 bench profile

The optional `wokwi-mpu6050/wokwi.toml` uses Wokwi's native MPU6050 at `0x68`, on GPIO5 SDA and GPIO6 SCL. The firmware reads acceleration and angular velocity as one burst and sends the samples through the shared orientation, gesture, and ring logic. The configured ranges are ±4 g and ±250°/s. The six-axis profile reports magnetic heading as unavailable. Use the custom nine-axis profile below for compass validation. [Wokwi MPU6050 controls](https://docs.wokwi.com/parts/wokwi-mpu6050) · [MPU6050 register map](https://www.invensense.com/wp-content/uploads/2015/02/MPU-6000-Register-Map1.pdf)

From `firmware/` in Git Bash, use the `idf_build` function in the [build guide](README.md#install-and-build):

```bash
idf_build -B build-wokwi-mpu6050 -D SDKCONFIG=sdkconfig.wokwi-mpu6050 \
  -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.wokwi;sdkconfig.defaults.wokwi-mpu6050' build
```

Select `wokwi-mpu6050/wokwi.toml` in VS Code and start the simulator. Use the part's acceleration and rotation controls, then run `imu status` to read its vectors and attitude. A stationary tilt can use `accelY=0.707` and `accelZ=0.707`. Set `accelZ` to 3 g for two short pulses roughly 200 ms apart, with 1 g between them, to exercise double-tap detection. To test absent hardware, temporarily disconnect the virtual MPU6050 SDA connection and restart this profile. Attitude should stay unavailable, and PTT and the ring should still respond. The controlled I²C read-failure and recovery case is covered by the desktop test.

```bash
ctest --test-dir build-host -R 'orientation|mpu6050' --output-on-failure
wokwi-cli lint --offline --warnings-as-errors wokwi-mpu6050
wokwi-cli wokwi-mpu6050 --scenario tests/wokwi-mpu6050-smoke.yaml --timeout 30000
```

The headless run requires a Wokwi CI token. The native profile exercises the bench sensor protocol in simulation. Physical adapter integration, wiring, and mounting validation are tracked in the [bench handoff](../design/OpenSHD-Motion-Sensor-Bench-PCBA-Handoff.md).

## Nine-axis compass profile

The **OpenSHD Orientation Sensors** chip appears in the single-agent and paired Wokwi configurations. Each simulated agent gets its own chip on SDA GPIO5 and SCL GPIO6, sharing the virtual bus with the DRV2605L. Sampling runs in a separate task and the app reads the latest sample without waiting for I²C. The stock diagram can run without the chip.

| Simulated target | Address | Register coverage used by firmware |
| --- | --- | --- |
| LSM6DS3TR-C | `0x6A` | ID at `0x0F`, setup at `0x10–0x12`, output status at `0x1E`, signed little-endian gyro and acceleration at `0x22–0x2D`. The test configuration uses 104 Hz, ±4 g and ±250°/s. |
| QMC6310U | `0x1C` | ID at `0x00`, signed little-endian field at `0x01–0x06`, ready and overflow at `0x09`, setup at `0x0A–0x0B` and `0x29`. The test configuration uses normal mode and ±8 gauss. |

The model provides the register subset needed for polling. It omits FIFO, interrupts, analog noise, exact ODR timing, hardware offsets and self-test. A single pose generates gravity, angular velocity and the magnetic field. The colored axis display shows the pose and the dial shows the scenario heading. A red cross indicates a selected fault.

## Controls and commands

| Wokwi control | Meaning |
| --- | --- |
| Pitch, roll, heading | Pitch `90` and roll `180` are level. Pitch and roll values offset their labels by 90° and 180° respectively. Heading is degrees clockwise from magnetic north. |
| Motion | `0` stationary, `1` oscillating tilt, `2` continuous yaw, `3` shake bursts, `4` double taps, `5` brief reduced-g followed by an impact pulse |
| Fault | `0` normal, `1` magnetic interference, `2` magnetometer absent, `3` inertial sensor absent, `4` magnetic overflow |

- `imu status` prints the timestamp, attitude validity, magnetic sample validity, calibration state, pitch, roll and estimated heading. A heading of `-1` means unavailable.
- `cmd compass on` enables a white magnetic-north indicator interpolated between neighboring LEDs. `cmd compass off` disables it. The compass waits for an available calibrated heading and yields during PTT and playback. `demo.compass` can show an illustrative pointer when real orientation data is absent.
- `cmd accessory scan` rotates the up-and-down scan toward projected gravity. A nearly level ring uses its enclosure-relative vertical direction.
- `imu calibration off` suppresses heading for application tests. `imu calibration on` trusts the virtual chip's ideal fixture again.
- `imu gesture shake`, `imu gesture double-tap`, and `imu gesture tilt` inject interpreted events directly. Use the chip's Motion control to test raw sensor detection and debounce instead.

The body frame is +X right, +Y toward the top of the ring, +Z outward. The world frame is east, magnetic north and up. The timestamp uses monotonic simulator milliseconds. Acceleration is in g, angular velocity in radians per second, and field in µT. The service discards stale inertial data after 250 ms. It qualifies magnetic magnitude and horizontal projection and rejects abrupt jumps after acquiring north. Six-axis operation retains attitude and gravity direction when available, with no absolute heading. The quaternion's yaw may drift during six-axis operation.

The ring and command paths use the same orientation service as the desktop tests. Gesture feedback is suppressed during transmit, receive, active audio and Demo. Voice packs can provide `compass` and `gesture` cues. These checks exercise software behavior in Wokwi. Physical heading, gesture accuracy and power use require measurements. [Sensor selection and validation](../design/OpenSHD-Orientation.md)

## Rebuild and test

From `firmware/` in Git Bash, point `wasi_sdk` at WASI SDK 34.

```bash
wasi_sdk="$PWD/.local/wasi-sdk-34.0-x86_64-windows"
"$wasi_sdk/bin/clang" --target=wasm32-wasip1 -std=c11 -O2 \
  -Wall -Wextra -Werror -Wno-unused-function -nostartfiles \
  -Wl,--import-memory -Wl,--export-table -Wl,--no-entry \
  -o wokwi-chips/openshd-imu.chip.wasm wokwi-chips/openshd-imu.chip.c
node --test tests/openshd-imu.test.mjs
ctest --test-dir build-host -R orientation --output-on-failure
```
