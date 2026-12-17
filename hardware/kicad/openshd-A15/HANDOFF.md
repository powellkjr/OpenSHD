# OpenSHD A15 · Start here

**Unrouted engineering study. NOT FOR FABRICATION.** Preserve HOLD and DNP flags. No routing, orders, installation of cells or power-up authorized. Work solo, use cached evidence and inspect only files relevant to the new request.

## Current files

Work in `hardware/kicad/openshd-A15/`. Use the [mechanical decisions](../../../design/OpenSHD-Mechanical.md) for the current enclosure references.

- [Main KiCad](openshd.kicad_pro) · [Daughter KiCad](faceplate/faceplate.kicad_pro) · [Assembly STEP](build/A15-assembly.step) · [Dimensioned drawings](A15-dimensions.pdf)
- [J21 pin matrix](stack.csv) · [Component decisions](quote-only/decisions.csv) · [Quote files](build/A15-quote-only.zip) · [Power evidence](electrical.md) · [Peripheral evidence](peripherals.md)

[CAD status and procurement checks](cad-status.md) records the recovered models and remaining fit work.

## Preserve

- Main PCB 158 × 65.6 mm, 3 mm floor gap, two 18650s with 25 mm between them, intended 2S topology. Keep ESP32 orientation, removable low-profile sockets, antenna keepout, 58.5 × 30.75 mm NFC reservation and 46-LED ring.
- Daughterboard gap 19.505 mm. Ø5 encoder pillar in Ø5.5 main clearance hole. PCB screws M3×4, exterior screws M3×45. Top SW4 tip flush with USB-C and TRRS at Y111.674. Coordinates in mm relative to KiCad (140,120), +Y toward cells.
- Traditional IDC ribbon replaces the rigid stack. Two C56143526 keyed SMT headers, 2×15 at 1.27 mm pitch, main (0,52), daughter underside (0,43). Pins 1–28 retained, 29 adds 5 V and 30 ground.

## Next checks

1. **Cable fit first.** C20624050 is a candidate. The 25.35 mm header fits near the curved cell surfaces only. Plug width 23 mm and bend radius 4.5 mm are assumptions. Check actual plugs, 100 mm ribbon, insertion sequence, strain relief, keying, continuity and current. The daughter underside plane is 0.455 mm above the cell crowns. The nearest modeled PCB edge is 2.422 mm from either cell. See [J21 fit measurements](idc-fit.md).
2. Retain existing sockets, jack, motor, mic and speaker until replacements pass fit and electrical checks. Reuse local models. IDC geometry is provisional. Check the updated assembly against the enclosure, especially port openings and acoustics.
3. Resolve undriven BUCK_IN, 2S protection, power paths, cable loading, NFC coil and matching, and MMC5603NJ firmware. Last checks found zero geometric DRC or schematic parity issues, 292 + 369 unconnected items and 63 + 8 ERC errors.

Full pricing includes 86 main and 147 daughter placements, including 26 DNP holds. SW4 remains on HOLD. The optional no-Flipper main quote has 66 placements. Never combine board CPLs. The old five-unit estimate is incomplete.
