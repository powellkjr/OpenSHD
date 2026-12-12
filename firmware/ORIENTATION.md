# Motion and orientation in Wokwi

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
