# OpenSHD GPIO and expansion map

This is the planning allocation in [architecture v0.3](OpenSHD-Architecture-Update-v0.3.md). Confirm exposed pins, the onboard RGB LED connection, and supply behavior on the purchased Hosyond N16R8 revision before layout or use.

## Hosyond GPIO allocation

| Function | GPIO |
|---|---|
| Audio/shared I2C SDA | 5 |
| Audio/shared I2C SCL | 6 |
| Audio BCLK | 7 |
| Audio LRCLK | 8 |
| ESP TX to codec | 9 |
| ESP RX from codec | 10 |
| PTT | 4 |
| ISAC | 15 |
| Encoder CLK | 12 |
| Encoder DT | 13 |
| Encoder click | 14 |
| LED ring data | 11 |
| LED power enable | 21 |
| Shared SD/Flipper SPI SCK | 39 |
| Shared SD/Flipper SPI MOSI | 40 |
| Shared SD/Flipper SPI MISO | 41 |
| SD chip select | 42 |
| Flipper chip select | 16 |
| Flipper UART TX | 1 |
| Flipper UART RX | 2 |
| Flipper power enable | 47 |
| Flipper pin 6 | 38 (provisional) |
| Flipper pin 7 | 48 (provisional) |
| Flipper pin 10 | 17 |
| Flipper pin 12 | 18 |
| Flipper pin 17 | TBD |
| DRV2605L haptics | Shared I2C |
| MAX17048 fuel gauge, if retained | Shared I2C |

The plan assigns 23 conservative GPIOs and two provisional ones. Verify both GPIO38 and GPIO48 before counting on either. Complete coverage still needs one native signal. Evaluate an alternate usable GPIO or an I²C-controlled LED power enable. Keep GPIO35–37 reserved for octal PSRAM, GPIO0/3/45/46 for strapping, GPIO19/20 for native USB, and GPIO43/44 for programming and debug. Native USB access and the two side-facing ports are part of the current mechanical fit. [Espressif DevKitC-1 revision and power reference](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)

The A166 uses the same bench audio assignments. GPIO17 and GPIO18 are planned for expansion. The LED and Flipper power enables are production planning assignments. The bench LED can use the common switched 5 V rail with the existing AHCT buffer.

## External Flipper Zero connector

Use the exact 8+10-pin mating geometry and original external pin numbering. The socket and all supporting parts are an optional population area on the common PCB. Native OpenSHD drivers must qualify each accessory. GPIO connectivity establishes neither analog nor alternate-function behavior. [Flipper GPIO and modules](https://docs.flipper.net/zero/gpio-and-modules) · [Flipper schematics](https://docs.flipper.net/zero/development/hardware/schematic/)

| Flipper contact | Original role | OpenSHD assignment |
|---:|---|---|
| 1 | 5 V supply | Protected switched 5 V |
| 2 | PA7 / MOSI | GPIO40 |
| 3 | PA6 / MISO | GPIO41 |
| 4 | PA4 / SPI CS | GPIO16 |
| 5 | PB3 / SCK | GPIO39 |
| 6 | PB2 auxiliary | GPIO38 provisional |
| 7 | PC3 auxiliary/analog | GPIO48 provisional |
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

The proposal accounts for 17 of 18 contacts, including two provisional GPIOs. Pin 17 remains open. Use a distinct chip select for SD and Flipper SPI. Verify that deselected devices release MISO and that SD starts in SPI mode. Include default-off current-limited accessory supplies, signal protection, and isolation where needed to contain external bus faults and backfeed. Fit checks still need to resolve fully seated interference at the nose.
