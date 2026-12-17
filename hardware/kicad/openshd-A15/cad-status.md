# A15 CAD and engineering status

**NOT FOR FABRICATION.** A15 is an unrouted main board and daughterboard with a 30-position IDC ribbon. Keep the HOLD and DNP assignments and the mechanical baseline in the [A15 handoff](HANDOFF.md).

## Recovered models

The [recovered CAD inventory](models/recovered/inventory.csv) records all 44 STEP files from the supplied cad-multisource handoff with their SHA-256 hashes. Nine are byte-identical to files already retained with the boards. The remaining 35 are reference candidates. Part identity, origin, pin 1 and seating height require review before placement. No component or footprint selection changed.

## Priority components

| Item | A15 model | Remaining checks |
| --- | --- | --- |
| J21 headers, both boards | Local IDC30_HC drawing-based model. The Hong Cheng drawing gives a 25.35 ± 0.30 mm housing width. | Verify key, latch and full mating travel against samples. [Header drawing](https://datasheet.lcsc.com/datasheet/pdf/6834aa30dc3343afb0d4ae1ce4aca46c.pdf) |
| IDC plugs and ribbon | Local IDC_Loop proxy. Assumed 23 mm plug width and R4.5 mm bend. Ribbon modeled at 100 mm nominal. | Measure both backshells, insertion and removal paths, strain relief, routing against the enclosure and length datum. Verify continuity and current rating. [Fit measurements](idc-fit.md) |
| ESP32 sockets J1 and J3 | Existing Low22H fit envelope on the selected SLW-122-01-L-S footprints. | Verify seated stack height, socket availability and development-board header and port tolerances. |
| Speaker LS1 | Existing CMS-131304-SMT-TR STEP. | Verify physical height, port clearance, gasket and acoustic chamber. |
| Motor M1 | Existing VZ43FC1B5640007L fit envelope. | Verify swept weight envelope, stall current and clearances with the cable restrained. |
| microSD J4 | KiCad exact-footprint Hirose DM3AT-SF-PEJM5 model. The STEP bounds are 13.85 × 16.15 × 1.68 mm. Published connector height is 1.68 mm and contact pitch is 1.10 mm. | Verify the ordering suffix and card insertion and ejection access. [Hirose product data](https://www.hirose.com/en/product/p/CL0609-0031-0-00) |
| TRRS J8 | Existing SJ2-35464A fit envelope. | Verify the actual jack body and insertion depth, CTIA mapping and detect behavior. |

Both boards have a model reference on every footprint except mounting holes. Existing simplified fit models retain their provisional status. Additional geometry would need verified dimensions or a measured sample.

## KiCad standard packages

All 16 distinct KiCad library references have installed WRL and STEP counterparts. FreeCAD measured the 0402, 0603, 0805 and 1206 capacitor bodies at 1.0 × 0.5, 1.6 × 0.8, 2.0 × 1.25 and 3.2 × 1.6 mm respectively. The 0603 resistor measured 1.6 × 0.8 mm. The LGA envelope measured 3.0 × 2.5 mm. The TSSOP-20 and VSSOP-10 envelopes including leads measured 6.4 × 6.5 and 4.9 × 3.0 mm. SOT-23 and TSOT-23 measured 2.8 × 2.9 mm including leads, with heights of 1.55 and 0.95 mm respectively. These checks confirm the installed library geometry against the package designations. Exact supplier height, land compatibility and tolerances remain part of the part review.

## Engineering and procurement

Resolve the undriven BUCK_IN path, 2S protection, charging and USB source isolation. Qualify cable surge current, load sharing and temperature rise. Resolve NFC tuning and integration, magnetometer firmware and calibration, enclosure and acoustic fit, and schematic ERC and routing. [Electrical evidence](electrical.md) · [Peripheral evidence](peripherals.md)

Confirm exact connector and cable availability, standard assembly eligibility, and matched variants. SW4 and the held/DNP items remain on HOLD. Refresh quote allocation and pricing. Use one main variant and a separate daughterboard placement file. [Quote inputs](quote-only/) · [Component dispositions](quote-only/decisions.csv)

## Revision checks

KiCad 9 reported zero geometric DRC violations and zero schematic parity issues on both boards. The main board has 292 unconnected items and 68 ERC findings. The daughterboard has 369 unconnected items and eight ERC findings. The FreeCAD fit check reproduced the nominal distances in [J21 fit measurements](idc-fit.md) from the existing assembly export. The board geometry and model placements were preserved.
