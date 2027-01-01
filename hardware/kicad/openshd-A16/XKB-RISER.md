# A16 XKB interconnect fit

The main and daughter J21 selection is XKB X1321FVS-2x15-C43D48 (C2689674).
JR1 and JR2 use XKB X1321WR-2x15J-C40D18 (C2689745). The new Harness sheets
are A16 copies. The A15 source sheets remain historical. Riser net names use
the existing A16 logical connector map. Confirm physical pin-one orientation
and continuity at both ends before connecting power.

## Fixed-gap fit

Seating planes are Z = 1.595 mm and 19.395 mm. At 17.80 mm, using catalog
socket height 4.30 mm, 0.65 mm shoulder float at each end and the original
1.50 mm shoulder-to-card-edge inset, the candidate is 24 × 4.90 mm. Each
vendor header has 1.00 mm pads, 0.65 mm holes and 1.27 mm pitch. The
downloaded male STEP puts the front shoulder 2.835 mm from the tail-row
midline. The opposing inner tail rows consequently land 0.96 mm apart.
The recommended lands overlap by 0.04 mm before copper clearance.
Changing the card trim alone cannot change the tail-row spacing.

The catalog-height stack implies 3.35 mm insertion per end. The EasyEDA
socket STEP is 4.67 mm from the solder plane to the top. A centerline section
at a nominal contact shows a stop at about 1.27 mm above the solder plane.
Substituting that STEP directly at the proposed seating planes yields 3.72 mm
insertion and puts the nominal tip at 0.95 mm, 0.32 mm beyond that CAD stop.
The STEP is a screening model. Confirm the actual mating-face datum, hard
stop, and minimum wipe from a section drawing or sample. Neither the
engagement nor the projected pin tips are signed off.

## Short-post riser candidate

Keep the existing XKB socket, the 17.80 mm gap, the original tail locations
relative to each header, and the vendor's 1.00 mm lands and 0.65 mm holes.
Specify a **3.00 mm finished mating post** with the original lead-in and
plating. The cataloged C2689745 has a 4.00 mm post. No stocked 3.00 mm
right-angle version of this exact header was confirmed. Quote the shorter
post as an XKB special. A controlled trimmed and re-chamfered sample can
screen the geometry. Treat plating, burrs, contact wipe and durability
as qualification items before production.

| Dimension | Nominal |
| --- | ---: |
| Header shoulder from each PCB seating plane | 4.80 mm |
| Header shoulder-to-shoulder span | 8.20 mm |
| Shoulder-to-card-edge inset | 1.20 mm |
| Riser card width × height | 24.00 × 5.80 mm |
| Opposing inner tail rows | 1.26 mm |
| Copper-to-copper gap | 0.26 mm |
| Outer pad edge to card edge | 0.50 mm |
| Tip above each PCB seating plane | 1.80 mm |
| Insertion at the 4.30 mm catalog plane | 2.50 mm |
| Insertion at the 4.67 mm EasyEDA plane | 2.87 mm |
| Tip clearance above the centerline CAD stop | 0.53 mm |

The two-footprint coupon passed KiCad 9 DRC with explicit 0.25 mm copper
clearance and 0.50 mm edge clearance. Its 60 pins use distinct nets so no
shared net can conceal an overlap. This verifies the candidate pad layout.
Set the centered shoulder position with a fixture or positive retention.
Verify the minimum contact wipe and bottoming at both ends using a vendor
section or measured samples across the assembly tolerance range. The current
CAD has no spring deflection or electrical resistance data.

## J1/J3 and Hosyond

The exact 5.00 mm candidate is **E-tec BF1-022-S500-55**, quantity two.
E-tec's ordering table specifies one row of 22, 2.54 mm pitch, vertical THT,
5.00 mm above PCB, and gold plating. A stocked LCSC/JLCPCB equivalent and
firm supply for this E-tec code remain unconfirmed.
[Manufacturer drawing and ordering table](https://www.e-tec.cn/documents/catalogs/PC-07a.pdf#page=74)

The cached DualUSB44 Hosyond assembly was checked at the registered main
J1 transform plus 0.43 mm in Z, against the existing daughter STEP lifted
to its fixed 19.395 mm seating plane. The host's highest solid bounds are
Z = 16.997 mm. The lowest daughter solid bounds overlapping the host's
XY envelope are Z = 17.795 mm, yielding **at least 0.798 mm nominal vertical
clearance** from bounding boxes. The closest solid-to-solid pair measured
**1.03 mm** using the existing daughter export. The model reproduces the 10.63 mm
baseline substrate underside and 2.03 mm baseline pin-tip level. With the
assumed seating shift these become 11.06 mm and 2.46 mm above main seating.
Retain the 2.03 mm under-host layout limit until a physical socket/module
pair establishes its seated height. Check port registration, tolerances,
insertion depth and actual stock before substituting the header in the BOM.

## CAD and ordering

- The XKB footprint libraries and downloaded component STEP files are staged.
  The [mounting fit assembly](build/A16-assembly-XKB-haptic-placement.step) groups
  the electronics, mounting hardware and local chassis reference sections.
  It supersedes the older named fit export, which carried legacy blocks
  and hardware. The short-post assembly uses an XKB
  model trimmed to the 3.00 mm mating-post length and a 24 × 5.80 mm
  riser modeled with the coupon's hole pattern. Both E-tec sockets use the
  [drawing-based fit model](models/BF1-022-S500-55-fit.step). All 22
  modeled host pins at each header clear their housing fit wells. These
  wells are assembly clearances and do not represent the spring contacts.
  Both fit PCBs use the XKB 30-land SMD socket without the 32 Harwin
  clearance drills per board. The grouped fit retains the short-post riser's
  required through-holes on that card.
- Main J8 already uses PJ-393-8P (C5155561) on the A16 Headset sheet.
- Main D14 retains discrete Lite-On LTST-S310F2KT (C284950). The unresolved
  generic 020 RGB entry was removed from the CAD retrieval list.
- Main J29 uses the supplied CADENAS high-detail IGES for WAGO
  2059-322/998-403, converted to STEP. The vendor file is an open surface
  shell. Its four solder contacts fit the existing land rectangles, with
  the wire entry facing the PCB +Y direction. Installed lead bend and
  strain relief remain for physical verification.
- C22436135 is HC-PM127-4.3H-2x15PS. Its raw STEP bounds are 19.45 × 4.80 mm
  with Z from −0.30 to +4.30 mm. Land alignment is pending and this part is
  a catalog candidate only.


## Chassis and PCB mounting references

The PCB fit export omits the A15 rotary shelf, battery stop, pillar and MECH
fastener models. Eight screws and their receivers come from the current
hole axes. Main H2/H3/H5/H6 coincide with daughter H1–H4. The daughter H1/H2
outline ears now extend around the current Y121.40 axes. Both rear ears
previously stopped at Y123.65, leaving the drill centers outside the board.
The STEP check verifies PCB material around a full Ø4.50 mm circle at
all four daughter holes. The four M3×30
heads seat on the outer diffuser at chassis Z = 31.85 mm. The diffuser
is a chassis part, so the screw heads sit above the bare PCB stack in the
fit view. Main H1/H4/H8/H9 use M3×5. Main H7 shows a local section of the
integral chassis pillar. The screw bodies clear the modeled PCB holes and
chassis passages. The mount reference group contains plain Ø5.2 mm stack
bosses, Ø6.3 mm H1/H4 references, and Ø7 mm H8/H9 references, all with a
Ø4 mm heat-set pilot. The longer stack stations include a Ø3.4 mm relief
below the pilot. These are nominal shape references for chassis CAD. Installation overlap between heat-set inserts and their
pilot bores is intentional.

The [front and rear chassis supports](build/A16-chassis-supports-fit.step)
are a separate overlay in the same STEP coordinate frame. The original
rear block had 0.700 mm³ of overlap with the upper ends of the raised
Hosyond header pins. The overlay uses the current front support and a
rear relief candidate with a 0.25 mm allowance around the interference
bounds. The rear candidate clears the modeled pins. Both rear screw bores
and their surrounding 0.70 mm exclusion bands, and both outer dock regions,
remain outside the relief. Use the current chassis keys and ledges to
locate the blocks. The rear relief is a fit candidate for the native
chassis design and physical print check.

## LEADER motor drawing

The fit PCB uses the dimensioned LEADER-3097 Rev 0 drawing, page 9 of 10,
for the LCM1030A3097F can, tape, foam and maximum adhesive outlet. The
installed model shows the foam compressed by 0.085 mm. The separate
straight-lead model shows the specified 27 mm length, including the nominal
1.5 mm stripped ends. Wire insulation diameter and pitch are estimates from
the drawing. The [lead-fit chassis](../../../mechanical/fusion/a16_v03/print-set/main-chassis-haptic-tangent-fit.step)
adds a local relief for the maximum adhesive outlet and grooves for the two
leads. The H1 station and cell positions stay fixed. The cuts preserve the
heat-set pilots, at least 0.30 mm of nominal side wall beside both new pilots,
and the original shoulders at the PCB plane.

The current grouped assembly omits the wire models. The
[prior lead-study assembly](build/A16-assembly-haptic-lead-fit.step) shows
the direct path through the slot to both WAGO ports. Modeled centerline
lengths from the LEADER drawing datum to the stripped tip are 24.83 and
24.92 mm including 4.50 mm of bare conductor. The smallest modeled bend
radius is 1.00 mm. The PCB-side adhesive strain-relief envelope is a keepout
for a physical attachment. The nominal geometry leaves only 0.08 mm of
length on the longer lead at the drawing's 25 mm minimum. Confirm actual
installed slack and adhesive retention on a sample.

Direct AWG32 termination is a recorded prototype deviation from the
26–22 AWG WAGO rating. The model uses re-stripped ends because the motor
drawing specifies 1.50 mm factory stripping. The geometric fit does not
establish terminal retention or electrical suitability.
[WAGO connection data](https://pimassetsprdst.blob.core.windows.net/assets/apc_Original/20/66/32722066.pdf#page=2)

[LEADER-3097 drawing](https://xonstorage.z8.web.core.windows.net/pdf/leadertech_lcm1030a3097f_apr22_xonlink.pdf#page=11)


The current H8/H9 axes are KiCad (135.50, 37.00) and (146.50, 37.00) mm.
Both use cylindrical Ø7 mm bosses and Ø4 mm pilots. The boss walls sit
0.24 mm outside the Ø10.4 mm motor pocket and 0.25 mm from the nominal
adhesive outlet envelope. H1 stays fixed. J29 sits at (141.00, 30.60) mm
on F.Cu over the underside motor and opens toward the existing wire slot.
U20 and nearby parts were moved out of the mount and terminal footprints.
The earlier full-length wire paths predate this J29 placement.

C42, C43, C90 and C91 were moved underneath the Hosyond assembly on F.Cu.
All four are 3.3 V rail bypass parts. The closest modeled separation to
the Hosyond solids above each of their sites is 10.26 mm.
