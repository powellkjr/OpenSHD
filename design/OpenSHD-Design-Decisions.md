# OpenSHD design decisions

This record reconciles the current Fusion mock-up, bench design, [wearable BOM](OpenSHD-BOM.md), and the supplied *Project Architecture and Development Plan v0.2*. KiCad remains on hold pending mechanical and bench checks.

## Agreed direction

- **Core device.** OpenSHD is a standalone wearable with one common main PCB. Core communications and basic ISAC work without a phone, internet service, display, inserted SD card, or expansion module. The full S3 firmware detects optional hardware where supported and keeps the core usable if an accessory fails.
- **Processor.** The Hosyond ESP32-S3 N16R8 is the selected full development and carrier target. Verify the purchased revision, header geometry, and exposed GPIOs before using its footprint or allocating spare pins. The XIAO ESP32-C3 remains available for lighter development work.
- **Headset codec.** Use the M5Stack Atomic Audio 3.5 Base (A166) with its CTIA jack, mono playback, and the I²C and I²S connections from the bench design. Fit its PCB outside the factory case in the wearable.
- **Communications and ISAC.** Start with two-device half-duplex PTT over ESP-NOW, then build party, squad, and private addressing. Keep the ISAC button and microphone routing local so commands and passphrases stay off the network. Use ESP-IDF and a serial command dispatcher first, then evaluate ESP-SR MultiNet for predefined commands. The initial voice proposal is 16 kHz mono, 16-bit PCM capture with IMA ADPCM in 20 ms packets. Codec performance, latency, group rules, and authentication remain to be validated.
- **Controls and feedback.** Dedicated PTT and ISAC buttons, a clickable encoder, an addressable LED ring, and haptics are part of the design. The physical power switch works independently of firmware. The KY-040 is the menu control. Rotation selects party or private chat on the default screen and adjusts the active setting on screens such as brightness and volume. The center click acts as select or confirm.
- **Flipper Zero module support.** Reserve a socket opening in the printed base and room for the first supported modules. The [GPIO budget and expansion map](OpenSHD-GPIO-Map.md) recommends a central 18-position dock for a removable shield. A fixed socket on the main PCB remains an option for modules that fit the mapped signals. Core communications and basic ISAC work with the port empty or disabled.
- **PCB and mechanical integration.** Use KiCad for the two-copper-layer carrier and Fritzing for bench wiring. Plan for components on one side, signals and power mostly on top, and a mostly continuous bottom ground plane. Place the Hosyond antenna at the carrier edge and keep copper clear of its antenna area on both layers. Check USB and headset plug clearance, fastener positions, cable bends, and the ring and encoder fit against the Fusion models and measured parts.

## Wearable enclosure and power

| Area | Current decision and fit status |
| --- | --- |
| Enclosure | Fusion `testRig` contains the parametric OpenSHD mock-up and the widened Assem1 reference. The 13622 rear cover remains available as a complete reference. Use the current [assembly STEP](<OpenSHD - Mockup Fit Geometry.step>) for solid geometry. The [annotated hand sketch](../references/openshd-annotated-hand-sketch.png) and [redrawn assembly sheet](openshd-sketch-redraw.svg) document the enclosure concept. |
| Faceplate and controls | Center the push-click KY-040 inside the fixed 48 mm, 16-pixel ring. A removable carrier holds the LED ring and rotary. The one-piece faceplate and battery door captures the stepped diffuser, and the knob pulls off first for access. The PTT stays separate. Final carrier fastening and knob click clearance need a physical check. |
| Battery bay | The lift-off door has two raised battery sections and a nominal 5.7 mm valley which blends into the top plate. The screw-in carrier reaches the bottom plate. Both Ø18.8 × 69.3 mm protected 18650 envelopes clear in the assembled Fusion mock-up. Select the cells and contacts, then check removal travel and harness clearance. |
| Fasteners | Two M5 screws secure the wraparound front plate. Four M5 screws secure the battery door. CAD uses Ø5.5 mm clearance holes and provisional Ø6.8 mm heat-set insert pilots. Match the inserts and screw lengths to the measured hardware. |
| Rear panel | Two SS12F15-family slide switches are stacked above the USB-C charging opening. Top to bottom, the order is system power, battery selection, and charging USB-C. The modeled envelopes clear the lid, tray, and battery pair. Verify the purchased switches and the charge connector before finalizing the openings. |
| Cell selection | Wire one protected 1S cell at a time to the BQ24074 battery input. The battery selector switches the two positives with a common negative and must open the first contact before closing the second. USB-C feeds the charger, and the upper power switch controls the system load. Size the power path and verify actual DC switch ratings before wiring. |
| USB programming | Mount the Hosyond sideways. Both USB-C receptacles are accessible through the right wall's 23.3 × 6.9 mm cutout. The modeled straight plug paths clear the chassis and front wrap. Rear USB-C serves the charger. |
| Bare A166 | The case-free fit allowance uses 47.95 × 24 mm from the case drawing and an assumed 8.5 mm populated height. It clears the sideways Hosyond in CAD. Measure the actual PCB, jack, connectors, and harness before setting final mounts. [M5Stack mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf) |
| Flipper expansion | The front plate wraps partway up the slope and carries two interchangeable hex openings per side. The front-facing Flipper mating reference and Video Game Module are aligned with the pin banks pointing into the nose. The nose and expansion PCB placeholder still intersect the pins near full seating. The connector openings and seated clearance remain to be resolved. |

## Current bench reference

The [editable Fritzing sketch](OpenSHD-Bench.fzz) places the Hosyond, SN74AHCT125N, and DFPlayer Mini on the main breadboard. The mini board carries the PTT and ISAC buttons, KY-040, LED data resistor, and bulk capacitor. The A166 and 48 mm, 16-pixel ring connect by leads. See the [pin-by-pin wiring diagram](openshd-bench-wiring.svg) for Atom-Bus and buffer pin numbers.

| Function | Bench connection |
| --- | --- |
| A166 I²C | GPIO5 SDA, GPIO6 SCL |
| A166 I²S | GPIO7 bit clock, GPIO8 word select, GPIO9 ESP32 TX to DSDIN, GPIO10 ESP32 RX from ASDOUT. No separate MCLK connection in the bench diagram. |
| User controls | GPIO4 PTT, GPIO15 ISAC, GPIO12 encoder CLK, GPIO13 encoder DT, GPIO14 encoder switch. The switches are active-low with pull-ups. Encoder power is 3.3 V. |
| LED ring | GPIO11 → 5 V SN74AHCT125N → 330 Ω series resistor near DIN → ring. C1 is 100 nF at the buffer. C2 is 680 µF across 5 V and ground near the ring. Both capacitors share those two electrical nets. |
| Optional speaker | GPIO17 TX through 1 kΩ to DFPlayer RX, DFPlayer TX to GPIO18 RX. The optional 8 Ω speaker connects across SPK1 and SPK2. |
| Power | USB powers the Hosyond. External regulated 5 V powers the A166, buffer, ring, and DFPlayer. The grounds are shared and the Hosyond 5 V header stays open in this setup. |

The A166 handles CTIA headset playback and microphone capture. Set its microphone switch to OFF for the external headset mic per the bench wiring notes. ISAC output selection is a firmware setting. Headset mode plays the ESP32's copy of the cue through the A166, and optional speaker mode commands the DFPlayer to play its microSD copy. Mono headset cues were accepted, so independent left-ear routing and a hardware audio selector are unnecessary for this setup. Bench wiring is documented in Fritzing. Audio quality, PTT, and power behavior still need physical testing.

## Flipper Zero expansion

**Layout proposal.** Use the central shield dock to provide power and an interface to the Hosyond. The shield brings the Flipper Zero 18-contact GPIO socket out through the printed base. The Hosyond runs OpenSHD drivers for direct-wired modules. Qualify modules individually against their pin assignments, voltage, peak current, and driver or protocol requirements. Smart modules that expect Flipper's serial expansion protocol need a compatible host implementation. [Flipper Zero GPIO documentation](https://docs.flipper.net/zero/gpio-and-modules) · [Expansion Module Protocol](https://developer.flipper.net/flipperzero/doxygen/expansion_protocol.html)

**Reserve on the main PCB.** Allocate ground, switched accessory power, shared I²C and SPI, a dedicated accessory SPI chip select, and accessory UART TX/RX separate from the optional DFPlayer UART if using the I²C haptic driver and fuel gauge. Use a distinct microSD chip select and check that an inactive shield releases the shared SPI bus. Keep the A166's I²S bus dedicated to audio. The proposed full-feature map uses all 23 conservative Hosyond GPIOs. Plan for extra interrupts, detection, or reset on the shield when a module needs them.

**Power and fit.** Provide default-off, current-limited accessory power. In the shield layout, put the 3.3 V accessory regulator, external socket ESD protection, and any required bus isolation on the shield. Use 3.3 V logic and reserve enough power for the selected modules. Select a supported module profile before enabling power, then probe or establish the UART session where applicable. Plan for power-off insertion and removal in the first revision. Reserve shield stack height and support the socket near its opening so plug forces go into the enclosure. Allow clearance for the target module bodies and their insertion path, away from the antenna and headset cable. Verify socket geometry, mounting height, and module fit before freezing the board outline.

**Coprocessor.** Start with the Hosyond as the module host. If a module needs more signals, tighter timing, or isolation from PTT workloads, a shield can add an MCU for local control using an existing dock transport. Choose the MCU and shield geometry once a specific module establishes the requirement.

## Reconciliation before KiCad

| Topic | Difference between the records | Proposed resolution |
| --- | --- | --- |
| Processor | Earlier wearable studies used the XIAO ESP32-S3 Plus. The current bench, BOM, and Fusion mock-up use the Hosyond. | Verify the Hosyond hardware revision and its exposed GPIOs before fixing the carrier footprint. |
| GPIO map | v0.2 allocates a separate audio MCLK and reuses bench audio, control, and DFPlayer pins for other functions. | Keep the bench wiring. Use the proposed [carrier GPIO map](OpenSHD-GPIO-Map.md) for planning and verify it on the actual Hosyond revision. |
| Storage | v0.2 calls for a main-board microSD interface with an optional card. The earlier BOM makes the whole breakout optional. The DFPlayer's separate card serves speaker clips. | Reserve an ESP32-accessible microSD interface for the carrier per v0.2. Keep core behavior and basic headset cues available from internal flash. The DFPlayer needs its own card when fitted for speaker playback. |
| Ring and encoder | The test rig uses a 48 mm, 16-pixel ring and KY-040. v0.2 targets 32–48 pixels and lists an EC11 encoder. | Use the fitted parts as the starting point for the enclosure. Confirm whether the higher pixel count or a bare EC11 is a wearable requirement before freezing the diffuser, mounting, or LED supply budget. |
| Battery and haptics | v0.2 proposes about 2000 mAh, ADC battery sensing, and a native PWM/MOSFET motor driver. Fusion reserves two protected 18650 positions with one selected cell in service. | Keep the USB-C charging and 1S power path. Treat cell capacity, sensing, motor driver, and regulator parts as open until fit and peak-current tests inform the choice. |
