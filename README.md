# OpenSHD

OpenSHD is a wearable push-to-talk and ISAC communicator prototype. Architecture v0.4 uses one main PCB with optional Flipper population, ESP32-managed audio, and an onboard microSD socket. The baseline is designed to work without a card or phone. v0.4 adds plans for interchangeable voice packs, a common skill dispatcher, and factory-assembled PCB variants. KiCad remains on hold pending bench and mechanical validation.

## Current design

- [Architecture update v0.4](design/OpenSHD-Architecture-Update-v0.4.md), [design decisions](design/OpenSHD-Design-Decisions.md), [bench and production BOM](design/OpenSHD-BOM.md), and [GPIO map](design/OpenSHD-GPIO-Map.md)
- [Current fit assembly (STEP)](<design/OpenSHD - Mockup Fit Geometry.step>) and [testRig Fusion archive](<design/testRig - OpenSHD Parametric Mockup.f3d>). Use **testRig v5** in Fusion for the editable timeline and the STEP for local fit geometry. Fusion's local archive import reported external references when reopening the exported F3D.
- Enclosure drawing references include [Kelvin's annotated hand sketch](references/openshd-annotated-hand-sketch.png) and the [latest redraw with exploded view (SVG)](design/openshd-sketch-redraw.svg) ([PNG](design/openshd-sketch-redraw.png)).
- Current bench references are the [dual-cell Fritzing sketch](design/OpenSHD-Bench-v0.3-Dual-Cell.fzz), [61-jumper checklist](design/OpenSHD-Bench-Wiring-Checklist.md), and [sequence diagram](design/openshd-breadboard-hookup.svg). The bench drawing includes the DRV2605L and coin motor. Hardware validation is pending.
- [Flipper Zero mating reference notes](<design/OpenSHD - Flipper Zero Top Mount Fit Reference.md>)

The [v0.3 architecture record](design/OpenSHD-Architecture-Update-v0.3.md), [single-cell bench SVG](design/openshd-bench-wiring.svg), [single-cell Fritzing sketch](design/OpenSHD-Bench-v0.3.fzz), and [v0.2 Fritzing sketch](design/OpenSHD-Bench.fzz) are historical. Earlier enclosure studies and CAD checkpoints are in `design/`. The older top-mounted Flipper assembly is a mating reference. The current mock-up places the expansion interface on the nose.

The standard design now includes [9-axis motion and orientation](design/OpenSHD-Orientation.md) on the shared I²C bus. Sensor selection and placement remain open.

- [Motion sensor bench and PCBA handoff](design/OpenSHD-Motion-Sensor-Bench-PCBA-Handoff.md) records the GY-521 bench proposal and provisional production candidates.

## Firmware development

See the [ESP-IDF, Wokwi, and desktop test guide](firmware/README.md) for builds, simulator controls, and two-agent ESP-NOW testing.

The [mobile companion plan](firmware/MOBILE-COMPANION.md) covers future phone testing and an ESP32 Wi-Fi gateway.

## Reference sources

- First Wave ISAC Beacon photographs by WedgeTheJedi. [Upstream references](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/tree/master/Reference%20Pictures) · [Upstream license](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/blob/master/LICENSE)
- MDZ001 comms module, converted from the supplied STL assembly for shell comparison. [Original model](https://www.thingiverse.com/thing:1327053)
- Flipper Devices mating geometry and Video Game Module. [Hardware model repository](https://github.com/flipperdevices/flipperzero-3d-models) · [VGM blueprints](https://docs.flipper.net/zero/development/hardware/vgm-blueprints)
- M5Stack A166 case dimensions used for the board fit allowance. [Mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf)
