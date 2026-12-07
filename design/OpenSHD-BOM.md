# OpenSHD Wearable BOM

Use the **Hosyond ESP32-S3 N16R8** with the **M5Stack Atomic Audio 3.5 Base (A166)** and its onboard **ES8311 mono audio codec**. Quantities below are per beacon. Double the audio and processor parts for a two-beacon push-to-talk test.

## Audio and processor

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | Hosyond ESP32-S3 N16R8 dev board | 16 MB flash, 8 MB PSRAM, and two USB-C receptacles. Mount sideways with both receptacles accessible through the right wall. Check plug fit and header clearance on the purchased board. [Board listing](https://www.amazon.com/dp/B0F5QCK6X5) |
| 1 | M5Stack Atomic Audio 3.5 Base, A166 | The onboard ES8311 handles mono playback and capture through the CTIA TRRS jack. The base also includes a MEMS microphone and the NS4150B speaker amplifier. Use the PCB outside its case. CAD reserves the published case footprint of 47.95 × 24 mm with a provisional 8.5 mm populated-board height. Measure the PCB, jack, and harness before fixing the mount. [Manufacturer documentation](https://docs.m5stack.com/en/atom/Atomic_Audio-3.5_Base) · [Mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf) |
| 1 | Wired 3.5 mm CTIA headset with an inline or boom mic | Reuse the intended headset for the fit and audio tests. A panel extension, if used, must carry all four TRRS contacts. |

The A166 supplies mono playback and captures the headset microphone. Follow the Atom-Bus I²C and I²S assignments in the [current bench design](OpenSHD-Design-Decisions.md). The DFPlayer Mini remains an optional path for prerecorded ISAC cues. [DFPlayer Mini](https://wiki.dfrobot.com/dfr0299/docs/20905)

## Controls, lighting, haptics, and storage

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | Clickable KY-040 rotary encoder | Match the existing Fusion part. Check shaft and bushing length, PCB orientation, connector exit, and click travel against the physical module. |
| 2 | E-Switch `TL1105AF160Q`, normally open tactile switch | Use one for PTT and one for ISAC. The switch body is 6 × 6 mm. Use printed actuators and capture the parts on the fixed frame where supported by the enclosure. [Switch drawing](https://www.digikey.com/en/products/detail/e-switch/TL1105AF160Q/80826) |
| 1 | Tayda 16-pixel WS2812B 5 V ring | 48 mm OD and 31 mm ID, matching the current ring reference. Use a keyed carrier, diffuser, and a detachable three-wire lead for the swappable front. [Exact-size ring](https://www.taydaelectronics.com/ws2812b-16bit-led-5050-rgb-ring-module.html) |
| 1 each | `74AHCT125`, `TPS22918`, 330 Ω resistor, 680 µF capacitor rated at least 6.3 V, and local bypass capacitors | Translate LED data to 5 V. Use a default-off load switch and power the buffer from the switched rail. Place the series resistor near the ring and bulk capacitance across its supply. Size the load-switch rise time for the inrush from that capacitor. [Level shifting](https://learn.adafruit.com/neopixel-levelshifter) · [Load switch](https://www.ti.com/product/TPS22918) · [NeoPixel wiring](https://learn.adafruit.com/neopixel-uberguide/best-practices) |
| 1 each | Adafruit `2305` DRV2605L I²C driver and Adafruit `1201` coin motor | Configure the driver for an eccentric rotating mass motor and the motor’s rated voltage. Attach the motor to the shell and keep its wiring separate from the headset mic lead. [Driver](https://www.adafruit.com/product/2305) · [Motor](https://www.adafruit.com/product/1201) |
| 1 optional | Adafruit `4682` 3.3 V microSD breakout and a microSD card | Mount for service with the tray open. The core audio and PTT functions should work without a card. [Breakout](https://www.adafruit.com/product/4682) |

## Wearable power and assembly

| Qty | Part | Integration |
| ---: | --- | --- |
| 1 | Adafruit `4755` BQ24074 USB-C charger | Power-path charger for one selected protected 1S cell. Choose charge current for the actual cell. Reserve a rear USB-C pigtail to the charger input. The Hosyond's side-facing ports provide programming access. [Charger](https://www.adafruit.com/product/4755) · [Wiring and charge-rate settings](https://learn.adafruit.com/adafruit-bq24074-universal-usb-dc-solar-charger-breakout) |
| 2 | Protected 18650 cells and insulated contacts | One selected cell supplies the system and the other stays in reserve. CAD allows Ø18.8 × 69.3 mm per cell. Cell model, charge limits, contact hardware, and removal clearance remain open. |
| 1 | Pololu `4941` U3V16F5 5 V step-up module | Feed from switched charger `OUT`. Power the ring branch and Hosyond 5 V input from the regulated rail. Use one Hosyond supply at a time during programming. Check regulator headroom against minimum battery voltage, charger limits, and simultaneous load. [Regulator curves and board drawing](https://www.pololu.com/product/4941) |
| 2 | DAOKI SS12F15 panel-mount SPDT slide switches | Stack on the rear face above the charge port. The lower switch selects the battery and the upper switch controls system power. CAD uses 15 mm mounting centers. Verify non-shorting changeover and DC current capacity for the selector. Use a low-current load-switch enable for the power slide if the switch cannot carry system current directly. [Selected switch](https://www.amazon.com/dp/B08SLPWDR9) · [Family drawing](https://www.pic.com.hk/cn/pop/pdf/9slideswitch/ss12f15.pdf) |
| 1 | Adafruit `5580` MAX17048 fuel gauge | On the shared I²C bus. Sense the cell at the charger battery connection and check off-state current with the final harness. [Fuel gauge](https://www.adafruit.com/product/5580) |
| 6 | M5 screws and heat-set inserts | Two front and four battery-door fasteners. Match insert diameter, installation depth, and screw length to the modeled bosses and measured hardware. |
| As fitted | Hosyond carrier or soldered harness, keyed connectors, stranded wire, short shielded audio leads, printed mounts, and M3 hardware for the LED and rotary carrier | Keep the headset harness clear of the switching regulator, ring return, and moving cover. Verify hardware engagement before fixing the carrier stack. |

The charging connector runs to the charger input. The Hosyond programming connector serves the development board. Verify the system power and USB service arrangement before connecting both.

## Proposed GPIO assignment

Use the [current Hosyond GPIO map](OpenSHD-GPIO-Map.md) and [bench wiring diagram](openshd-bench-wiring.svg) for the A166 and related controls.

## Fit and audio checks before freezing the enclosure

1. Use the board outlines as CAD references and measure the assembled Z-height, inserted headset and USB plugs, and cable bend envelopes. Check the antenna location and the tray’s full swing with the harness installed.
2. Record and play back through the intended CTIA headset on the S3. Confirm the microphone channel, set gain using quiet and loud speech, and check both ear channels. Use 16 kHz, 16-bit mono at the speech-recognition interface. [ESP-SR MultiNet input specification](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/speech_command_recognition/README.html)
3. Listen for noise and clipping with ESP-NOW active, the ring changing brightness, the motor running, and the charger connected. Use two identical audio chains to judge over-the-air intelligibility and latency. Confirm battery runtime and temperature in the actual enclosure before freezing the power layout.
