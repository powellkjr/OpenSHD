# OpenSHD | Motion sensor bench and PCBA handoff

> Source handoff. The wiring, parts, and acceptance tests below are planned work. For current firmware and bench status, see [motion and orientation](OpenSHD-Orientation.md). Section 5 records the original implementation checklist.

## Decision

Use a GY-521 MPU6050 (ITG/MPU module) for physical bench testing and the existing native Wokwi MPU6050 component for simulation. Retain full 9-axis sensing as a standard production PCBA requirement, independent of the optional Flipper expansion.

## 1. Bench BOM and Fritzing

Add one GY-521 MPU6050 breakout (3-axis accelerometer and 3-axis gyroscope) to the bench BOM and existing OpenSHD Fritzing breadboard and schematic views. Estimated module cost: $2–$5, not a verified quote. Use a matching Fritzing part and verify its pin labels against the purchased module.

| Module pin | Connection |
|---|---|
| VCC | Existing 3.3 V rail, subject to breakout supply requirements |
| GND | Common ground |
| SDA | ESP32-S3 GPIO5 |
| SCL | ESP32-S3 GPIO6 |
| AD0 | GND (I2C address 0x68) |
| INT | Unconnected for initial polled operation |
| XDA/XCL | Unconnected |

Verify the selected breakout operates reliably from 3.3 V, its I2C pull-ups do not connect to 5 V, and aggregate pull-up resistance on the shared bus is appropriate. Do not add redundant pull-ups without checking existing modules. No additional GPIO allocation is required for polling. Check address conflicts with all existing and optional peripherals.

## 2. Production PCBA BOM

Add the following provisional components to the production BOM, not as retail breakout modules:

| Component | Function | Prior planning estimate | Candidate sourcing reference |
|---|---|---:|---|
| ST LSM6DS3TR-C family (confirm exact orderable MPN) | 3-axis accelerometer + 3-axis gyroscope | $2.05 | https://jlcpcb.com/partdetail/C95230 |
| QST QMC6310U or suitable current-production alternative | 3-axis magnetometer | $0.62 | https://jlcpcb.com/partdetail/C669299 |
| Supporting passives | Decoupling and other datasheet-required components | $0.10 | TBD |
| Total | Full 9-axis sensing | $2.77 | Excludes assembly and sourcing fees |

These are earlier planning estimates, not current verified prices or stock. Confirm exact MPNs, lifecycle, stock, assembly eligibility, footprints, supply and I/O voltages, addresses and required passives against manufacturer datasheets and the assembler library before selecting final components. Do not assume the referenced catalog identifiers match the final MPN. The compass candidate was previously reported out of stock; maintain an alternative shortlist. Use the shared GPIO5/GPIO6 I2C bus where compatible; provide appropriate voltage translation or regulation if required by the final parts. Reserve optional interrupt test pads or routing only if useful and available.

Place the magnetometer as far as practical from the speaker, ERM motor, high-current conductors, steel fasteners and magnetic accessories. Validate hard/soft iron calibration and heading accuracy in the assembled enclosure, including with motor and audio active. Do not commit PCB placement or layout yet.

## 3. Simulator and shared firmware

Use the native Wokwi MPU6050 part: https://docs.wokwi.com/parts/wokwi-mpu6050

- Wire it to the same I2C pins and address as the bench hardware.
- Implement a common motion interface with separate MPU6050 and production sensor drivers.
- Expose acceleration, angular velocity, pitch, roll, relative yaw, optional magnetic heading, calibration status and data validity.
- Use the MPU6050 for tilt, motion, gesture recognition and orientation-aware LED effects. Relative yaw drifts; it cannot provide absolute magnetic heading.
- Inject synthetic magnetometer/heading data for simulator-only compass workflows. Clearly mark injected data and unavailable physical heading; never report invented north on the six-axis bench device.
- Keep sampling, sensor fusion and gesture handling non-blocking so PTT, audio, LEDs and communications remain responsive.
- Gracefully handle absent sensors, I2C faults and unavailable heading. Do not require motion hardware to boot or use core communications.

## 4. Acceptance tests

- Fritzing diagram and bench BOM include the correctly labeled MPU6050 module and wiring.
- Wokwi detects the sensor at 0x68 and reads acceleration and gyroscope values.
- Simulate static tilt, rotation, shake, double tap and inactivity. Verify orientation-aware ring behavior and gesture acknowledgments.
- Simulate missing sensor and I2C read failure; core functionality remains available.
- Verify heading is unavailable without a magnetometer or explicitly injected simulation data.
- Verify production BOM lists the separate motion and magnetometer candidates, supporting passives and provisional costs.
- On physical hardware, validate tilt, drift, gesture thresholds, compass calibration and interference from audio and haptics.

## 5. Codex implementation instructions

Reconcile this addendum with the latest architecture, IMU handoff and current repository contents. Update the bench Fritzing design, bench BOM, production PCBA BOM, I2C/GPIO documentation, simulator and firmware roadmap. Preserve newer validated work and existing hardware assignments. If a matching Fritzing part is unavailable, create or identify a substitute with verified pin mapping and document it. Do not begin final PCB layout. Report changed files, unresolved component sourcing questions and test results. Review, commit and push through the existing local repository workflow.
