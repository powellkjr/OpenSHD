# Power and charging

A15 uses an intended 2S 18650 topology and a regulated 5 V rail. BUCK_IN has no source in the schematic. Pack protection, charging, USB source isolation, switch-controlled shutdown and accessory backfeed remain open. Keep the board on HOLD. Resolve cable current and voltage drop against simultaneous LED, audio and accessory loads. [A15 power evidence](../hardware/kicad/openshd-A15/electrical.md) · [J21 power assignments](../hardware/kicad/openshd-A15/stack.csv)

## Bench

The bench sketch uses a protected 1S cell selected through a break-before-make switch. The bench and A15 have separate power architectures. The charging module, selector ratings, source isolation and load behavior still require validation. [Bench checklist](OpenSHD-Bench-Wiring-Checklist.md)
