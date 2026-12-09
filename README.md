# OpenSHD

OpenSHD is a wearable push-to-talk and ISAC communicator prototype. Architecture v0.3 uses one main PCB with optional Flipper population, ESP32-managed audio playback, and an optional microSD card. KiCad remains on hold pending bench and mechanical validation.

## Current design

- [Architecture update v0.3](design/OpenSHD-Architecture-Update-v0.3.md), [design decisions](design/OpenSHD-Design-Decisions.md), [bench and production BOM](design/OpenSHD-BOM.md), and [GPIO map](design/OpenSHD-GPIO-Map.md)
- [Current fit assembly (STEP)](<design/OpenSHD - Mockup Fit Geometry.step>) and [testRig Fusion archive](<design/testRig - OpenSHD Parametric Mockup.f3d>). Use **testRig v5** in Fusion for the editable timeline and the STEP for local fit geometry. Fusion's local archive import reported external references when reopening the exported F3D.
- Enclosure drawing references include [Kelvin's annotated hand sketch](references/openshd-annotated-hand-sketch.png) and the [latest redraw with exploded view (SVG)](design/openshd-sketch-redraw.svg) ([PNG](design/openshd-sketch-redraw.png)).
- [Current v0.3 bench wiring](design/openshd-bench-wiring.svg). The [editable Fritzing sketch](design/OpenSHD-Bench.fzz) is superseded v0.2 wiring and still shows the old audio and power hardware.
- [Flipper Zero mating reference notes](<design/OpenSHD - Flipper Zero Top Mount Fit Reference.md>)

Earlier enclosure studies and CAD checkpoints are in `design/`. The older top-mounted Flipper assembly is a mating reference. The current mock-up places the expansion interface on the nose.

## Reference sources

- First Wave ISAC Beacon photographs by WedgeTheJedi. [Upstream references](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/tree/master/Reference%20Pictures) · [Upstream license](https://github.com/WedgeTheJedi/First-Wave-ISAC-Beacon/blob/master/LICENSE)
- MDZ001 comms module, converted from the supplied STL assembly for shell comparison. [Original model](https://www.thingiverse.com/thing:1327053)
- Flipper Devices mating geometry and Video Game Module. [Hardware model repository](https://github.com/flipperdevices/flipperzero-3d-models) · [VGM blueprints](https://docs.flipper.net/zero/development/hardware/vgm-blueprints)
- M5Stack A166 case dimensions used for the board fit allowance. [Mechanical drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1219/A166-model-size.pdf)
