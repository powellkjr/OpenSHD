# A16 CAD status

The current KiCad placement exports are [A16-main.step](build/A16-main.step) and [A16-panel.step](build/A16-panel.step). Both retain the existing board datum. D12 includes the OPSCO SK6812SIDE-A-S model and has 0.40 mm nominal I/O cover clearance. D14 uses the C284950 EasyEDA STEP for LTST-S310F2KT with the lens oriented toward the existing aperture. The registered LED has zero nominal overlap with the cover and 0.30 mm minimum clearance. TH1 and TH2 use 0402 Murata envelopes and have 0.282 mm nominal clearance to the cells after a 3 mm inward shift. Validate the thermal interface and available gap with the real cells and assembly tolerances.

The cell-overlapping power and charge-indicator placements moved to B.Cu. The INA300/shunt cluster moved into the center corridor with its Kelvin tracks. This placement check covers the cell-facing side. Recheck the relocated B.Cu parts against the chassis before release. J29 uses a WAGO 2059-322/998-403 drawing-based envelope. The [haptic fit STEP](build/A16-haptic-fit.step) includes the motor, all three bosses, screws and inserts, and the new H8/H9 PCB drills. The actual chassis cuts and wire slot are still on HOLD.

The six remaining main-board courtyard flags involve fixed contacts, holes and connectors. The current J2/BT2 and J8/BT4 solids clear by 0.93 mm and 0.63 mm respectively. The existing rear hardware checks record nominal shank, insert and connector clearance for H5 and H6. Retain these flags until assembly tolerances and cell insertion travel are checked.

**HOLD for fabrication, routing, cell installation and power-up.** These models support the fit study. The main now includes the selected A16 power footprints and provisional supporting packages. The STEP results below predate the U21 input gate and its eight support parts.

## Imported geometry

| Part | KiCad reference | Source and status | Local model bounds (mm) |
| --- | --- | --- | --- |
| M50-3151542 | J21 on both boards | Exact Harwin STEP supplied by the user through Supplyframe; 31 valid solids | 19.43 × 4.50 × 2.80, including 0.60 mm locating pegs below the seating plane |
| M50-3901542 | JR1 and JR2 | Exact Harwin STEP supplied by the user through Supplyframe; 31 valid solids | 19.05 × 8.77 × 5.405, including 2.005 mm PCB tails |
| VZ43FC1B5640007L | Main M1 | Eleven valid solids extracted from M1 of the MikroE Vibro Motor 2 Click model. The component is identified as Z4FC1B1301781 in the assembly; the board schematic identifies M1 as VZ43FC1B5640007L. | 10.988 × 4.520 × 4.850 |
| PJ-393-8P | Main J8 | Exact G-Switch EasyEDA STEP, normalized in the footprint frame | 14.50 × 9.373 × 5.75, including terminals and locators |
| HUSB238_002DD | Main U20 | Downloaded third-party DFN-10 package STEP, rotated to terminal rows and pin-one mark | 3.02 × 3.00 × 0.91, including 0.02 mm terminal offset |
| BQ25798RQMR | Main U4 | C2876593 EasyEDA STEP seated to drawing-derived RQM0029A footprint | 4.02 × 4.02 × 0.93, including 0.02 mm terminal offset |
| SLW-122-01-L-S | Main J1 and J3 | Existing A15 Low22H fit envelope retained | 4.57 mm nominal socket body height |

The fitted Harwin and motor STEP files are in [models](models/). [prepare_cad.py](prepare_cad.py) extracts and reorients the geometry. The original downloaded Harwin files and the extracted motor are also recorded in the shared [manual cache](../../../cad-multisource/manual/). The exact component pin labels in the vendor footprint and A16's custom logical map differ in their X direction for the socket. The model placement is centered, and physical anti-reversal marking and continuity must be confirmed before release.

The motor model is shorter than the 12 mm overall nominal length used for the existing clearance envelope. It also has J leads centered 2.70 mm apart versus the A15 footprint pad centers 2.10 mm apart. Its terminals still overlap the pads nominally. Keep the existing conservative A15 motor envelope for clearance calculations until the physical motor, terminals and rotating weight are verified. The extracted CAD is a fit-study candidate.

### Provenance

The user supplied `LIB_M50-3151542.zip` and `LIB_M50-3901542.zip`. Both contain the manufacturer-associated STEP, the ECAD footprint and a license file. Source pages are [M50-3151542](https://www.harwin.com/products/M50-3151542) and [M50-3901542](https://www.harwin.com/products/M50-3901542).

| File | SHA-256 |
| --- | --- |
| Original M50-3151542 STEP | `456d957450ec0a1b53ca3ef0652229f7a45067f0349b9889fb6c88270d69e8ce` |
| Original M50-3901542 STEP | `2e684e17f3f45a544b38c68e94fa92a9919d4eb8481612559153b85c970d7b3e` |
| Original MikroE assembly STEP | `a66fbaa5b936b8cf5a8f6c91695b8951bb9c2d6277e5cb63df907e1a48d16746` |
| Normalized motor STEP | `0d63b419af14388d71f2d5463f75b96bd950b6d613c4b431067c1d7c343ab891` |

Motor source [MikroE CAD archive](https://download.mikroe.com/documents/2d-3d-files/vibro_motor_2click_2D_and_3D_files.zip) and [board schematic](https://download.mikroe.com/documents/add-on-boards/click/vibro_motor_2_click/vibro-motor-2-click-schematic-v100.pdf).

## Remaining models

### Replacement for discontinued J8

Selected **G-Switch PJ-393-8P, C5155561**, assigned to A16 J8. [JLCPCB](https://jlcpcb.com/partdetail/C5155561) lists 526 in stock (524 orderable in the examined snapshot), 1 A/20 V, gold-plated phosphor-bronze contacts, 5,000 mating cycles per the datasheet and both Economic and Standard SMT assembly. The [manufacturer drawing](https://atta.szlcsc.com/upload/public/pdf/source/20220909/6AF94D9BC694BC6A4338DC401E815FE1.pdf) shows a 14.5 × 6 mm housing, nominal 5.05 mm height, Ø5.50 mm nose and four normally closed shunts (1–5, 2–6, 3–7, 4–8). Based on the contact order from the mouth, pin 1 is sleeve, 2 ring 2, 3 ring 1 and 4 tip. Confirm using an inserted CTIA plug prior to fitting. With 2 grounded and 6 used for sense, the switch opens when inserted. U19 is now the pin-compatible [TI SN74LVC1G14DBVR](https://www.ti.com/lit/ds/symlink/sn74lvc1g14.pdf), [C7835](https://jlcpcb.com/partdetail/TexasInstruments-SN74LVC1G14DBVR/C7835), inverting the raw sense signal to preserve AMP_CTRL polarity. Both remain DNP HOLD. The new footprint uses the EasyEDA land centers and dimensions with two drawing-based locator bores. The exact model has 19 valid solids and the mouth follows the updated footprint, with locator tips 0.5 mm below nominal board seating. The cabinet opening, manufacturing tolerances and physical contact continuity remain open.

The alternative [SHOU HAN PJ-342, C668606](https://jlcpcb.com/partdetail/ShouHan-PJ342/C668606) has 77,823 listed in stock, 14 × 6.4 × 4.5 mm body, gold contacts and 0.5 A rating, but JLCPCB lists Standard-only/high-difficulty assembly. Its [manufacturer drawing](https://atta.szlcsc.com/upload/public/pdf/source/20251231/924E635E10A91185F4A65C00EFDCE874.pdf) shows six pads numbered 2–7 and two normally closed shunts. Confirm which contact is ring 2 and whether an appropriate insertion detect signal can be obtained before selecting it.

Both existing EasyEDA STEP candidates were retrieved into the manual cache and imported as valid solids in FreeCAD. C5155561 spans 14.50 × 9.373 × 5.75 mm, including terminals and locators. C668606 spans 14.00 × 8.40 × 5.606 mm in its raw model frame. Both require seating and orientation verification against the exact footprint. Their source URLs and SHA-256 are recorded below.

| Candidate STEP | SHA-256 |
| --- | --- |
| [C5155561](../../../cad-multisource/manual/C5155561.step) | `e4c16c958fbb2c0f1533fb12d2c4d1ab8ff3344ae1713a40e28e1ddbd5d966b2` |
| Normalized PJ-393-8P STEP | `ed0299fd5e99830651d9df0e5a1c4bc4f77a78cf110d4c7908683b3b7ed58300` |
| [C668606](../../../cad-multisource/manual/C668606.step) | `dda14da520e68d34d71adcfbf0d8d48a5f79c2a8c8319f0e67b824b261389d64` |

The refreshed A16 offline retrieval report has 61 active catalogued targets. 57 have STEP candidates whose SHA-256 hashes match the cache. Standard KiCad models cover three others (C5448886 0603 capacitor, C7835 SOT-23-5 inverter and C7558046 microphone). The only target without an exact candidate or standard model is the Samtec SLW-122-01-L-S (C22160621), which uses the existing low-profile fit envelope and still needs exact manufacturer CAD. The extracted motor needs physical dimensional confirmation. HUSB238, BQ25798 and the original buck inductor are now assigned. The 29 added power support components have provisional package geometry pending MPN and ratings selection. U21 has a provisional footprint and no assigned 3D model. The protected pack remains unresolved.

- Fritzing's local library has generic headers but no entries for the exact Samtec, TRRS or motor MPN. Fritzing electrical/graphic parts do not provide a mechanical STEP reference here.
- KiCad's `PinSocket_1x22_P2.54mm_Vertical.step` has an 8.5 mm body above the board, so it is unsuitable for the selected 4.57 mm low-profile socket fit. The installed audio connector library lacks the exact SJ2-35464A-SMT-TR model.
- [Adafruit CAD Parts](https://github.com/adafruit/Adafruit_CAD_Parts) at tree `0be074c1c4855bdb660f1d18809d5897756d6f3c` includes a TRS jack and TRRS Trinkey assembly but no matching exact low-profile socket, TRRS jack or vibration motor model.

## Fit-board export checks

KiCad 9 exported the full [main PCB](build/A16-main.step) and [daughter panel](build/A16-panel.step), including their substrates and assigned component models, using `--subst-models` and the explicit project directory. The main has 146 footprints with 140 modeled footprints (143 model occurrences); the panel has 153 with 149 modeled footprints. The ten remaining footprints are bare mounting holes. The exports reported no missing model. The panel has both opposing JR1/JR2 plugs and all 46 LED references. The prior folded assembly sweep remains the conservative enclosure clearance reference and should be repeated with actual assembled part tolerances before release.

The normalized jack has two 1.0 mm pegs aligned with the 1.2 mm board bores. The first placement had only 0.052 mm nominal BT4 clearance. The revised placement moves J8 left 0.28 mm and inward 0.45 mm, SW4 left 0.25 mm, and both B-cell contacts right 0.35 mm, preserving their relative axis. Nominal solid checks show zero intersection and minimum clearances to SW4 and BT4 of 1.095 mm and 0.682 mm. KiCad DRC reports no remaining copper, courtyard, copper-edge or shorting error at these revised placements. Check shell openings, spring travel and dimensional tolerances before release.

### Power IC provenance and placement

HUSB238 pin rows and pin-one mark were measured from its raw third-party DFN-10 package model, which required a clockwise quarter turn. BQ25798 exposes the asymmetric RQM land pattern, including the four L-shaped corner pads. Both STEP candidates are valid solids and have terminal surfaces 0.02 mm below the body datum. The model offsets seat them at the PCB surface. The HUSB package model is slightly taller than the nominal drawing, providing a conservative fit envelope. Exact Hynetek manufacturer CAD remains unconfirmed. [HUSB238 drawing](https://cdn-learn.adafruit.com/assets/assets/000/125/150/original/husb238_datasheet_full.pdf) · [BQ25798 RQM drawing](https://www.ti.com/lit/ds/symlink/bq25798.pdf)

Original downloadable model sources are the [pinned stoplight DFN-10 STEP](https://raw.githubusercontent.com/willpuckett/stoplight/94c9026b9102213c742b99c42cc0796d6d59f4e8/stoplight.3dshapes/DFN-10_L3.0-W3.0-P0.50-BL-EP2.5.step) and [BQ25798 EasyEDA STEP](https://modules.easyeda.com/qAxj6KHrDKw4blvCG8QJPs7Y/f47be3de30ff4612a9ae20fa50e1adc6).

| Model | SHA-256 |
| --- | --- |
| C7471904 original | `71244a1550be23b133620832a62265af18f33fcc6e9b64ae85896f5c94d1606a` |
| HUSB238_002DD-oriented.step | `27e04582569581c22bcaea462db801860244412c601a1a6694361e182c913df9` |
| C2876593 original / BQ25798RQMR.step | `19e0480c4222b6e36949f26b91bfdcb96dce979f53fdc1d87a98acd93352282b` |

The [power placement check](verify_power_placement.py) matched 134 physical endpoints against the A16 KiCad study netlist. U20 uses the former USB CC nets without external Rd resistors. U4 replaces the older IP2326; the legacy HY2120 protection placeholder has been removed because the protected pack boundary remains unresolved. All new power parts are DNP HOLD. Package geometry only is reserved for the supporting passives until sourcing, thermal and current ratings are resolved.

The tallest new underside package reservation is L101 at 1.805 mm in the KiCad model. Including the 0.085 mm seating offset, it projects 1.890 mm below the substrate and leaves 1.110 mm of the nominal 3 mm underboard allowance. The selected replacement inductor still requires electrical and actual package validation.

The inherited ESP32 carrier `DualUSB44.step` contained 553 valid solids but failed aggregate validity. [DualUSB44-solids.step](models/DualUSB44-solids.step) preserves all 553 solids and identical overall bounds, discarding non-solid import geometry and display colors. The original remains in A15. Original SHA-256 is `290c8f1ff930f4a850d2c6a6646c16d878921c66a525cb32e09b64dc69861779`; normalized SHA-256 is `d562df7b2a8129c8dfa2f5e2baa3f37ad5d9934c302f9eb203299cfa99a0f831`.

Both final KiCad exports import into FreeCAD as valid geometry. KiCad reported successful STEP writes. [assemble.py](assemble.py) trims the daughter panel tabs at the finished board edges, folds the populated riser and translates the daughterboard into position. The actual main and daughter component seating planes are 1.595 and 19.395 mm, giving the 17.8 mm gap. The 24 × 9.10 mm riser substrate occupies global PCB-frame X128..152, Y−74.715..−73.205 and Z5.945..15.045 mm. Both 30-contact header pin rows are centered on the main and daughter sockets at Y−76.5. Nominal insertion is 3.15 mm with 0.65 mm float at each end. Three inherited supports were shortened and four pieces of face hardware shifted to the actual 19.48 mm substrate seat. The single [A16 assembly STEP](build/A16-assembly.step) was independently read back with all 1,206 solids valid. The compound STEP retains mechanical geometry but does not preserve individual component display colors. The input and output power path remain HOLD; mechanical validity is not a routing or fabrication check.

| Export | SHA-256 |
| --- | --- |
| A16-main.step | `9e1574e42942a3f1b60423f0ff4a51c0500b95eea937e3174294db7a104ce4e2` |
| A16-panel.step | `c709816c898acd1c8370b0aa9b897c045fee29dbbbcc6e320a512c8c5c10b864` |
| A16-assembly.step | `0e7b4fb973ecb7b9972539c61ce51529a53dc0ef315375ca223a04d9d719a1f2` |

The CAD exports above predate the B.Cu PN7160 and TCA9534 placements. Main PCB DRC finds no placement conflicts involving the NFC footprints. Confirm the underside component clearance in the next case fit export. Coil geometry and ferrite are deferred to routing.

## SW4 status LED fit

[![Proposed status LED beneath SW4 with front and section views](status-led.svg)](status-led.svg)

D12 is centered at PCB X140.20, Y11.00 mm. Its lens faces the Y9.50 mm board edge, with 0.65 mm nominal setback using the maximum 1.70 mm body depth. The [OPSCO dimension and land drawings](https://datasheet.lcsc.com/datasheet/pdf/138728e42f83d0a5f7461ae6eb415d7f.pdf?productCode=C5378737#page=4) give a maximum 4.10 × 1.70 × 2.05 mm body. A FreeCAD envelope check against the local A16 assembly STEP found zero intersection and 2.54 mm to the nearest local non-substrate solid. The 2.05 mm height plus the modeled 0.085 mm seat offset leaves about 0.86 mm against the documented 3 mm nominal floor gap. The available STEP covers the assembly without the shell. Confirm the actual shell floor, wall, window, tolerances and switch travel before release.

D14, the Kingbright KPA-3010SECK-J3 side-emitting amber charge LED (C373621), is on B.Cu at X134.80, Y11.40 mm. Its 3.0 mm body sits 5.4 mm from the 4.0 mm RGB LED center along the edge, toward USB-C. Both face the Y9.50 mm edge. The fit render uses the downloaded OPSCO STEP for D12 and a drawing-sized 3.0 × 2.0 × 1.0 mm envelope for D14. KiCad reported the same DRC findings as the previous layout. The mockup shows adjacent, equal-width windows. Verify the shell light paths and visibility with the USB plug installed.

The fit review includes the downloaded PN7160 (U9) and TPS259470A (U21) candidates with pin 1 oriented to their PCB pads. Their nominal floor allowances are 1.94 and 1.92 mm, respectively. D12 leaves 0.90 mm with the downloaded catalog geometry. The exact Samtec SLW-122-01-L-S model remains open for J1 and J3. The older SJ2 jack and Hong Cheng IDC connector can be omitted from A16 CAD searches because the A16 board uses the modeled PJ-393-8P jack and Harwin riser connectors.

### PJ-393-8P enclosure fit reference

The rear-axis fit update retains J8 at KiCad X149.82, Y16.776. The separate [fit STEP](models/PJ-393-8P-fit.step) removes one elevated outboard solid in the EasyEDA export that does not match the [LCSC product photo](https://www.lcsc.com/product-image/C5155561.html?whichImg=0). The [supplier STEP](models/PJ-393-8P.step) remains archived. The KiCad pads, pin mapping and HOLD designation are unchanged. [prepare_jack_fit.py](prepare_jack_fit.py) selects the excluded solid by its source-frame bounds and verifies the retained 18 solids. Confirm the purchased jack profile and terminal clearance on a sample.

## Current placement export status

The main placement now uses U9 X127/Y100, with the two Flipper power groups and 1-Wire parts at the expansion end and the thermal support components between the cells. Previous STEP files predate this pass. The registered exporter now takes the U9, U21, D12 and D14 coordinates from the current board. Check the refreshed main STEP against the current chassis, both battery envelopes and the microSD card travel. The shared H1 motor and wider H7 support remain review concepts.

## Manufacturer J4 geometry

J4 now uses [Hirose's normalized product STEP](models/DM3AT-SF-PEJM5-Hirose.step) at the existing KiCad placement. The official download is listed on the [Hirose product page](https://www.hirose.com/en/product/p/CL0609-0031-0-00). Validation matched all eight signal contact locations and the 13.85 × 16.15 × 1.68 mm package envelope. The solid and board stance are valid. Physical card travel remains open.

Raw manufacturer STEP SHA-256 `1bd602d56d8eb7e1f1042a4df5e76f837868763ffda0f5af01fa159316472727`. Normalized STEP SHA-256 `1d340d3e9c42447ae4951fa2044426e69564c163dbb62e004d57a59d58452a55`. The [sourcing review](quote-only/SOURCING.md) distinguishes official CAD from cached third-party geometry.

## DigiKey CAD refresh

The seven user-supplied archives are cached in CAD multisource under their
LCSC keys. Source STEP files are retained as supplied. STEP conversions
from IGES preserve the vendor surfaces. The local fit copies were oriented
to the footprint seating planes and checked against every pad of each
representative footprint. Placements and the 0402 thermistors were retained.

| Cache key | Part | A16 references |
| --- | --- | --- |
| C20917 | AO3400A | Main Q1/Q5/Q6 |
| C3279852 | AO4406A | Main Q3/Q4 |
| C7978 | LMV339IDR | Main U6 |
| C51450 | PESD3V3L1BA,115 | Main D13 |
| C783615 | TCA9534PWR | Main U22 |
| C2866750 | TMUX1511PWR | Main U25 |
| C7835 | SN74LVC1G14DBVR | Daughter U19 |

The latest grouped export is [A16-assembly-haptic-lead-fit.step](build/A16-assembly-haptic-lead-fit.step).
The Samtec, G17 and 0201 thermistor files are references only.
