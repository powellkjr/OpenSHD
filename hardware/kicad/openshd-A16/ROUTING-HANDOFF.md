# OpenSHD A16 routing handoff

Use the current A16 fit PCB files as the placement baseline. Prepare the main PCB, daughterboard and folded breakaway riser for a non-antenna routing review. The [A16 design handoff](README.md) and [GPIO map](../../../design/OpenSHD-GPIO-Map.md) describe the current decisions. Preserve routing, fabrication, cell installation and power-up HOLD dispositions while resolving the gates below.

## Inputs and first checks

- Open [main-fit.kicad_pcb](main-fit.kicad_pcb) and [panel-fit.kicad_pcb](panel-fit.kicad_pcb) separately. Save a fresh DRC baseline for each. Work from the [parts decisions](quote-only/decisions.csv) and the [power](Power.kicad_sch), [NFC](NFC.kicad_sch) and [headset](Headset-main.kicad_sch) studies. Reconcile the netlist by block before routing. These sheets are standalone studies and a full board update from any of them can disconnect unrelated circuits.
- Use the checked-in fit PCBs as the placement baseline. `boards.py` rebuilds the study from A15 and can overwrite hand-tuned placement or routing. Custom footprint geometry is embedded in the boards. If KiCad flags an inherited `OpenSHD` footprint during library comparison, its sources are in the tracked A15 [main library](../openshd-A15/OpenSHD.pretty) and [faceplate library](../openshd-A15/faceplate/OpenSHD.pretty). Compare against the placed geometry before applying any library update.
- Resolve the Harwin socket pin-bore and SMT copper spacing on both boards with the footprint drawing and board house. The study reports 0.110 mm bore-to-SMT copper clearance. Confirm the riser orientation, all 30 contact mappings, insertion and current sharing. Agree on stackup, fabrication rules and any placement changes before detailed routing.
- Freeze board outlines, holes, front ports, SW4, D12 and D14, and the J21 mechanical interface with the case work. Flag moves that affect the enclosure.

From the A16 directory, regenerate the reports with KiCad 9. The baseline using CLI defaults reported 150 main violations and 492 unconnected items, and 93 panel violations and 408 unconnected items. Compare the exported power sheet and placed pad-to-net assignments before routing. The [BOM audit](quote-only/BOM-AUDIT.md) lists sourcing gaps.

```bash
mkdir -p build
kicad-cli pcb drc --format json -o build/main-drc.json main-fit.kicad_pcb
kicad-cli pcb drc --format json -o build/panel-drc.json panel-fit.kicad_pcb
kicad-cli sch export netlist Power.kicad_sch -o build/Power.net
python verify_power_placement.py build/Power.net
```

## Electrical constraints

- Prioritize the HUSB238/TPS259470A/BQ25798 power path and 5 V buck. Review switching loops, returns, copper and thermal paths. Resolve the protected 2S pack interface and verify the 9 V PD assumptions before lifting the applicable holds. D14 uses BQ25798 STAT and input-derived power with SW4 off.
- Shared I²C is GPIO5/6. TCA9534 at 0x20 uses P0 for NFC VEN and P1/P2/P3 for PTT, ISAC and encoder push. Encoder A/B use GPIO12/13. PN7160 IRQ uses GPIO48. BQ25798 at 0x6B connects through the switched-3.3 V TMUX1511, with its INT open. The IMU address is 0x6A. Check pull-ups, bus loading and off-state isolation.
- Flipper contacts 6/7/17 use GPIO38/4/14. Verify the actual Hosyond RGB DIN connection before bring-up and isolate it if it shares GPIO38 or GPIO48. Keep native SPI chip selects and check bus power states. GPIO15 drives the separate D12 status pixel through its AHCT buffer.
- Use GPIO7 BCLK as the ES8311 internal clock source in I²S target mode. The legacy MCLK junction contact stays undriven. Review audio returns, USB D+/D− routing, accessory protection and SD/SPI before general routing.
- Preserve the 58.5 × 31.9 mm all-layer NFC coil reservation and matching/VNA access. Keep the RF leg on HOLD. Defer the coil, ferrite selection and tuning. Keep the crystal, bypass and EMC filter close to U9, then keep the matching-to-coil path short and symmetric. Route Flipper upstream rails and their returns in the side corridors. Verify the end fanout and keep switched runs local to J5/J6.

## Review deliverables

Once routing is cleared to proceed, deliver routed PCB files, new DRC and connectivity reports for both boards, an explicit list of intentional open RF nets, and an updated STEP if any placement changed. Review power and return paths, J21 continuity and separation, and access to test points. Keep fabrication outputs on HOLD pending the separate release checks.

Budget **24–40 engineering hours** for non-antenna work across all three boards, including review. The Harwin clearance decision, final stackup and any required footprint rework drive the range.

The latest placement pass retains H1–H7 and the current haptic and compass footprints. Register a fresh main STEP before checking the moved component bodies, cell clearances and microSD eject path. Confirm the proposed motor terminal, slot and reliefs before changing the outline.

The charging target includes qualified 5 V fallback and run-while-charging. Resolve the U21 input window and source-aware input-current limit before routing the power stage. TP250–TP263 are placed and unrouted.

The locked BQ25792RQMR uses A16 reference U4 and the existing RQM0029A land pattern and package model. R103 is 6.04 kΩ for 2S and 1.5 MHz. L101 is FXL0420-1R5-M on a provisional land pattern. The power schematic adds U28 (INA300AIDGSR) and R263 (20 mΩ) on the battery-positive branch, with a nominal 0.60 A trip. U28 is supplied from CHG_LED_3V3. Its active-low FAST_OK_N needs REGN_READY and active-charge qualification in the RGB logic. U28, R263 and the support passives are placed. Two Kelvin traces connect the shunt to U28. The battery power path and remaining sense-stage connections are open. U6 LMV339IDR implements the four NTC comparisons with attenuated sense inputs and fault feedback. U27 retains REGN qualification of /CE. Thresholds and fail-safe operation remain on HOLD for validation. Pack protection and RGB priority remain open.

The working fit board uses CH224A at U20 with 6.8 kΩ on CFG1 for a 9 V request. U21 remains as the eFuse with nominal 4.19 V rising UVLO. The BQ25792 owns USB D+/D− detection and its 9.09 kΩ / 10 kΩ ILIM divider targets 2.0 A at nominal REGN. U20, C101 and R101 are placed outside the H1 keepout. Validate the 5 V source allowance and CH224A land pattern before power-up. Use the checked-in board for placement. The generator still carries the earlier U20 placement.

U29–U31 and their support parts are placed. D14 is the LTST-S310F2KT on B.Cu at the existing charge-indicator window, with the lens facing the I/O edge. Its land pattern follows Lite-On's solder-pad drawing. R242 is the 10 kΩ STAT pull-up. Check the lens position against the physical shell. The RGB and USB circuits remain unrouted.

The power sheet and fit board use the existing BT1–BT4 contacts at their original coordinates. BT1 and BT4 share the series midpoint net. F1, HY2120-CB, two AO4406A protection FETs and both HY2213-BB3A sense channels are placed. Each BB3A drives an AO3400A N-channel FET and a 62 Ω, 0.5 W bleed resistor. The current board contacts are on 44 mm transverse cell axes and about 70.6 mm longitudinal spacing. Preserve the existing cell positions during routing.

The main-board silkscreen marks both cell polarities and labels the 19 power and NFC test pads on their probe sides. The screw markings follow the current assembly hardware BOM. Main H1 and H4 use M3×5, main H2/H3/H5/H6 and panel H1–H4 share the M3×30 stack screws, and main H7 is the pillar opening.

The H1-shared haptic fit keeps H1 at KiCad (141.00, 21.15) mm and
the 10 × 3 mm motor at (141.00, 29.95) mm. H8 at (135.50, 37.00) and
H9 at (146.50, 37.00) are Ø3.4 mm non-plated holes. Their Ø7 mm bosses
retain Ø4 mm insert pilots and clear the Ø10.4 mm motor pocket and
maximum adhesive outlet. The 2.5 × 3.5 mm wire slot at (141.00, 40.45)
is an internal Edge.Cuts contour with R1 corners. H1 and both cells
remain fixed. The chassis derivative contains the outlet relief and
revised bosses. The native Fusion document still needs those updates.

J29 is the exact WAGO 2059-322/998-403 CADENAS model at (141.00, 30.60)
on F.Cu with wire entry toward +Y. U20 and nearby parts clear the new
terminal and screw locations. C42, C43, C90 and C91 are 3.3 V bypass
capacitors placed beneath the Hosyond on F.Cu. The checked model showed
10.26 mm clearance at their sites. Both J21 sockets are SMD-only. The
riser retains its plated holes.

The [latest grouped fit STEP](build/A16-assembly-XKB-haptic-placement.step)
omits wire geometry. Recheck installed lead bend, slack, strain relief
and terminal grip at the relocated WAGO. Direct termination of the
motor's AWG32 lead remains a prototype deviation. Main DRC reports
175 findings and 499 unconnected items. Panel DRC reports 57 findings
and 408 unconnected items. The placement checks leave the routing and
fabrication holds in effect.
