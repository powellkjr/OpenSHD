# OpenSHD architecture update v0.4

Date: 2026-12-09
Repository: `powellkjr/OpenSHD`
Status: Agreed design direction; electrical and mechanical validation pending.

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

The current [bench sketch](OpenSHD-Bench-v0.3-Dual-Cell.fzz) already omits DFPlayer. The [GPIO map](OpenSHD-GPIO-Map.md) distinguishes existing bench connections from plans and provisional assignments for expansion. Confirm the purchased Hosyond revision before wiring.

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

Standard 9-axis sensing uses the shared 3.3 V I²C bus on GPIO5/6. It is independent of the optional Flipper expansion. The exact sensors, placement and calibration remain provisional. [Motion and orientation addendum](OpenSHD-Orientation.md)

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

The bench uses one JESSINIE module, a break-before-make cell selector with common cell negatives, system switch SW1, and separate ESP32 isolation switch SW3. The sketch is a wiring reference. Direct-load switch and cell ratings still need verification.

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
          SW3 → Hosyond     A166       LED ring + level shifter
                |
        suitable low-current 3.3 V peripherals
```

All grounds common. Keep charging USB-C distinct from ESP32 programming USB. For initial firmware tests, external regulated USB/bench power is also acceptable. Existing TP4056 boards remain useful for other tests but do not supply regulated 5 V or proper standalone load sharing.

Preserve two protected 18650 positions in the enclosure, one selected at a time, not parallel. Use a verified break-before-make selector with appropriate DC current rating and cell charge limits. Start bench tests with one cell. The existing modular carrier supports other battery formats subject to compatible chemistry, voltage and charge current. Physical system power switch remains independent of firmware.

### Production power target

Integrate an appropriate charger/5 V regulator PMIC directly into PCBA. Investigate I2C-enabled IP5306 variant or equivalent; retain MAX17048 if needed for accurate battery readings. BQ24074 plus separate converter remains a fallback, not a rejected technology. Validate charge/discharge protection, low-load automatic shutdown, USB insertion/removal behavior, charge termination, simultaneous charging/operation, temperature and noise. Do not assume uninterrupted pass-through or true power-path behavior. Advertised 2 A is not a guaranteed sustained output at low cell voltage. Verify battery, connector and switch current capacity. Full Flipper accessory load may require a larger shared supply. Test current consumption of core, ring and accessories together.

## 8. USB programming

Bench: dedicated slide switch SW3 opens the link from switched 5 V to the Hosyond 5 V input. Turn system power off at SW1 and open SW3 before plugging in programming USB. The battery can remain installed. Keep common ground and prevent backfeed through 3.3 V and signal paths. Do not assume the exact Hosyond revision provides supply isolation. Simultaneous peripheral-powered debugging requires validated isolation.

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
| Motion and orientation | Compatible 3.3 V I²C breakouts for bench evaluation | Separate inertial and magnetic ICs. Final parts and placement pending. |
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

## 11. Intelligence, voice packs and skill architecture

### Standalone first

The ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) remains the baseline. Do not add a Linux computer or require a phone. ESP-SR MultiNet is the initial candidate for offline predefined English commands; validate recognition accuracy, memory and concurrency with PTT. A general-purpose conversational LLM is not a realistic baseline for this device. Arbitrary spoken names and passphrases remain experimental; use recorded names, constrained input or numeric PIN fallback where appropriate.

Use a common skill/command dispatcher independent of the source of the request. Proposed intelligence tiers:

| Tier | Execution | Purpose |
|---|---|---|
| Standalone | ESP32-S3 | Local commands, device state, communications, accessory skills, prerecorded speech |
| Enhanced | Optional phone over Bluetooth or Wi-Fi | Local speech recognition, natural language, optional local LLM and TTS |
| Extended | Optional home server or cloud | Larger models and advanced processing |

Phone/server integration is an extension, not a dependency. A disconnected phone or failed backend must not impair core PTT or local commands. Keep local ISAC audio separate from transmitted PTT; explicit announcement transmission is a distinct action. Define transport, authentication, permissions and privacy before exposing remote skill execution. Existing llama.cpp home server may be useful as a development backend.

### Modular skills and voice packs

Design a common audio event interface and stable skill identifiers. Each skill should declare required hardware/capabilities, supported commands, parameters, response/event IDs and audio assets. A skill must handle absent hardware and optional voice assets gracefully. Do not implement arbitrary downloaded executable skills until a safe extension mechanism is defined. Keep core communications and audio scheduling independent of accessory skills.

Voice packs should be interchangeable, with a default original voice and optional packs on microSD. A proposed manifest maps stable event IDs to audio files, with version, language, codec/sample rate and optional attribution/license metadata. Resolve optional pack clips first, then fall back to default flash assets or a generic cue. Keep the essential audio set small enough to fit alongside firmware, speech models and partition requirements. Audio playback should support priorities, cancellation and volume, with mixing/ducking policy validated against live PTT.

Use prerecorded phrases for common events and composable fragments for dynamic numbers, units, channel names and status. Evaluate concatenation quality; pre-render frequent complete phrases where it sounds better. A desktop Python generation tool is proposed: ingest a phrase manifest, synthesize using authorized samples or an original synthetic voice, normalize levels, apply consistent radio-style effects, convert to the chosen codec and export a versioned pack. Potential engines include ElevenLabs, OpenVoice V2 and F5-TTS; verify license, permissions and hardware requirements before selecting one. Real-time English TTS on ESP32 is experimental, not a release requirement. Phone/server-generated speech is optional.

The [First Wave ISAC Beacon audio folder](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/tree/master/Audio%20Files) contains 47 MP3s, approximately 2.7 MB, covering startup, authentication, pulse, alerts and interface sounds. Its credit file says most audio was captured from gameplay. It is not established that this is the full game library or that redistribution/voice cloning is authorized. Do not bundle game audio or derived cloned voices in the public repo without appropriate rights. Allow separately supplied user voice packs; distribute original or properly licensed defaults.

For storage planning, 16 kHz mono 16-bit PCM is 1.92 MB/minute; 4-bit ADPCM is approximately 0.48 MB/minute before overhead. A proposed 338-clip custom library averaging two seconds per clip would use about 5.4 MB ADPCM. These are estimates, not partition allocations. MP3 decoding versus ADPCM should be benchmarked on the ESP32, including concurrent communications. No PCB change required for this architecture.

## 12. Manufacturing and builder configurations

Target JLCPCB economic assembly initially, with PCBWay as an alternative and potential Shared Projects distribution channel. Keep KiCad sources manufacturer-independent. Select components before layout based on validated electrical requirements, actual manufacturer part numbers, LCSC numbers, stock, package, assembly classification and alternatives. Prefer basic/preferred extended components when equivalent; do not compromise critical circuits merely to avoid feeder fees. Group factory-assembled parts on one side where practical. Compare real 5-board and 25-board quotes, including setup, feeders, fabrication, assembly, shipping and optional Flipper population. Per-order setup fees mean small individual orders may be expensive. Earlier cost figures are illustrative, not quotes; check current fees at order time.

References: [JLCPCB parts](https://jlcpcb.com/parts), [KiCad JLCPCB tools](https://github.com/Bouni/kicad-jlcpcb-tools), [Fabrication Toolkit](https://github.com/bennymeg/Fabrication-Toolkit), [PCBWay Shared Projects](https://www.pcbway.com/project/). Publish standard and expansion assembly BOM/CPL variants for the same board. Community batch orders are a future option, not a commitment to stock or sell boards.

Do not support a classic ATmega328P Arduino Nano as a drop-in replacement: incompatible footprint/pinout, 5 V logic, limited memory, no native I2S or wireless. Savings are unlikely to justify a separate design and firmware. Consider a minimal ESP32-based cosplay wiring configuration (OpenSHD Lite) using ring, buttons and audio, sharing firmware/voice pack interfaces where practical. Lite is a proposal, not a separate PCB requirement. Standard retains the mandatory microSD footprint with optional card; Expanded adds the Flipper section.

## 13. Haptic hardware and Fritzing parts

Use separate DRV2605L I2C breakout and adhesive two-wire ERM coin motors for bench testing rather than a more expensive combined module. Target 3 V rated, 10–12 mm diameter, 3–4 mm thick, roughly 10,000–15,000 RPM (12,000 RPM typical), preferably 60–100 mA or less. RPM alone does not determine vibration strength. Verify rated/overdrive voltage, current and calibration settings; test vibration transfer through the shoulder enclosure and clothing. Motor mounts to shell independently of driver. Connect VIN to appropriate 3.3 V supply, GND, SDA GPIO5, SCL GPIO6; motor across OUT+/OUT−, IN unused for I2C control. Confirm breakout supply and current budget. DRV2605L address 0x5A. Production integrates driver and retains separate motor.

Bench part references (not confirmed purchases): JESSINIE B0FFS16XW7; WWZMDiB SD B0BV8ZQ81F; single 18650 holder B0D3M6BYQT; electrolytic assortment B0C1VBXCQM; SN74AHCT125N B08R6BCSYC; A166 B0GZ8MNCBT; Hosyond B0F5QCK6X5. Verify actual hardware before wiring.

The [current Fritzing sketch](OpenSHD-Bench-v0.3-Dual-Cell.fzz) includes the corrected microSD drawing and custom JESSINIE, A166, and SS12F15 representations. They are wiring references. The microSD drawing has approximate geometry and needs comparison with the actual WWZMDiB board. The DIYables 44-pin ESP32-S3 substitute, DIP-14 buffer, generic 18650 holder, and polarized capacitor also need physical pin and spacing checks. See [custom Fritzing parts and provenance](fritzing-parts/README.md).

## 14. Implementation and validation order

1. Use the [dual-cell Fritzing sketch](OpenSHD-Bench-v0.3-Dual-Cell.fzz), [61-jumper checklist](OpenSHD-Bench-Wiring-Checklist.md), and [sequence diagram](openshd-breadboard-hookup.svg) for the current bench wiring. Verify the physical connections before applying power. The haptic branch is in the sketch. Validate the physical driver, motor, and 3.3 V budget before powering it.
2. Validate A166 microphone, headset/speaker output selection, internal flash and SD audio playback.
3. Establish two-device ESP-NOW PTT; verify intelligibility and latency.
4. Validate power module under low battery voltage and variable loads, charging transitions, shutdown, temperature and audio noise.
5. Confirm Hosyond GPIO38/48 and resolve final Flipper pin; check shared SPI and I2C fault behavior.
6. Resolve physical connector seating and measure actual components, batteries, fasteners, plugs and harnesses.
7. Select production PMIC, audio circuit, accessory protection and available assembly parts; decide layer count and obtain PCBA quote.
8. Begin KiCad only after relevant bench and mechanical gates pass.

## 15. Additional v0.4 implementation tasks

- Use the [shared party workflow lab](../firmware/PARTY-WORKFLOWS.md) for standalone membership, timer, ready and managed PTT tests. Define leadership recovery, secure admission, and shared request policies before using them across physical units.

- Define skill dispatcher and voice-pack manifest before hardcoding audio filenames. Prototype flash playback and fallback; then optional SD packs, numeric fragments and event priorities.
- Validate local ESP-SR with simultaneous communications; defer phone and server integration until standalone operation works.
- Record manufacturing component candidates and assembly variants; obtain real quotes after schematic and dimensions stabilize.
- Verify inertial and magnetic component availability, placement, calibration and heading during charging, audio and haptics. [Orientation validation](OpenSHD-Orientation.md)
- Validate haptic motor strength in the enclosure and compare the Fritzing representations against the physical parts.
