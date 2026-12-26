# Power and charging

The [A16 power study](../hardware/kicad/openshd-A16/README.md#power) connects BQ25798 SYS to the switched 5 V regulator input. The selected BQ25798 (U4) and HUSB238 (U20) now occupy the main fit PCB, with provisional support packages. The TPS259470A input gate and REGN divider allow autonomous charging with SW4 off on a qualifying 9 V / 3 A PD contract. No 5 V charging. Verify the factory RDO ceiling, reset behavior and pack protection before release. The 1S bench remains separate.

A15 uses an intended 2S 18650 topology and a regulated 5 V rail. BUCK_IN has no source in the schematic. Pack protection, charging, USB source isolation, switch-controlled shutdown and accessory backfeed remain open. Keep the board on HOLD. Resolve cable current and voltage drop against simultaneous LED, audio and accessory loads. [A15 power evidence](../hardware/kicad/openshd-A15/electrical.md) · [J21 power assignments](../hardware/kicad/openshd-A15/stack.csv)

## Bench

The bench sketch uses a protected 1S cell selected through a break-before-make switch. The bench and A15 have separate power architectures. The charging module, selector ratings, source isolation and load behavior still require validation. [Bench checklist](OpenSHD-Bench-Wiring-Checklist.md)
