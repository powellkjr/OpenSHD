# OpenSHD A16 routing handoff

Start from `a16-development` at `1a1f296`. Prepare the main PCB, daughterboard and folded breakaway riser for a non-antenna routing review. The [A16 design handoff](README.md) and [GPIO map](../../../design/OpenSHD-GPIO-Map.md) describe the current decisions. Preserve routing, fabrication, cell installation and power-up HOLD dispositions while resolving the gates below.

## Inputs and first checks

- Open [main-fit.kicad_pcb](main-fit.kicad_pcb) and [panel-fit.kicad_pcb](panel-fit.kicad_pcb) separately. Save a fresh DRC baseline for each. Work from the [parts decisions](quote-only/decisions.csv) and the [power](Power.kicad_sch), [NFC](NFC.kicad_sch) and [headset](Headset-main.kicad_sch) studies. Reconcile the netlist by block before routing. These sheets are standalone studies and a full board update from any of them can disconnect unrelated circuits.
- Use the checked-in fit PCBs as the placement baseline. `boards.py` rebuilds the study from A15 and can overwrite hand-tuned placement or routing. Custom footprint geometry is embedded in the boards. If KiCad flags an inherited `OpenSHD` footprint during library comparison, its sources are in the tracked A15 [main library](../openshd-A15/OpenSHD.pretty) and [faceplate library](../openshd-A15/faceplate/OpenSHD.pretty). Compare against the placed geometry before applying any library update.
- Resolve the Harwin socket pin-bore and SMT copper spacing on both boards with the footprint drawing and board house. The study reports 0.110 mm bore-to-SMT copper clearance. Confirm the riser orientation, all 30 contact mappings, insertion and current sharing. Agree on stackup, fabrication rules and any placement changes before detailed routing.
- Freeze board outlines, holes, front ports, SW4, D12 and D14, and the J21 mechanical interface with the case work. Flag moves that affect the enclosure.

From the A16 directory, regenerate the reports with KiCad 9. The baseline using CLI defaults reported 142 main violations and 451 unconnected items, and 93 panel violations and 408 unconnected items. The freshly exported power sheet matched 158 placed pad-to-net assignments, including the charger telemetry switch and charging LED.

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
- Preserve the 58.5 × 30.75 mm all-layer NFC coil reservation and matching/VNA access. Keep the RF leg on HOLD. Defer the coil, ferrite selection and tuning. Capture any unresolved NFC support component choices explicitly.

## Review deliverables

Once routing is cleared to proceed, deliver routed PCB files, new DRC and connectivity reports for both boards, an explicit list of intentional open RF nets, and an updated STEP if any placement changed. Review power and return paths, J21 continuity and separation, and access to test points. Keep fabrication outputs on HOLD pending the separate release checks.

Budget **24–40 engineering hours** for non-antenna work across all three boards, including review. The Harwin clearance decision, final stackup and any required footprint rework drive the range.
