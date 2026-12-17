# OpenSHD motion and orientation

Standard OpenSHD units will include nine-axis sensing. The Hosyond ESP32-S3 N16R8 and the optional Flipper expansion remain part of the architecture. The motion subsystem operates independently of that expansion. The current firmware exercises provisional sensors in Wokwi.

The bench handoff proposes a GY-521 MPU6050. The native Wokwi MPU6050 profile exercises six-axis data through the shared orientation service. The physical adapter and Fritzing wiring are pending. The custom Wokwi orientation chip exercises the provisional production register interfaces and magnetic-heading behavior. [Simulator profiles](../firmware/ORIENTATION.md) · [Bench and PCBA handoff](OpenSHD-Motion-Sensor-Bench-PCBA-Handoff.md)

## Parts under evaluation

| Function | Provisional implementation | Review |
| --- | --- | --- |
| Accelerometer and gyroscope | ST LSM6DS3TR-C on the 3.3 V I²C bus, address `0x6A` with SA0 low or `0x6B` with SA0 high | ST lists the exact `-C` variant as active. The suggested JLCPCB listing C95230 names LSM6DS3TR and reports a different FIFO size. Confirm the exact orderable MPN before selecting a footprint or purchasing. [ST product](https://www.st.com/en/mems-and-sensors/lsm6ds3tr-c.html) · [ST datasheet](https://www.st.com/resource/en/datasheet/lsm6ds3tr-c.pdf) · [JLCPCB C95230](https://jlcpcb.com/partdetail/STMicroelectronics-LSM6DS3TR/C95230) |
| Magnetometer | QST QMC6310U at `0x1C` | QST documents `0x1C` for the U variant and `0x3C` for N. The JLCPCB listing showed zero stock when reviewed. Check current availability and assembly eligibility before selection. [QST datasheet](https://qstcorp.com/upload/pdf/202202/%EF%BC%88%E5%B7%B2%E4%BC%A0%EF%BC%8913-52-17%20QMC6310%20Datasheet%20Rev.C%281%29.pdf) · [JLCPCB C669299](https://jlcpcb.com/partdetail/QST-/C669299) |

The handoff's $2–$5 component allowance per unit remains a planning estimate. Assembly charges, placement fees, minimums and exact component prices need a quote. TDK lists the ICM-20948 as EOL, so keep it out of the new-design shortlist. [TDK lifecycle listing](https://www.invensense.tdk.com/en-us/products/9-axis/icm-20948)

## Shared bus and placement

Use the existing 3.3 V domain, GPIO5 SDA and GPIO6 SCL. Polled operation needs no additional GPIO. The provisional addresses above do not overlap the expected ES8311, DRV2605L or MAX17048 addresses. Verify exact device straps, address conflicts with attached I²C accessories, combined pull-up resistance, rise time, rail current and decoupling on the assembled design. Select breakouts explicitly compatible with the 3.3 V bus for bench work. Evaluate interrupt wiring only after measuring low-power requirements. [GPIO and expansion map](OpenSHD-GPIO-Map.md)

Reserve roughly 10 × 10 mm combined for the two devices and passives as an initial planning envelope. Separate the magnetometer from the speaker, ERM motor, steel fasteners, batteries and high-current traces. Record both packages' axes and their transforms into the enclosure frame. Validate hard-iron and soft-iron calibration after final assembly. Measure heading with the speaker, motor, LEDs and charging circuit active before setting any accuracy target. The repository layout and bench wiring references still represent the pre-IMU wiring.

## Firmware scope

The shared service reports pitch, roll, body-to-world quaternion and optional magnetic heading. It estimates attitude with gyro integration and gravity correction, uses calibrated magnetic samples when valid and drops absolute heading when magnetic data fails qualification. Compass mode, gravity-aligned Accessory Scan, and debounced shake, double-tap and tilt feedback run in the simulator. A provisional register reader exercises the virtual chips; the physical sensor adapter, mounting calibration and persistence await finalized parts and measurements.

Motion dimming, sleep and interrupt wake, experimental step counts and fall or inactivity classification are future work. Waypoint and other-agent bearings need a separate position source. The Wokwi fall-like scenario exercises raw acceleration only. [Firmware and simulator guide](../firmware/ORIENTATION.md)
