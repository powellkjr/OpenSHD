# OpenSHD design decisions

This record reconciles the current Fusion mock-up, bench design, [wearable BOM](OpenSHD-BOM.md), and the [architecture update v0.4](OpenSHD-Architecture-Update-v0.4.md). KiCad remains on hold pending mechanical and bench checks.

## Agreed direction

- **Core device.** OpenSHD is a standalone wearable with one common main PCB. Core communications and basic ISAC work without a phone, internet service, display, inserted SD card, or expansion module. The full S3 firmware detects optional hardware where supported and keeps the core usable if an accessory fails.
- **Processor.** The Hosyond ESP32-S3 N16R8 is the selected full development and carrier target. Retain the development board initially. Verify the purchased revision, header geometry, and exposed GPIOs before freezing its footprint or allocating spare pins. The XIAO ESP32-C3 remains available for lighter development work.
- **Headset codec.** Use the M5Stack Atomic Audio 3.5 Base (A166) with its CTIA jack, mono playback, and the I²C and I²S connections from the bench design. Fit its PCB outside the factory case for the current mock-up. Production targets an integrated ES8311 circuit after the bench audio checks.
- **Communications and ISAC.** Start with two-device half-duplex PTT over ESP-NOW, then build party, squad, and private addressing. Keep the ISAC button and microphone routing local so commands and passphrases stay off the network. Use ESP-IDF and a serial command dispatcher first, then evaluate ESP-SR MultiNet for predefined commands. The initial voice proposal is 16 kHz mono, 16-bit PCM capture with IMA ADPCM in 20 ms packets. Codec performance, latency, group rules, and authentication remain to be validated.
- **Controls and feedback.** Dedicated PTT and ISAC buttons, a clickable encoder, an addressable LED ring, and haptics are part of the design. The physical power switch works independently of firmware. The KY-040 is the menu control. Rotation selects party or private chat on the default screen and adjusts the active setting on screens such as brightness and volume. The center click acts as select or confirm.
- **Main PCB.** Use one common PCB for standard and Flipper-enabled builds. Put all expansion circuitry in one optional population area with separate assembly BOM and placement variants. The host performs accessory functions in OpenSHD firmware. Factory-assembled SMT is preferred, with hand-solderable final assembly. Evaluate two or four layers for cost, audio noise, RF, and power routing. Publish KiCad sources, Gerbers, BOM, placement files, firmware, and assembly instructions after validation.
- **Storage and playback.** Every production board gets a microSD socket. A card is optional and firmware handles its absence or failure. Default cues live in ESP32 internal flash, with extra clips and other data on microSD. The ESP32 handles playback, decoding, and volume. The DFPlayer and its separate card are retired.
- **Skills and voice packs.** Local buttons, serial controls, and future speech inputs use the same dispatcher with stable skill and event IDs. Default original or licensed cues reside in flash. Optional versioned voice packs on microSD can override individual events, with flash or a generic cue as fallback. Phone and server features are optional extensions. Prototype event priorities, cancellation, and audio behavior during PTT before adding those extensions.
- **Manufacturing.** Standard and Expanded share a bare PCB and differ in assembly BOM and placement data. Evaluate JLCPCB economic assembly and PCBWay using comparable small-batch quotes after the circuit, dimensions, and BOM stabilize. OpenSHD Lite remains an ESP32-based wiring proposal.

Standard 9-axis motion sensing is accepted independently of the optional Flipper expansion. The Hosyond board stays. Sensor parts, placement and calibration are provisional. [Orientation design decision](OpenSHD-Orientation.md)

## Wearable enclosure and power

| Area | Current decision and fit status |
| --- | --- |
| Enclosure | Fusion `testRig` contains the parametric OpenSHD mock-up and the widened Assem1 reference. The 13622 rear cover remains available as a complete reference. Use the current [assembly STEP](<OpenSHD - Mockup Fit Geometry.step>) for solid geometry. The [annotated hand sketch](../references/openshd-annotated-hand-sketch.png) and [redrawn assembly sheet](openshd-sketch-redraw.svg) document the enclosure concept. |
| Faceplate and controls | Center the push-click KY-040 inside the fixed 48 mm, 16-pixel ring. A removable carrier holds the LED ring and rotary. The one-piece faceplate and battery door captures the stepped diffuser, and the knob pulls off first for access. The PTT stays separate. Final carrier fastening and knob click clearance need a physical check. |
| Battery bay | The lift-off door has two raised battery sections and a nominal 5.7 mm valley which blends into the top plate. The screw-in carrier reaches the bottom plate. Both Ø18.8 × 69.3 mm protected 18650 envelopes clear in the assembled Fusion mock-up. Select the cells and contacts, then check removal travel and harness clearance. |
| Fasteners | Two M5 screws secure the wraparound front plate. Four M5 screws secure the battery door. CAD uses Ø5.5 mm clearance holes and provisional Ø6.8 mm heat-set insert pilots. Match the inserts and screw lengths to the measured hardware. |
| Rear panel | Two SS12F15-family slide switches are stacked above the USB-C charging opening. Top to bottom, the order is system power, battery selection, and charging USB-C. The modeled envelopes clear the lid, tray, and battery pair. Verify the purchased switches and the charge connector before finalizing the openings. |
| Cell selection | Wire one protected 1S cell at a time to the battery input of the bench power module. The battery selector switches the two positives with a common negative and must open the first contact before closing the second. Rear USB-C feeds the charging input, and the upper power switch controls the system load. Size the power path and verify actual DC switch ratings before wiring. |
| USB programming | Mount the Hosyond sideways. Both USB-C receptacles are accessible through the right wall's 23.3 × 6.9 mm cutout. The modeled straight plug paths clear the chassis and front wrap. Rear USB-C serves the charger. |
| Bare A166 | The case-free fit allowance uses 47.95 × 24 mm from the case drawing and an assumed 8.5 mm populated height. It clears the sideways Hosyond in CAD. Measure the actual PCB, jack, connectors, and harness before setting final mounts. [M5Stack mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf) |
| Flipper expansion | The front plate wraps partway up the slope and carries two interchangeable hex openings per side. The front-facing Flipper mating reference and Video Game Module are aligned with the pin banks pointing into the nose. The nose and expansion PCB placeholder still intersect the pins near full seating. The connector openings and seated clearance remain to be resolved. |

## Bench wiring and power

Use the [dual-cell Fritzing sketch](OpenSHD-Bench-v0.3-Dual-Cell.fzz), [61-jumper checklist](OpenSHD-Bench-Wiring-Checklist.md), and [sequence diagram](openshd-breadboard-hookup.svg). The sketch shows A166, KY-040, PTT, ISAC, the ring, and native 3.3 V microSD on GPIO39/40/41/42 (SCK/MOSI/MISO/CS). Verify the card breakout's pull-ups, decoupling, and MISO release. The earlier single-cell sketch and diagram are historical.

Start testing with one protected 1S cell. Two holders share ground and SW2 selects one positive at a time. Select a break-before-make switch rated for actual charge and discharge current. One JESSINIE USB-C charge/discharge module supplies the bench. Its IC, current capability, charge settings, load sharing, and low-load shutdown remain unverified. External regulated bench power is an option for initial firmware work. Production targets an integrated PMIC, with BQ24074 plus a converter as a fallback.

SW1 controls the common system 5 V rail. SW3 opens the link from that rail to the Hosyond 5 V input. Open both switches before plugging in PC USB. Keep grounds common and verify isolation from peripheral power and signal paths before debugging with peripherals energized. Production targets automatic USB source isolation.

The proposed DRV2605L breakout and separate 3 V ERM coin motor share the A166 I²C bus. The branch is shown in Fritzing. Verify the breakout, 3.3 V budget, driver settings, and motor in the real enclosure. See the [haptic bench wiring](OpenSHD-Bench-Wiring-Checklist.md#drv2605l-and-coin-motor).

## Flipper population option

Fit the exact Flipper Zero 8+10-pin interface to the common PCB. The optional area carries the socket, regulated accessory 3.3 V, current-limited switched 5 V and 3.3 V, and signal protection. Default accessory power off. Start with power-off insertion. Prevent backfeed and external bus faults from interrupting core functions. The [connector map](OpenSHD-GPIO-Map.md#external-flipper-zero-connector) shows 17 proposed contacts including two provisional GPIOs. Pin 17 remains unassigned. Qualify accessories individually for signal behavior, power, and drivers. The target incremental parts cost is under $10, with $15 as the planning ceiling. [Flipper hardware and GPIO](https://docs.flipper.net/zero/gpio-and-modules)

## Validation before KiCad

1. Verify A166 capture, headset and speaker playback, and audio from both internal flash and the optional SD card.
2. Run two-device ESP-NOW PTT and measure intelligibility and latency.
3. Test the bench power module at low cell voltage and variable loads. Check charge behavior, USB transitions, backfeed, shutdown, temperature, and audio noise.
4. Verify GPIO38/48, resolve Flipper pin 17, and test SPI release and I²C fault handling.
5. Resolve Flipper seating interference and physically measure the boards, cells, contacts, fasteners, and cable clearances.
6. Choose the production power and audio circuits, accessory protection, and layer count before layout and PCBA quoting.
