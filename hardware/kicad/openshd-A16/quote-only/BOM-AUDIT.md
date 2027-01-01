# A16 component coverage audit

[decisions.csv](decisions.csv) is the engineering sourcing BOM. It has
215 main-board rows, 147 daughterboard rows, two riser rows and two
candidate rows. KiCad's 210 main and 149 panel BOM-enabled electrical
footprints with numbered pads all have a matching row, including the two
riser footprints on the panel. The CSV has no duplicate board/reference keys.
The fit and quote files retain the existing HOLD and DNP designations.

| Open procurement field | Rows |
| --- | ---: |
| Manufacturer ordering string missing | 118 |
| Supplier/catalog code missing | 125 |

The counts cover all sourcing rows, including candidates. Existing generic
value descriptions can still need manufacturer qualification. The BOM uses
E-tec BF1-022-S500-55 at J1/J3 as a drawing-based fit candidate. Supply and
physical seating are pending. JR1/JR2 list the cataloged 4.00 mm XKB header
for sourcing. The assembly fit uses a 3.00 mm post and still needs a qualified
purchasable header or an approved modification. Q5/Q6 use the same AOS
AO3400A catalog code C20917 as Q1. The motor and WAGO remain fit envelopes.
BT1–BT4 are the existing separate contacts used at the fixed cell positions.

The [mechanical hardware BOM](../../../../mechanical/fusion/a16_v03/print-set/hardware-bom.csv)
covers the baseline print set. The H8/H9 haptic chassis derivative adds two
91290A110 M3×5 screws and two 94459A769 inserts to that baseline. H1 reuses
its existing fastener and insert. The preload pad and motor lead/strain
relief remain to be qualified. This coverage audit does not release the
assembly for purchase or fabrication.
