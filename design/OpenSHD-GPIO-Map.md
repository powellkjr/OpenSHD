# OpenSHD GPIO and expansion map

This is the allocation in [architecture v0.4](OpenSHD-Architecture-Update-v0.4.md). “In bench sketch” indicates saved connections in the [dual-cell wiring reference](OpenSHD-Bench-Wiring-Checklist.md). Verify exposed pins, the onboard RGB LED, and power behavior on the purchased Hosyond N16R8 revision before wiring or layout.

## Hosyond GPIO allocation

| Function | GPIO | Status |
|---|---|---|
| Audio/shared I2C SDA | 5 | In bench sketch |
| Audio/shared I2C SCL | 6 | In bench sketch |
| Audio BCLK | 7 | In bench sketch |
| Audio LRCLK | 8 | In bench sketch |
| ESP TX to codec | 9 | In bench sketch |
| ESP RX from codec | 10 | In bench sketch |
| PTT | 4 | In bench sketch |
| ISAC | 15 | In bench sketch |
| Encoder CLK | 12 | In bench sketch |
| Encoder DT | 13 | In bench sketch |
| Encoder click | 14 | In bench sketch |
| LED ring data | 11 | In bench sketch |
| LED power enable | 21 | Production proposal |
| Shared SD/Flipper SPI SCK | 39 | SD in bench sketch · Flipper share proposed |
| Shared SD/Flipper SPI MOSI | 40 | SD in bench sketch · Flipper share proposed |
| Shared SD/Flipper SPI MISO | 41 | SD in bench sketch · Flipper share proposed |
| SD chip select | 42 | In bench sketch |
| Flipper chip select | 16 | Production proposal |
| Flipper UART TX | 1 | Production proposal |
| Flipper UART RX | 2 | Production proposal |
| Flipper power enable | 47 | Production proposal |
| Flipper pin 6 | — | A16 contact disconnected. GPIO38 goes to NFC VEN. |
| Flipper pin 7 | — | A16 contact disconnected. GPIO48 goes to NFC IRQ. |
| Flipper pin 10 | 17 | Production proposal |
| Flipper pin 12 | 18 | Production proposal |
| Flipper pin 17 | TBD | Unassigned |
| A15 NFC SPI SCK / MOSI / MISO | 39 / 40 / 41 | Historical A15 assignment |
| A16 PN7160 I²C SDA / SCL | 5 / 6 | Shared host I²C bus |
| A16 PN7160 VEN | 38 | J3.10, dedicated output with pulldown |
| A16 PN7160 IRQ | 48 | J3.16, dedicated interrupt input |
| DRV2605L haptics | Shared I2C | In bench sketch · 0x5A · pending hardware check |
| Standard inertial sensor | Shared I2C | LSM6DS3TR-C candidate at 0x6A or 0x6B · polled |
| Standard magnetometer | Shared I2C | QMC6310U candidate at 0x1C · polled |
| MAX17048 fuel gauge, if retained | Shared I2C | Optional · pending power tests |

## Routing blockers

The common board reserves 17 GPIOs for base functions and six more for expansion (1, 2, 16, 17, 18, 47). A16 assigns GPIO38 and GPIO48 to NFC, leaving Flipper contacts 6, 7 and 17 unassigned. Verify the carrier pin markings. Revisions of the ESP32-S3 DevKitC reference put the RGB LED on GPIO48 or GPIO38. If the installed Hosyond connects its RGB LED to either NFC signal, isolate the LED data connection and disable its firmware driver before NFC bring-up. [Espressif DevKitC v1.0](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.0.html) · [v1.1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)

Keep GPIO35–37 reserved for octal PSRAM, GPIO0/3/45/46 for strapping, GPIO19/20 for native USB, and GPIO43/44 for programming and debug. Check the actual 44-pin carrier against the [Espressif reference](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html). The [board constants](../firmware/main/board.hpp) agree with the controls, LED data and SD rows. The [simulator shortcuts](../firmware/main/board.cpp) on 1, 2 and 16 conflict with expansion if enabled on physical hardware.

Before routing, check whether the codec needs MCLK, amplifier enable or jack detect, and whether the PMIC needs a status interrupt. Moving both slow power enables to an I²C expander would free at most two pins. Verify reset defaults and bus-fault behavior first. Keep SPI timing, IRQ and 1-Wire native. No remapping is approved.

| Bus | Acceptance test |
| --- | --- |
| SPI | Hold all selects inactive at reset. Initialize SD in SPI mode with other devices deselected. Check each device's mode and clock, MISO release, and 3.3 V logic compatibility with each switched rail on and off. Exercise the SD and Flipper bus during NFC activity. |
| I²C | Inventory actual addresses including codec, PMIC, optional gauge, and accessories. The three numeric production sensor/driver addresses above do not overlap. Measure combined pull-ups, rise times and leakage into unpowered options. Check recovery with an accessory holding SDA low. |

The A166 uses the same bench audio assignments. GPIO17 and GPIO18 are planned for expansion. The LED and Flipper power enables are production planning assignments. The bench LED can use the common switched 5 V rail with the existing AHCT buffer.

## External Flipper Zero connector

Use the exact 8+10-pin mating geometry and original external pin numbering. Fit the socket and all supporting parts on every PCB. Native OpenSHD drivers must qualify each accessory. GPIO connectivity establishes neither analog nor alternate-function behavior. [Flipper GPIO and modules](https://docs.flipper.net/zero/gpio-and-modules) · [Flipper schematics](https://docs.flipper.net/zero/development/hardware/schematic/)

| Flipper contact | Original role | OpenSHD assignment |
|---:|---|---|
| 1 | 5 V supply | Protected switched 5 V |
| 2 | PA7 / MOSI | GPIO40 |
| 3 | PA6 / MISO | GPIO41 |
| 4 | PA4 / SPI CS | GPIO16 |
| 5 | PB3 / SCK | GPIO39 |
| 6 | PB2 auxiliary | Disconnected on A16 |
| 7 | PC3 auxiliary/analog | Disconnected on A16 |
| 8 | GND | GND |
| 9 | 3.3 V supply | Protected switched 3.3 V |
| 10 | PA14 / SWCLK | GPIO17 |
| 11 | GND | GND |
| 12 | PA13 / SWDIO | GPIO18 |
| 13 | PB6 / UART TX | GPIO1 |
| 14 | PB7 / UART RX | GPIO2 |
| 15 | PC1 / I2C SDA | GPIO5 |
| 16 | PC0 / I2C SCL | GPIO6 |
| 17 | PB14 / 1-Wire | TBD |
| 18 | GND | GND |

A16 leaves contacts 6, 7 and 17 open. Use a distinct chip select for SD and Flipper SPI. Verify that deselected devices release MISO and that SD starts in SPI mode. Include default-off current-limited accessory supplies, signal protection, and isolation where needed to contain external bus faults and backfeed. Fit checks still need to resolve fully seated interference at the nose.
