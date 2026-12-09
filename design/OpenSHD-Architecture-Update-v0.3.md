# OpenSHD architecture update v0.3

Date: 2026-12-08  
Repository: `powellkjr/OpenSHD`  
Status: Agreed design direction; electrical and mechanical validation pending.

## Instructions for Codex

Save this document under `design/OpenSHD-Architecture-Update-v0.3.md`. Reconcile the existing README, design decisions, BOM, GPIO map and bench wiring with this addendum. Preserve historical CAD and design studies. Mark provisional assignments and unvalidated circuits explicitly. Do not freeze the production schematic or start final PCB layout before the bench and mechanical checks below. Review the changes and commit them to the repository.

Suggested commit message: `Document v0.3 architecture decisions and bench power plan`.

## 1. Main PCB and manufacturing

- One common main PCB for standard and Flipper-enabled builds.
- No expansion daughterboard, mandatory secondary processor or mandatory GPIO expander.
- Prefer integrated, factory-assembled surface-mount circuits (PCBA) for production, with ordinary hand-solderable final assembly for builders. Through-hole-only construction is no longer a requirement.
- Use existing development boards and inexpensive breakout modules for bench testing. Do not constrain the final enclosure around temporary breakouts.
- Retain the Hosyond ESP32-S3 N16R8 development board initially; evaluate further integration later.
- Evaluate two versus four PCB layers based on cost, audio noise, RF performance and power routing.
- Publish KiCad sources, Gerbers, BOM, component placement files, firmware and assembly instructions.
- Group all Flipper-specific parts in one clearly marked area of the main PCB. A builder not interested in expansion can omit the entire section without affecting core functionality. Use separate assembly BOMs/placement variants with the same bare PCB.

## 2. Core behavior retained

- Standalone communications and basic ISAC without a phone, internet, SD card or expansion accessory.
- ESP-NOW half-duplex PTT first; party, squad and private addressing thereafter.
- Local ISAC button and voice command processing; commands and passphrases are not transmitted as PTT audio. Start with serial command dispatcher and evaluate ESP-SR MultiNet.
- Dedicated PTT and ISAC buttons; clickable rotary encoder for channel selection and settings; LED ring and haptic feedback.
- Retain KY-040 and 48 mm 16-pixel WS2812B ring as current fitted parts, pending physical tests. Higher pixel count remains a possible later change, not a requirement for this revision.
- Core firmware must tolerate absent optional hardware.

## 3. Audio architecture

**Remove DFPlayer Mini from bench and production.** Its original role was playing stored audio. The ESP32 can read, decode and play audio itself; a DFPlayer cannot serve as a general-purpose microSD breakout.

Development uses M5Stack Atomic Audio 3.5 Base (A166) with ES8311 codec, CTIA TRRS headset and its speaker amplifier. Production target is an integrated A166-equivalent ES8311 circuit on the main PCB, informed by the [published schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166_SCHE_Atomic_Audio-3.5.pdf).

- Validate headset mic, playback, speaker amplifier and software-controlled output selection before replacing the A166.
- Store default ISAC audio in internal flash; allow additional clips on microSD.
- Centralize decoding, volume and potential mixing in ESP32 firmware.
- Eliminate duplicate audio storage and free GPIO17 and GPIO18 previously assigned to DFPlayer UART.
- Preserve the existing I2C/I2S bench assignments; verify codec clock requirements, amplifier control, analog power filtering and routing before final schematic.
- Initial voice transport proposal remains 16 kHz mono, 16-bit PCM capture with IMA ADPCM in 20 ms packets, subject to testing.

## 4. MicroSD

Every production main PCB has a microSD socket; inserting a card is optional. Firmware detects the card and handles absence or failure gracefully. Additional audio, configuration, logs and skill data may reside on the card.

Bench: generic native 3.3 V six-pin SPI microSD breakout, approximately 17.9 x 17.9 mm, with pictured 10 kΩ resistors and ceramic capacitors. Verify actual pull-up wiring and decoupling. Avoid unnecessary 5 V level shifting and ensure MISO releases when deselected.

Production: factory-assembled microSD socket and supporting passives, not the breakout board. Same SPI interface and firmware.

| Breakout | ESP32 |
|---|---|
| 3V3 | 3.3 V |
| GND | GND |
| CLK | GPIO39 |
| MOSI | GPIO40 |
| MISO | GPIO41 |
| CS | GPIO42 |

## 5. Proposed GPIO map

Preserve current bench wiring except removal of DFPlayer. This is a planning allocation, not a verified pinout for the purchased Hosyond revision.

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

Verify GPIO38/48 are exposed and whether the onboard RGB LED loads either pin. The map uses 23 conservative native GPIOs plus two provisional GPIOs. One additional native signal is needed for complete external signal coverage. Investigate another usable GPIO or I2C-controlled LED power enable; do not assume a final solution. Preserve native USB and avoid PSRAM/strapping conflicts. If GPIO38/48 cannot both be reclaimed, revisit the allocation. Also verify analog capabilities where required; GPIO connectivity alone does not establish analog compatibility.

## 6. Flipper expansion

Exact Flipper Zero physical mating geometry and external pin assignments are mandatory. Existing Flipper accessories should plug in directly without adapter or modification. Native ISAC drivers provide accessory functionality; Flipper firmware compatibility is out of scope. No separate expansion daughterboard.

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

Target all 18 contacts (13 signals and five supply/ground contacts). Currently 17 contacts are proposed, including two provisional GPIOs. Qualify each accessory for electrical levels, alternate functions, timing, analog behavior, power and drivers. Do not claim universal compatibility.

### Optional population area

Include on the main PCB: exact 8+10 pin socket footprint, dedicated regulated 3.3 V accessory supply, current-limited 5 V and 3.3 V outputs, signal protection and routing. Default accessory power off; GPIO47 currently reserved for enable. Investigate appropriate ESD protection, series resistors and bus isolation, referencing original Flipper hardware. Prevent unpowered accessory backfeed and external bus faults from disabling core communications. Shared SPI requires separate chip selects, correct SD initialization and MISO release. Start with power-off insertion/removal.

Preferred incremental component cost under $10, target maximum $15; not a manufacturing quote. Verify total power budget before specifying output current. Existing Flipper accessory supply ratings are reference targets, not guaranteed OpenSHD capabilities.

References: [Flipper hardware schematics](https://docs.flipper.net/zero/development/hardware/schematic/), [GPIO documentation](https://docs.flipper.net/zero/gpio-and-modules), [BabelFin adapter](https://rabbit-labs.com/product/the-babel-fin/).

## 7. Bench power architecture

Use the JESSINIE USB-C charge/discharge module (approximately 25 x 17 mm, advertised 5 V 2 A output) as the new bench power front end. It appears to use an IP5306-family IC; exact chip and variant are unverified. This replaces separate BQ24074 and Pololu regulator modules for the bench, not a final production IC decision.

```
USB-C charging input -> JESSINIE power module <-> selected protected 1S cell
                              |
                         regulated 5 V
                              |
                     physical system switch
                              |
                        common 5 V rail
                  /          |          \
             Hosyond        A166       LED ring + level shifter
                |
        suitable low-current 3.3 V peripherals
```

All grounds common. Keep charging USB-C distinct from ESP32 programming USB. For initial firmware tests, external regulated USB/bench power is also acceptable. Existing TP4056 boards remain useful for other tests but do not supply regulated 5 V or proper standalone load sharing.

Preserve two protected 18650 positions in the enclosure, one selected at a time, not parallel. Use a verified break-before-make selector with appropriate DC current rating and cell charge limits. Start bench tests with one cell. The existing modular carrier supports other battery formats subject to compatible chemistry, voltage and charge current. Physical system power switch remains independent of firmware.

### Production power target

Integrate an appropriate charger/5 V regulator PMIC directly into PCBA. Investigate I2C-enabled IP5306 variant or equivalent; retain MAX17048 if needed for accurate battery readings. BQ24074 plus separate converter remains a fallback, not a rejected technology. Validate charge/discharge protection, low-load automatic shutdown, USB insertion/removal behavior, charge termination, simultaneous charging/operation, temperature and noise. Do not assume uninterrupted pass-through or true power-path behavior. Advertised 2 A is not a guaranteed sustained output at low cell voltage. Verify battery, connector and switch current capacity. Full Flipper accessory load may require a larger shared supply. Test current consumption of core, ring and accessories together.

## 8. USB programming

Bench: removable jumper isolates common external 5 V from the Hosyond 5 V input. Turn system power off and remove jumper before plugging in programming USB; leave the battery installed. Keep common ground and prevent backfeed through 3.3 V and signal paths. Do not assume the exact Hosyond revision provides supply isolation. Simultaneous peripheral-powered debugging requires validated isolation.

Production: automatic power-source isolation using suitable reverse-current protection or power mux; target programming without battery removal or manual jumpers. Verify both USB ports and actual board schematic before finalizing. Charging USB-C connects to power management input, not ESP32 programming port.

## 9. Bench versus production BOM direction

| Function | Bench | Production target |
|---|---|---|
| Processor | Hosyond ESP32-S3 N16R8 | Retain initially |
| Audio | M5Stack A166 | Integrated ES8311 equivalent |
| Audio playback | ESP32 | ESP32 |
| SD | Native 3.3 V SPI breakout | Integrated socket and passives |
| Charger/5 V | JESSINIE module | Integrated PMIC, TBD |
| Fuel gauge | MAX17048 module if needed | Integrated if needed |
| Haptics | DRV2605L module | Integrated driver |
| LED level shifting | SN74AHCT125N | Integrated logic and power control |
| Encoder | KY-040 | Pending fit validation |
| LED ring | 48 mm 16 pixels | Pending fit validation |
| Flipper | Test hardware as needed | Optional population on common PCB |

No DFPlayer and no second microSD. Factory assembly is preferred to purchasing retail breakouts for each finished unit. Prior cost comparisons are estimates, not quotes; get actual manufacturing pricing after schematic, board size and component sourcing are established.

## 10. Mechanical requirements retained

- Original sketch and existing Fusion studies are placement references, not dimensioned final specifications.
- Screw-in modular battery carrier; batteries must clear M5 fasteners.
- Combined faceplate and battery cover tucks on one side and screws on the other.
- Four interchangeable printed hex inserts (PTT, ISAC, antenna, headset), two per side.
- Front plate variant with or without Flipper expansion opening.
- Centered rotary and ring, removable carrier, stepped diffuser; verify knob click and removal clearance.
- Preserve existing six-M5 fastener concept and rear switch/charging arrangement pending fit checks.
- Both Hosyond USB ports remain accessible in current mechanical concept.
- Resolve front-facing Flipper connector interference near full seating; preserve exact external mating geometry.
- Update fit studies as production circuitry replaces temporary breakout dimensions.

## 11. Implementation and validation order

1. Update bench Fritzing and SVG: remove DFPlayer, add SD and JESSINIE, include safe programming isolation.
2. Validate A166 microphone, headset/speaker output selection, internal flash and SD audio playback.
3. Establish two-device ESP-NOW PTT; verify intelligibility and latency.
4. Validate power module under low battery voltage and variable loads, charging transitions, shutdown, temperature and audio noise.
5. Confirm Hosyond GPIO38/48 and resolve final Flipper pin; check shared SPI and I2C fault behavior.
6. Resolve physical connector seating and measure actual components, batteries, fasteners, plugs and harnesses.
7. Select production PMIC, audio circuit, accessory protection and available assembly parts; decide layer count and obtain PCBA quote.
8. Begin KiCad only after relevant bench and mechanical gates pass.

## 12. Repository reconciliation checklist

- `README.md`: current architecture, link this update, retain historical fit references.
- `design/OpenSHD-Design-Decisions.md`: supersede daughterboard, DFPlayer and previous bench power assumptions.
- `design/OpenSHD-BOM.md`: distinguish bench modules from integrated production circuit targets; remove DFPlayer.
- `design/OpenSHD-GPIO-Map.md`: proposed mapping, exact external connector and remaining unverified assignments.
- `design/OpenSHD-Bench.fzz` and `design/openshd-bench-wiring.svg`: update wiring, or explicitly mark older diagrams superseded until editable artifacts can be updated and checked.
- Preserve existing CAD and reference images; do not overwrite geometry without a deliberate mechanical revision.

Review diffs, identify unresolved conflicts, and commit. Do not represent proposed circuits as tested hardware.
