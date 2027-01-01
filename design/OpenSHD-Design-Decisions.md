# OpenSHD design decisions

[A16 development](../hardware/kicad/openshd-A16/README.md) uses an XKB interconnect with a short-post riser fit study, G-Switch PJ-393-8P headset jack, and a USB-C PD and 2S power study. The shared I²C bus serves the PN7160 NFC controller, TCA9534 controls and BQ25792 battery telemetry. Adjacent side-emitting LEDs provide board status and charge indication. A15 remains the reference for unaffected circuits. The A16 [placement handoff](../hardware/kicad/openshd-A16/ROUTING-HANDOFF.md) and [BOM audit](../hardware/kicad/openshd-A16/quote-only/BOM-AUDIT.md) track the current unrouted design. Fabrication and power-up remain on HOLD.

OpenSHD is a standalone wearable for push-to-talk and local ISAC. A shared ESP32-S3 platform runs the core features with optional microSD storage, NFC, Flipper expansion and phone integration. Development uses both an independent bench setup and the A15 main board and faceplate study. [A15 handoff](../hardware/kicad/openshd-A15/HANDOFF.md)

| Area | Decision and reference |
| --- | --- |
| Electronics | Hosyond ESP32-S3 carrier, integrated audio target, microSD socket and standard 9-axis orientation. [Electronics decisions](OpenSHD-Electronics.md) |
| Power | Intended 2S pack for A15 and a separate 1S bench setup. Resolve pack protection and the undriven buck input. [Power decisions](OpenSHD-Power.md) |
| Mechanical | Main PCB and daughterboard connected with a 30-way IDC ribbon. Validate real connectors and enclosure fit. [Mechanical decisions](OpenSHD-Mechanical.md) |
| Firmware | ESP-NOW PTT, local command dispatch and optional voice packs. [Firmware decisions](OpenSHD-Firmware-Decisions.md) |
| Assembly | A15 is an unrouted engineering study. Preserve HOLD and DNP assignments and keep main and daughterboard placement files separate. [Assembly decisions](OpenSHD-Assembly.md) |

Before routing, resolve the power path and protection, validate J21 fit and load capacity, verify production audio and NFC, and check the enclosure and optional interfaces. The bench program covers audio, PTT, storage, controls and orientation. [Bench checklist](OpenSHD-Bench-Wiring-Checklist.md)
