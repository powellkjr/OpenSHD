# Electronics and board layout

[A16 connector study](../hardware/kicad/openshd-A16/README.md) places vertical M50-3151542 sockets at X0 Y43.5 on both boards. The breakaway card carries opposing M50-3901542 headers. Socket hole clearances remain on HOLD.

A16 selects the G-Switch PJ-393-8P CTIA jack (C5155561) for J8, with the normally closed ring-2 shunt providing active-high insertion sense. U19 becomes the TI SN74LVC1G14DBVR Schmitt inverter to retain speaker-enable polarity. Both remain DNP HOLD pending physical contact and mute validation. [A16 headset and fit studies](../hardware/kicad/openshd-A16/README.md#headset-detection)

A16 selects the PN7160A1HN/C100E on the shared 3.3 V I²C bus and retains the 58.5 × 30.75 mm PCB coil reservation. The NFC circuit remains DNP HOLD pending host GPIO allocation, placement, coil tuning and bench validation. [A16 NFC study](../hardware/kicad/openshd-A16/README.md#nfc)

- **Processor.** The Hosyond ESP32-S3 N16R8 is the selected full development and carrier target. Retain the development board initially. Verify the purchased revision, header geometry, and exposed GPIOs before freezing its footprint or allocating spare pins. The XIAO ESP32-C3 remains available for lighter development work.
- **Headset codec.** Use the M5Stack Atomic Audio 3.5 Base (A166) with its CTIA jack, mono playback, and the I²C and I²S connections from the bench design. Fit its PCB outside the factory case for the current mock-up. Production targets an integrated ES8311 circuit after the bench audio checks.
- **Main PCB.** Use four copper layers at nominal 1.6 mm thickness. Place components primarily on L1 with local copper and short signals. Keep L2 continuous ground except for required RF clearances. Use L3 for power distribution and limited routing, L4 for remaining signals and ground. Confirm the fabrication stackup and return paths before routing.
- **Storage and playback.** Every production board gets a microSD socket. A card is optional and firmware handles its absence or failure. Default cues live in ESP32 internal flash, with extra clips and other data on microSD. The ESP32 handles playback, decoding, and volume. The DFPlayer and its separate card are retired.

Dedicated PTT and ISAC buttons, a click encoder, addressable lighting and haptics provide local control and feedback. Validate populated component fits, jack detection, microphone and speaker paths, and the card eject path. Standard 9-axis orientation remains a design decision. Sensor selection, placement and calibration are provisional. [Peripheral review](../hardware/kicad/openshd-A15/peripherals.md) · [Orientation](OpenSHD-Orientation.md)

Reserve 58.5 × 30.75 mm for the integrated NFC antenna. Verify coil geometry, ferrite and matching in the enclosure and check interaction with the cells, compass, motor, speaker and ESP antenna. Keep ESP-NOW available with NFC disabled. Flipper expansion has a switched and protected supply proposal. Validate seating, fault isolation and pin assignments. The A15 quote includes a main board option without Flipper population. [GPIO reference](OpenSHD-GPIO-Map.md) · [Quote variants](../hardware/kicad/openshd-A15/quote-only/)
