# OpenSHD breadboard wiring checklist

Current bench wiring for [architecture v0.4](OpenSHD-Architecture-Update-v0.4.md), based on the saved [v0.3 dual-cell Fritzing sketch](OpenSHD-Bench-v0.3-Dual-Cell.fzz). Use this checklist to place jumpers and the [PlantUML diagram](openshd-breadboard-hookup.svg) to trace the connections by device.

## ESP32 in header order

Count from the antenna end on each header. **J1** starts with **3V3** and sits in breadboard row **B**. **J3** starts with **GND** and sits in row **J**. Each header position matches its breadboard column in this sketch. Match the GPIO and supply labels on the actual Hosyond board before wiring. [ESP32-S3 header numbering reference](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)

| ESP32 header pin | Jumper from → to | Destination |
|---|---|---|
| J1-1 · 3V3 | A1 → B51 | KY-040 VCC |
| J1-1 · 3V3 | C1 → I52 | SD1 pin 1 · 3V3 |
| J1-1 · 3V3 | D1 → U2.VIN | DRV2605L 3.3 V power |
| J1-4 · GPIO4 | A4 → I60 | PTT terminal 1 |
| J1-5 · GPIO5 | A5 → A166 pin 4 | SDA |
| J1-5 · GPIO5 | D5 → U2.SDA | DRV2605L on the shared SDA strip |
| J1-6 · GPIO6 | A6 → A166 pin 2 | SCL |
| J1-6 · GPIO6 | D6 → U2.SCL | DRV2605L on the shared SCL strip |
| J1-7 · GPIO7 | A7 → A166 pin 9 | SCLK / BCLK |
| J1-8 · GPIO15 | A8 → I56 | ISAC terminal 1 |
| J1-12 · GPIO8 | A12 → A166 pin 5 | LRCK |
| J1-15 · GPIO9 | A15 → A166 pin 3 | DSDIN, ESP32 audio out |
| J1-16 · GPIO10 | A16 → A166 pin 7 | ASDOUT, ESP32 audio in |
| J1-17 · GPIO11 | A17 → D25 | U1 pin 2 · 1A, ring data |
| J1-18 · GPIO12 | A18 → B48 | KY-040 CLK |
| J1-19 · GPIO13 | A19 → B49 | KY-040 DT |
| J1-20 · GPIO14 | A20 → B50 | KY-040 SW |
| J1-21 · 5V | A21 → SW3.A | ESP32 5 V isolation switch |
| J1-22 · GND | A22 → X22 | Common ground via the X rail |
| J3-6 · GPIO42 | I6 → I51 | SD1 pin 2 · **CS** |
| J3-7 · GPIO41 | I7 → I48 | SD1 pin 5 · **MISO** |
| J3-8 · GPIO40 | I8 → I50 | SD1 pin 3 · MOSI |
| J3-9 · GPIO39 | I9 → I49 | SD1 pin 4 · CLK/SCK |

The ground jumper in the sketch uses **J1-22**. J3-1 is the other header's first GND contact (overall position 23 if you number the rows consecutively). Unlisted ESP32 pins have no jumpers.

## Parts and landing holes

Holes in **A–E** share a strip per column. Holes in **F–J** share a separate strip per column. For example, SD1 CS is in **J51**, and its jumper lands in **I51**. Y is the switched 5 V rail. Z and X are ground rails joined by Z3 → X3. Match rail positions to Fritzing. If your breadboard has split rails, check continuity between the listed holes.

| Part | Pin placement |
|---|---|
| ESP32 | J1 pins 1–22 in holes B1–B22. J3 pins 1–22 in holes J1–J22. |
| U1 · SN74AHCT125N | Pins 1–7 in E24–E30. Pins 8–14 in F30–F24. Notch at the column 24 end. |
| SD1 · 3.3 V SPI reader | Pin 1 3V3 **J52**, pin 2 CS **J51**, pin 3 MOSI **J50**, pin 4 CLK **J49**, pin 5 MISO **J48**, pin 6 GND **J47**. Follow the reader's silkscreen if its pin order differs. |
| KY-040 | CLK **A48**, DT **A49**, SW **A50**, VCC **A51**, GND **A52**. |
| PTT | Terminals 1 and 2 **F60/E60**. Terminals 3 and 4 **F58/E58**. |
| ISAC | Terminals 1 and 2 **F56/E56**. Terminals 3 and 4 **F54/E54**. |
| R1 · 330 Ω | **G63 / E63** across the center gap. |
| C1 · 100 nF | **H42 / H43** between ground and switched 5 V. |
| C2 · 680 µF | Negative **J61**, positive **J62**. |
| U2 · DRV2605L and M1 · 3 V ERM coin motor | Both off-board. Use the terminal labels on the hardware. |

## Power and LED notes

- **Cell selection.** BAT1 positive → SW2.B, BAT2 positive → SW2.A, SW2.COM → PWR1.BAT. Both negatives → PWR1 battery GND. Use a break-before-make selector and verify switch ratings against the actual charge, discharge, and startup currents. The SS12F15 shown in the sketch is rated 0.5 A. [SS-12F15 drawing](https://www.aiitw.com.tw/img/product_pdf/SS-12F15.pdf)
- **System power.** PWR1.OUT → SW1.COM, SW1.A → switched 5 V. The rail feeds A166, ring, U1, and SW3. Charge through PWR1's onboard USB-C port. VIN+ and its adjacent input ground pad are open in the sketch.
- **Programming.** Switch system power off and open SW3 before connecting programming USB to the ESP32. SW3 disconnects the ESP32's 5 V feed. Ground stays common.
- **A166 power.** Pin 6 is 5 V, pin 8 is GND, and pin 1 (3V3) is open in the sketch. [M5Stack pin map](https://docs.m5stack.com/en/atom/Atomic_Audio-3.5_Base#pinmap)
- **LED data.** ESP32 GPIO11 → U1 pin 2 (1A), then U1 pin 3 (1Y) → R1 → ring DIN. U1 pin 1 (1OE) goes to ground to enable that channel. Pins 4, 10, and 13 go to switched 5 V. Pins 5, 7, 9, and 12 go to ground. Outputs 6, 8, and 11 are open. [SN74AHCT125N pinout and package](https://www.ti.com/product/SN74AHCT125/part-details/SN74AHCT125N)

## Every jumper by subsystem

Check off each jumper once. The arrow joins the two physical wire ends. The number in brackets is its Fritzing wire ID.

### Battery, charger, switches and rail feeds

- [ ] **SW2.B → BAT1.+** — BAT1 positive to selector throw B (Wire 529)
- [ ] **SW2.A → BAT2.+** — BAT2 positive to selector throw A (Wire 531)
- [ ] **PWR1.BAT → SW2.COM** — Selected cell positive to charger BAT (Wire 533)
- [ ] **BAT1.- → PWR1.GND (Battery ground)** — BAT1 negative (Wire 123)
- [ ] **BAT2.- → PWR1.GND (Battery ground)** — BAT2 negative (Wire 124)
- [ ] **PWR1.GND (Battery ground) → PWR1.GND (Output ground)** — Tie charger battery and output grounds (Wire 111)
- [ ] **PWR1.GND (Output ground) → Z52 (GND rail)** — Charger ground to Z rail (Wire 112)
- [ ] **PWR1.OUT → SW1.COM** — Charger output to system power switch (Wire 113)
- [ ] **SW1.A → Y51 (5 V rail)** — System switch feeds the Y rail (Wire 114)
- [ ] **Y52 (5 V rail) → SW3.COM** — Y rail to ESP32 isolation switch (Wire 115)
- [ ] **SW3.A → A21** — Isolation switch to ESP32 5V (J1-21) (Wire 116)
- [ ] **Z3 (GND rail) → X3 (GND rail)** — Bridge the Z and X ground rails (Wire 15)
- [ ] **A22 → X22 (GND rail)** — ESP32 GND (J1-22) (Wire 14)

### A166 audio and power

- [ ] **A5 → A166.SDA (pin 4)** — GPIO5 (J1-5) to audio SDA (Wire 1)
- [ ] **A6 → A166.SCL (pin 2)** — GPIO6 (J1-6) to audio SCL (Wire 2)
- [ ] **A7 → A166.SCLK (pin 9)** — GPIO7 (J1-7) to audio bit clock (Wire 3)
- [ ] **A12 → A166.LRCK (pin 5)** — GPIO8 (J1-12) to audio LRCK (Wire 4)
- [ ] **A15 → A166.DSDIN (pin 3)** — GPIO9 (J1-15) to codec data in (Wire 5)
- [ ] **A16 → A166.ASDOUT (pin 7)** — GPIO10 (J1-16) from codec data out (Wire 6)
- [ ] **A166.5V (pin 6) → Y25 (5 V rail)** — A166 switched 5 V (Wire 12)
- [ ] **A166.GND (pin 8) → X9 (GND rail)** — A166 ground (Wire 13)

### microSD power and SPI

- [ ] **C1 → I52** — ESP32 3V3 (J1-1) to SD1 pin 1 (3V3) (Wire 100)
- [ ] **Z54 (GND rail) → I47** — SD1 pin 6 (GND) (Wire 101)
- [ ] **I6 → I51** — GPIO42 (J3-6) to SD1 pin 2 (CS) (Wire 105)
- [ ] **I7 → I48** — GPIO41 (J3-7) from SD1 pin 5 (MISO) (Wire 104)
- [ ] **I8 → I50** — GPIO40 (J3-8) to SD1 pin 3 (MOSI) (Wire 103)
- [ ] **I9 → I49** — GPIO39 (J3-9) to SD1 pin 4 (CLK) (Wire 102)

### Rotary encoder and pushbuttons

- [ ] **A18 → B48** — GPIO12 (J1-18) to encoder CLK (Wire 31)
- [ ] **A19 → B49** — GPIO13 (J1-19) to encoder DT (Wire 32)
- [ ] **A20 → B50** — GPIO14 (J1-20) to encoder SW (Wire 33)
- [ ] **A1 → B51** — ESP32 3V3 (J1-1) to encoder VCC (Wire 34)
- [ ] **C52 → I61** — Encoder ground to common ground (Wire 29)
- [ ] **B52 → I31** — Encoder ground to button ground strip (Wire 35)
- [ ] **A4 → I60** — GPIO4 (J1-4) to PTT terminal 1 (Wire 36)
- [ ] **I58 → H31** — PTT terminal 3 to ground strip (Wire 37)
- [ ] **A8 → I56** — GPIO15 (J1-8) to ISAC terminal 1 (Wire 38)
- [ ] **H54 → G31** — ISAC terminal 3 to ground strip (Wire 39)

### LED buffer, resistor, capacitors and ring

- [ ] **A17 → D25** — GPIO11 (J1-17) to U1 pin 2 (1A) (Wire 7)
- [ ] **D26 → I63** — U1 pin 3 (1Y) to R1 input (Wire 8)
- [ ] **D63 → Ring.IN** — R1 output to ring DIN (Wire 9)
- [ ] **I43 → Y43 (5 V rail)** — Switched 5 V to C1 supply strip (Wire 16)
- [ ] **D27 → Y46 (5 V rail)** — U1 pin 4 (2OE) to switched 5 V (Wire 17)
- [ ] **I28 → Y49 (5 V rail)** — U1 pin 10 (3OE) to switched 5 V (Wire 18)
- [ ] **I25 → Y45 (5 V rail)** — U1 pin 13 (VCC) to switched 5 V (Wire 19)
- [ ] **D30 → Z51 (GND rail)** — U1 pin 7 (GND) (Wire 20)
- [ ] **D24 → Z43 (GND rail)** — U1 pin 1 (1OE) to ground (Wire 21)
- [ ] **D28 → Z47 (GND rail)** — Unused U1 pin 5 (2A) to ground (Wire 22)
- [ ] **I29 → Z49 (GND rail)** — Unused U1 pin 9 (3A) to ground (Wire 23)
- [ ] **I26 → Z45 (GND rail)** — Unused U1 pin 12 (4A) to ground (Wire 24)
- [ ] **I42 → B30** — C1 return to U1 ground strip (Wire 25)
- [ ] **Y59 (5 V rail) → I62** — Switched 5 V to C2 positive strip (Wire 26)
- [ ] **H62 → Ring.VDD** — C2 positive strip to ring VDD (Wire 27)
- [ ] **Z59 (GND rail) → G61** — Ground rail to C2 negative strip (Wire 28)
- [ ] **H61 → Ring.GND** — C2 negative strip to ring GND (Wire 30)
- [ ] **I24 → G43** — U1 VCC strip to C1 supply strip (Wire 534)

### DRV2605L and coin motor

- [ ] **D1 → U2.VIN** — ESP32 3V3 (J1-1 in B1) to driver power (Wire 535)
- [ ] **X11 → U2.GND** — Common ground rail to the driver (Wire 536)
- [ ] **D5 → U2.SDA** — ESP32 GPIO5 (J1-5 in B5), shared with A166 SDA (Wire 537)
- [ ] **D6 → U2.SCL** — ESP32 GPIO6 (J1-6 in B6), shared with A166 SCL (Wire 538)
- [ ] **U2.OUT+ → M1.+** — Driver positive output to the coin motor lead (Wire 539)
- [ ] **U2.OUT− → M1.−** — Driver negative output to the other motor lead (Wire 540)

U2 uses I²C address **0x5A**. Leave its INT/IN terminal open. Both motor leads go to the driver outputs. The sketch uses ESP32 3V3 for U2; verify regulator headroom for motor startup and concurrent loads before powering the build. Check the combined I²C pull-ups, then configure rated voltage, overdrive, and calibration for the actual 3 V ERM motor. The breakout drawing is generic, so match the physical terminals by label. [DRV2605L breakout pinout](https://learn.adafruit.com/adafruit-drv2605-haptic-controller-breakout/pinouts)
