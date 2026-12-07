# Hosyond GPIO budget and Flipper expansion

Planning draft for the OpenSHD two-layer carrier. The assignments preserve the [bench wiring](openshd-bench-wiring.svg). They have been checked against the 44-pin board representation bundled in the [Fritzing sketch](OpenSHD-Bench.fzz) and the ESP32-S3 pin restrictions. Verify the purchased Hosyond revision and test the interfaces on hardware before freezing the pinout. KiCad remains on hold.

## Main carrier GPIO

Budget **23 low-risk header GPIOs** for this pass. These are GPIO1, 2, 4–18, 21, 39–42, and 47. Exclude GPIO35–37 for octal PSRAM, GPIO0/3/45/46 for boot strapping, GPIO19/20 for native USB, and GPIO43/44 for the board's UART programming/debug path. Also exclude both GPIO38 and GPIO48 until the purchased board's RGB LED wiring is confirmed. GPIO39–42 can be routed as ordinary GPIO here, with programming and debug on USB or the board's serial bridge. [Hosyond board listing](https://www.amazon.com/dp/B0F5QCK6X5) · [Espressif GPIO guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/gpio.html) · [DevKitC revision differences](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)

| Function | Hosyond GPIO | GPIO count |
| --- | --- | ---: |
| A166 control and playback/capture | 5 SDA, 6 SCL, 7 BCLK, 8 LRCK, 9 ESP TX to DSDIN, 10 ESP RX from ASDOUT | 6 |
| PTT, ISAC, and KY-040 | 4 PTT, 15 ISAC, 12 encoder CLK, 13 DT, 14 click | 5 |
| 5 V LED ring data | 11 through SN74AHCT125N and 330 Ω | 1 |
| DFPlayer UART | 17 ESP TX through 1 kΩ, 18 ESP RX | 2 |
| ESP32 microSD in SPI mode | 39 SCK, 40 MOSI, 41 MISO, 42 SD CS. Share the three bus lines with the dock. | 4 |
| LED-ring power switch | 21 enable | 1 |
| Expansion dock power switch | 47 enable, default off | 1 |
| Expansion SPI select | 16 CS, independent of microSD | 1 |
| Expansion UART | 1 host TX, 2 host RX | 2 |
| Haptics and battery monitoring | Proposed DRV2605L and MAX17048 on GPIO5/6 I²C. Use I²C control and polling without assigning trigger or alert pins. | 0 additional |
| **Total** | **14 fixed by the bench, 9 assigned here, 0 unallocated** | **23** |

The physical power switch needs no GPIO. The ESP32 microSD interface and the DFPlayer's own card are independent. Core firmware boots and provides basic headset cues without either card. The I²C haptic driver and fuel gauge are candidates from the [earlier BOM](OpenSHD-BOM.md), chosen here to show the full UART-and-SPI budget. If we use the v0.2 battery ADC and PWM motor driver instead, GPIO1 can read the battery divider and GPIO2 can drive the motor stage. That option keeps expansion SPI and I²C and gives up the dedicated accessory UART on the dock. [I²C addresses for the haptic driver and fuel gauge](https://learn.adafruit.com/i2c-addresses/the-list)

Keep the A166's I²S signals inside the carrier. Keep accessory chip select inactive while microSD enters SPI mode, and require the shield to release MISO when deselected. Protect the internal I²C devices from an external device holding the bus low. [ESP-IDF shared SPI startup requirements](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/sdspi_share.html)

## External Flipper Zero socket

This is the mapping for a **direct-wired shield** using the UART-capable plan above. It can also be used to evaluate a fixed socket on the carrier. The 18 contacts include two supply pins, three grounds, and 13 signal positions. Eight signal positions can be wired in this plan, five through already shared buses. The remaining five need module-specific circuitry or a different allocation. A complete one-to-one breakout with those five positions on independent native GPIO would need **28 GPIOs**, even with the I²C fuel gauge and haptic driver.

| Flipper pin | Flipper label and common role | Direct-wired shield mapping |
| ---: | --- | --- |
| 1 | 5 V supply | Switched, current-limited accessory 5 V |
| 2 | PA7 / SPI MOSI | GPIO40, shared with microSD |
| 3 | PA6 / SPI MISO | GPIO41, shared with microSD |
| 4 | PA4 / SPI CS | GPIO16 |
| 5 | PB3 / SPI SCK | GPIO39, shared with microSD |
| 6 | PB2 / auxiliary GPIO | Open in the baseline. Dedicated interrupt or control on a module-specific shield. |
| 7 | PC3 / auxiliary GPIO or analog | Open in the baseline. Implement on the shield if the selected module requires it. |
| 8 | GND | Common ground |
| 9 | 3.3 V supply | Regulated accessory 3.3 V from the shield |
| 10 | PA14 / SWCLK | Open in the baseline |
| 11 | GND | Common ground |
| 12 | PA13 / SWDIO | Open in the baseline |
| 13 | PB6 / primary UART host TX | GPIO1 → module RX |
| 14 | PB7 / primary UART host RX | GPIO2 ← module TX |
| 15 | PC1 / I²C SDA or alternate UART host TX | GPIO5 SDA through accessory-side isolation. Alternate UART requires different shield routing. |
| 16 | PC0 / I²C SCL or alternate UART host RX | GPIO6 SCL through accessory-side isolation. Alternate UART requires different shield routing. |
| 17 | PB14 / 1-Wire | Open in the baseline |
| 18 | GND | Common ground |

The GPIO map describes digital bus wiring. Analog functions, alternate UART, and SWD each need explicit support to claim module compatibility. The external socket uses 3.3 V logic. The 5 V contact supplies power only. Current limits must come from the OpenSHD power budget and the module being tested. [Flipper Zero GPIO documentation](https://docs.flipper.net/zero/gpio-and-modules) · [18-contact numbering](https://docs.zephyrproject.org/latest/build/dts/api/bindings/gpio/flipper%2Cgpio-header.html) · [Flipper external SPI routing](https://github.com/flipperdevices/flipperzero-firmware/blob/dev/targets/f18/furi_hal/furi_hal_spi_config.c) · [I²C and alternate pin functions](https://wiki.unleashedflip.com/gpio/pinout) · [Expansion UART protocol](https://developer.flipper.net/flipperzero/doxygen/expansion_protocol.html)

## Central shield dock option

A **keyed 18-position internal dock** lets the main carrier reserve height, a mounting point, and a power and signal interface now. The shield can bring the Flipper socket out through a dedicated opening in the print. The dock's 18 positions do not need to copy the external socket's numbering. The base can operate with the dock empty.

| Dock allocation | Positions | Signals |
| --- | ---: | --- |
| Ground and power | 7 | Four ground returns, two switched 5 V contacts, one reserved power contact |
| SPI | 4 | SCK, MOSI, MISO, shield CS |
| I²C | 2 | SDA, SCL |
| UART | 2 | Host TX/RX on the UART-capable map |
| Reserved | 3 | Leave unconnected until a use is defined |
| **Total** | **18** | **Exact physical numbering and connector family are open.** |

This dock can host a simple shield for the eight wired signal positions or a smart shield that uses one host transport and implements module-specific pins locally. Put socket ESD protection, local 3.3 V regulation, and any module-specific isolation, level conversion, or coprocessor on the shield. The carrier still needs a defined power budget, default-off current-limited power, and a keyed, mechanically supported connector. Place the dock within reach of the planned socket opening. Reserve insertion travel, board stack height including mated connectors and components, and retention that transfers external plug forces to the print. There is no reason to size a large access panel until a shield geometry requires one.

**Recommendation.** Use the central dock as the planning baseline and qualify the first modules on a shield. A direct socket makes sense if the chosen modules fit the eight mapped signals. Verify the actual Hosyond pins, first module pin and power requirements, and printed envelope before choosing connector geometry or starting the PCB.
