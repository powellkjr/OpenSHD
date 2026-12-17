# Working in OpenSHD

Start with [OpenSHD design decisions](design/OpenSHD-Design-Decisions.md). Update the relevant area document when a design decision changes, and update the overview when the change affects multiple areas.

| Area | Start here |
| --- | --- |
| PCB and electronics | [A15 handoff](hardware/kicad/openshd-A15/HANDOFF.md), [electronics decisions](design/OpenSHD-Electronics.md), and [GPIO map](design/OpenSHD-GPIO-Map.md). The main KiCad project is in `hardware/kicad/openshd-A15/` and the daughterboard project is in its `faceplate/` directory. |
| Power and charging | [Power decisions](design/OpenSHD-Power.md) and [A15 electrical evidence](hardware/kicad/openshd-A15/electrical.md). The 1S bench and intended 2S A15 power paths are separate. |
| Enclosure and fit | [Mechanical decisions](design/OpenSHD-Mechanical.md), [A15 stack](hardware/kicad/openshd-A15/stack.md), and [J21 fit measurements](hardware/kicad/openshd-A15/idc-fit.md). Use the A15 STEP export for board fit and the Fusion references for enclosure context. |
| Bench wiring | [Bench checklist](design/OpenSHD-Bench-Wiring-Checklist.md) and [dual-cell Fritzing sketch](design/OpenSHD-Bench-v0.3-Dual-Cell.fzz). |
| Motion and orientation | [Orientation decisions](design/OpenSHD-Orientation.md) and [motion sensor handoff](design/OpenSHD-Motion-Sensor-Bench-PCBA-Handoff.md). |
| Firmware and simulation | [Firmware decisions](design/OpenSHD-Firmware-Decisions.md) and [build and test guide](firmware/README.md). Shared code lives in `firmware/components/openshd_core/`, ESP-IDF integration in `firmware/main/`, and host tests in `firmware/tests/`. |
| Companion and party flows | [Mobile companion guide](firmware/MOBILE-COMPANION.md) and [party workflows](firmware/PARTY-WORKFLOWS.md). |
| Assembly and sourcing | [Assembly decisions](design/OpenSHD-Assembly.md) and [A15 quote inputs](hardware/kicad/openshd-A15/quote-only/). Keep main and daughterboard placement files separate. |

A15 is an unrouted engineering study. Preserve HOLD and DNP designations and consult the handoff before routing, fabrication, cell installation, or power-up. Earlier PCB revisions and their manufacturing outputs are historical. Check model dependencies and links before removing them.

Keep generated build outputs and machine-specific files out of commits. Use Git Bash syntax for terminal commands in documentation and user-facing instructions.
