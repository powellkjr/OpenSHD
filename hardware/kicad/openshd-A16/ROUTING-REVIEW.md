# A16 non-antenna routing review

Base commit: 6f90279. These partially routed KiCad 10.0.9 candidates preserve the case-frozen placement, footprint pads and nets, board outline, and NFC rule areas. Do not regenerate them with boards.py.

| Board | Baseline violations | Candidate violations | Baseline opens | Candidate opens |
| --- | ---: | ---: | ---: | ---: |
| main-fit | 231 | 231 | 451 | 273 |
| panel-fit, including riser | 188 | 188 | 408 | 186 |

No violation changed identity. Main work includes BUCK_IN, protected and raw USB VBUS, the 5 V panel feed, ground pours, headset links, and selected control and SD/accessory traces. Panel work includes power and return routes, a wider 5 V trunk pour, ground stitching, and selected LED and control traces. The riser power, grounds and most active signals are routed. TX9 remains open and legacy MCLK stays undriven. Physical J21 continuity and isolation remain to be tested.

The 58.5 x 30.75 mm all-layer NFC reservation and VNA access are preserved. Coil geometry, matching, receiver network, ferrite and tuning remain deferred. Intentional RF opens are on TX1, TX2, EMC_P/N, MATCH_P/N, COIL_P/N, RX_TAP_P/N and RXP/RXN, under /NFC/. The 27.12 MHz clock and host/control routing remain incomplete. Basic support targets from NXP AN12988 include 1 uF VDD_PAD, 4.7 uF VDD_UP, 100 nF VMID, two 2.2 uF TVDD capacitors, and 2.2 uF at each DVDD and AVDD. These are schematic follow-up items.

Continue non-antenna routing at risk while [J21 DFM](J21-DFM-inquiry.md) and stackup are open. Fabrication, cell installation and power-up remain on HOLD. Review switching loops and returns, remaining narrow power necks and current sharing, USB pair geometry and returns, panel LED power, and audio returns. The USB routing trial with layer changes was excluded from these boards. No placement change requires a new STEP.

## Reproduce review

Run the following from this directory on both the base checkout and this branch, saving the baseline reports before switching. Use KiCad 10.0.9 and the included footprint table. There are no A16 companion project files or custom DRC rules in these candidates.

```bash
mkdir -p build
kicad-cli pcb drc --format json --severity-all --all-track-errors -o build/main-drc.json main-fit.kicad_pcb
kicad-cli pcb drc --format json --severity-all --all-track-errors -o build/panel-drc.json panel-fit.kicad_pcb
python compare_routing_drc.py /path/to/base-drc.json build/main-drc.json
python check_routing_geometry.py /path/to/base/main-fit.kicad_pcb main-fit.kicad_pcb
```

Run the same comparisons for the panel. The geometry script uses KiCad's pcbnew Python module.
