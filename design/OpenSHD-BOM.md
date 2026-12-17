# OpenSHD v0.4 bench BOM and production targets

Use the **Hosyond ESP32-S3 N16R8** with the **M5Stack Atomic Audio 3.5 Base (A166)** and its onboard **ES8311 mono audio codec**. Quantities below are per beacon. Double the audio and processor parts for a two-beacon push-to-talk test.

## Audio and processor

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | Hosyond ESP32-S3 N16R8 dev board | 16 MB flash, 8 MB PSRAM, and two USB-C receptacles. Mount sideways with both receptacles accessible through the right wall. Check plug fit and header clearance on the purchased board. [Board listing](https://www.amazon.com/dp/B0F5QCK6X5) |
| 1 | M5Stack Atomic Audio 3.5 Base, A166 | The onboard ES8311 handles mono playback and capture through the CTIA TRRS jack. The base also includes a MEMS microphone and the NS4150B speaker amplifier. Use the PCB outside its case. CAD reserves the published case footprint of 47.95 × 24 mm with a provisional 8.5 mm populated-board height. Measure the PCB, jack, and harness before fixing the mount. [Manufacturer documentation](https://docs.m5stack.com/en/atom/Atomic_Audio-3.5_Base) · [Mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf) |
| 1 | Wired 3.5 mm CTIA headset with an inline or boom mic | Reuse the intended headset for the fit and audio tests. A panel extension, if used, must carry all four TRRS contacts. |

The A166 supplies mono playback and captures the headset microphone. Follow the Atom-Bus I²C and I²S assignments in the [current bench design](OpenSHD-Design-Decisions.md). The ESP32 plays default cues from internal flash and optional clips from the shared microSD card.

## Controls, lighting, haptics, and storage

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | Clickable KY-040 rotary encoder | Match the existing Fusion part. Check shaft and bushing length, PCB orientation, connector exit, and click travel against the physical module. |
| 2 | E-Switch `TL1105AF160Q`, normally open tactile switch | Use one for PTT and one for ISAC. The switch body is 6 × 6 mm. Use printed actuators and capture the parts on the fixed frame where supported by the enclosure. [Switch drawing](https://www.digikey.com/en/products/detail/e-switch/TL1105AF160Q/80826) |
| 1 | Tayda 16-pixel WS2812B 5 V ring | 48 mm OD and 31 mm ID, matching the current ring reference. Use a keyed carrier, diffuser, and a detachable three-wire lead for the swappable front. [Exact-size ring](https://www.taydaelectronics.com/ws2812b-16bit-led-5050-rgb-ring-module.html) |
| 1 each | `SN74AHCT125N`, 330 Ω resistor, 100 nF bypass capacitor, and 680 µF capacitor rated at least 6.3 V | The bench uses the common switched 5 V rail for the buffer and ring. A default-off LED load switch such as TPS22918 is a production candidate, subject to inrush and rise-time checks. [Level shifting](https://learn.adafruit.com/neopixel-levelshifter) · [Load switch](https://www.ti.com/product/TPS22918) · [NeoPixel wiring](https://learn.adafruit.com/neopixel-uberguide/best-practices) |
| 1 each | DRV2605L I²C breakout and separate adhesive two-wire 3 V ERM coin motor | Bench candidates. Target 10–12 mm diameter, 3–4 mm thick, 10,000–15,000 RPM, and about 60–100 mA or less. Verify motor voltage, peak draw, rated/overdrive settings and calibration. Mount the motor on the shell and test vibration through clothing. [Driver pinout](https://learn.adafruit.com/adafruit-drv2605-haptic-controller-breakout/pinouts) |
| 1 | Native 3.3 V six-pin SPI microSD breakout | Bench module, approximately 17.9 × 17.9 mm. Verify pull-ups, decoupling, and MISO release. Card insertion is optional. |
| 1 planned | GY-521 MPU6050 breakout | Six-axis bench motion sensor proposed at I²C address `0x68`. Confirm the breakout before updating the Fritzing sketch or ordering. $2–$5 is the handoff's bench estimate. [Bench and PCBA handoff](OpenSHD-Motion-Sensor-Bench-PCBA-Handoff.md) |

## Wearable power and assembly

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | JESSINIE USB-C charge/discharge module | Bench front end, approximately 25 × 17 mm with advertised 5 V / 2 A output. Exact IC, safe current, charge behavior, and load sharing are unverified. Start with one protected cell. |
| 1 | SW3 ESP32 5 V isolation switch (bench) | Opens the connection between switched 5 V and the Hosyond 5 V input. Open SW3 with system power off before connecting PC USB. |
| 2 | Protected 18650 cells and insulated contacts | One selected cell supplies the system and the other stays in reserve. CAD allows Ø18.8 × 69.3 mm per cell. Cell model, charge limits, contact hardware, and removal clearance remain open. |
| 2 | Rear-mounted cell selector SW2 and system power switch SW1 | CAD models SS12F15-family envelopes at 15 mm mounting centers. Select a break-before-make SPDT for SW2 and check DC current limits through the selected cell path. Use the power slide as a low-current enable if it cannot carry the system rail. The sketch shows SS12F15-style parts as wiring references. [Selected switch](https://www.amazon.com/dp/B08SLPWDR9) · [Family drawing](https://www.pic.com.hk/cn/pop/pdf/9slideswitch/ss12f15.pdf) |
| 1 if needed | Adafruit `5580` MAX17048 fuel gauge | On the shared I²C bus. Sense the cell at the charger battery connection and check off-state current with the final harness. [Fuel gauge](https://www.adafruit.com/product/5580) |
| 6 | M5 screws and heat-set inserts | Two front and four battery-door fasteners. Match insert diameter, installation depth, and screw length to the modeled bosses and measured hardware. |
| As fitted | Hosyond carrier or soldered harness, keyed connectors, stranded wire, short shielded audio leads, printed mounts, and M3 hardware for the LED and rotary carrier | Keep the headset harness clear of the switching regulator, ring return, and moving cover. Verify hardware engagement before fixing the carrier stack. |

The rear charging connector feeds the power module. The upper slide controls the system rail and the lower slide selects the active battery. Start bench tests with one cell. Keep common ground and verify isolation of power and signal paths before powering peripherals during USB debugging.

## A15 production study

For current part selections and availability work, use the [A15 main candidates](../hardware/kicad/openshd-A15/candidates.csv), [daughterboard candidates](../hardware/kicad/openshd-A15/faceplate/candidates.csv), and [quote-only inputs](../hardware/kicad/openshd-A15/quote-only/). Preserve all HOLD and DNP assignments. The two boards use a keyed 30-way IDC link. [A15 engineering and procurement status](../hardware/kicad/openshd-A15/cad-status.md)

### Power budget before part selection

The 5 V / 2 A bench label implies 10 W. At an **assumed** 3.0 V converter input and 85% efficiency, this would draw about 3.92 A from the selected path (10 W ÷ 0.85 ÷ 3.0 V). This calculation sets neither a discharge cutoff nor a safe current rating. The reserve cell contributes zero. Measure voltage drop and temperature through the cell protection, contacts, selector, terminals and copper at the actual worst load.

| Measurement | Include |
| --- | --- |
| 5 V | Hosyond during radio TX, amplifier peaks, 16 pixels at maximum supported brightness and startup, accessory limit and downstream regulator input |
| 3.3 V | SD writes, sensors, haptic startup, switched accessories and any codec or NFC loads assigned here. Count each converter input only once upstream. |
| System | Compare simultaneous peaks, sustained operation and sleep with and without an accessory. Include NFC field generation, loaded charging, PC USB transitions, switch-off leakage and low-cell brownout. |

Rail limits, thermal margin, accessory current caps and runtime remain open until measured. Verify automatic isolation of both programming ports from the rear charger and system rail.

## Proposed GPIO assignment

Use the [current Hosyond GPIO map](OpenSHD-GPIO-Map.md) and [current bench wiring checklist](OpenSHD-Bench-Wiring-Checklist.md) for the A166 and related controls.

## Fit and audio checks before freezing the enclosure

1. Use the board outlines as CAD references and measure the assembled Z-height, inserted headset and USB plugs, and cable bend envelopes. Check the antenna location and the tray’s full swing with the harness installed.
2. Record and play back through the intended CTIA headset on the S3. Confirm the microphone channel, set gain using quiet and loud speech, and check both ear channels. Use 16 kHz, 16-bit mono at the speech-recognition interface. [ESP-SR MultiNet input specification](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/speech_command_recognition/README.html)
3. Listen for noise and clipping with ESP-NOW active, the ring changing brightness, the motor running, and the charger connected. Use two identical audio chains to judge over-the-air intelligibility and latency. Confirm battery runtime and temperature in the actual enclosure before freezing the power layout.
