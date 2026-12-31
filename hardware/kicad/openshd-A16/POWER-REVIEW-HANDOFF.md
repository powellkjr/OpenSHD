# OpenSHD A16 power design handoff

[OpenSHD A16 development branch](https://github.com/powellkjr/OpenSHD/tree/a16-development) · [A16 files on GitHub](https://github.com/powellkjr/OpenSHD/tree/a16-development/hardware/kicad/openshd-A16)

Use the archive as the review snapshot. It contains the current working copies of the power schematic and procurement BOM. The fit board copies and usb_input.py let check_input.py run against the same snapshot.


## What the finished board must do

| Requirement | Acceptance criterion |
| --- | --- |
| Ordinary 5 V USB charging | Charge the 2S pack from a supported 5 V USB source, including with the system switch off and ESP32 unpowered. Use a buck-boost charger or equivalent to raise 5 V to the voltage needed by the pack. Detect or otherwise establish the allowed input current for each supported USB source type. A low-current source can charge more slowly or pause charging under load. |
| Run while charging | Power the system from the charger power path while charging with the remaining input power. Define what 5 V sources can sustain normal play and verify peak load, battery supplementation where intended, and recovery when the load drops. Verify that system load does not defeat charge termination. |
| Faster USB-C PD charging | Pick the lowest practical source contract that provides a useful increase in battery charge current while playing. Size it from measured system load, battery limits, conversion efficiency, protection tolerances and thermal limits. Fall back cleanly to ordinary 5 V. **9 V / 3 A is not a requirement.** |
| Two series 18650 cells | Charge a 2S pack with individual cell monitoring, balancing and protection. Select exact cells and confirm their charging voltage, current and temperature limits. Document balance thresholds, balance current, and charge/discharge protection, including per-cell overvoltage and undervoltage, overcurrent and short circuit. |
| Autonomous temperature protection | Independently monitor both cells while the ESP32 is off. Either cell outside its allowable charging window must inhibit charging in hardware. Keep the two existing 33 kΩ pullups and TH1/TH2 locations as design inputs. Validate sensor open/short behavior, invalid monitor supply, startup order, hysteresis and thermal lag. Apply the cell manufacturer's limits on temperature-dependent charge current. A hard window alone is acceptable only if those limits are met throughout the allowed range. |
| Passive RGB charge status | Replace the amber charge indicator with a low-cost side-view RGB LED at the I/O edge. Amber means charging slowly, green means fast charging, red means charge fault or hardware temperature inhibit. Status must work with the ESP32 off, using hardware signals and simple analog or logic circuitry as needed. Red takes priority. Define behavior for no source, complete, negotiating and temporarily paused. Preserve the separate activity LED. |
| Low cost and easy assembly | Prefer inexpensive, stocked JLCPCB parts, Basic where practical. Compare actual assembled cost at prototype and production quantities, including Extended fees, availability, alternates and any pack hardware. Use verified manufacturer CAD and land patterns where available. Verify fit before committing placement. |
| Bring-up access | Preserve power and temperature probe pads. Confirm access with the enclosure installed where practical. Include grounds near measurements and add access for any new status, source-valid or protection nodes that need debugging. |

## Current design and known gaps

- **USB input** — U20 HUSB238 negotiates independently of the charger. R102 is 4.53 kΩ for the current 9 V / 1.5 A request. U21 TPS259470ARPWR provides input protection and inrush control. Its calculated rising UV threshold is 7.81–8.12 V, so this circuit physically blocks ordinary 5 V. A revised input path also needs to enforce the 5 V source's current allowance. Verify USB-C current advertisement, PD contract handling and USB-A-to-C behavior as applicable. A VBUS reading alone does not establish how much current may be drawn.
- **Current ceiling** — U4 BQ25798 is a buck-boost charger with SYS power path. R113/R114 (15.4 kΩ / 10 kΩ) set a nominal 1.21 A USB input ceiling, with a divider-only estimate of 1.00–1.324 A before charger regulation error. U4's 2S reset settings are 8.4 V and 1 A battery-side. At nominal 9 V the present clamp allows about 10.9 W input before conversion losses. SYS load takes from that budget before the battery. The 1.5 A request matches the present circuit and is provisional. Check the eFuse's guaranteed trip margin, board thermals and source limits before raising the charger clamp.
- **Pack closure** — The charger regulates total pack voltage. The study still needs a selected and verified pack protection and balancing implementation, exact cells and a final qualified charger inductor (L101).
- **Temperature interlock** — TH1/TH2 are Murata C98098 0201 thermistors beneath the cell midpoints, with approximately 0.53 mm nominal PCB-to-cell clearance. Confirm tolerance and thermal coupling to each cell. R255/R256 are the 33 kΩ pullups. U26 uses four comparisons for two identical hot/cold windows. U27 qualifies REGN and Q1 pulls CE low only when the interlock qualifies. R105/R106 set a fixed TS bias. Review the actual schematic for threshold accuracy, common-mode limits and fail-safe behavior. Charger die temperature is distinct from either cell temperature. MCU telemetry is optional and must never be required for cutoff.
- **Charge indicator** — D14 is currently an amber LED driven by U4 STAT from a regulator on VBUS_SAFE. STAT alone cannot tell slow from fast, and the external CE temperature inhibit needs its own indication. Decide whether green is a negotiated higher-power mode or an actual battery-current threshold. If green means actual fast charging, qualify it with battery current so play load or charge taper cannot give a false green. Review how the hardware decodes fault blink, temperature inhibit and complete.
- **Test pads** — TP250–TP263 expose raw and protected VBUS, REGN, ILIM, SYS, pack voltage, regulated 5 V, NTC1, NTC2, CHG_OK, CE, STAT and ground. Pads are unrouted and excluded from procurement.

## What to return from the review

1. Recommend the lowest assembled-cost architecture that meets every requirement. Compare retaining the BQ25798 and revising the USB front end against any cheaper complete alternative. Identify who owns source detection, current enforcement, power sharing, balancing, pack protection and the RGB states.
2. Supply a complete schematic or pin-level circuit and a BOM with exact MPNs, LCSC/JLCPCB IDs, availability, price, feeder fees, alternates and manufacturer documentation. Include worst-case source current limits, battery charge current, eFuse margin, power dissipation, temperature thresholds and a charge-status truth table.
3. Define bench acceptance for 5 V with and without PD, weak sources, PD fallback and reconnect, low-pack startup, switch-off charging, play while charging, termination and balancing, both cells hot/cold, both thermistors open/short, monitor brownout, and every LED state. Resolve pack, inductor, USB and thermal HOLD items before routing or power-up.

## Files to send with this handoff

- [Power schematic](Power.kicad_sch) and [KiCad main fit board](main-fit.kicad_pcb)
- [Assembly decisions and sourcing](quote-only/decisions.csv) and [BOM audit](quote-only/BOM-AUDIT.md)
- [A16 design notes](README.md), [routing handoff](ROUTING-HANDOFF.md) and [input limit calculation](check_input.py)
- [TI BQ25798 datasheet](https://www.ti.com/lit/ds/symlink/bq25798.pdf), [TI TPS25947 datasheet](https://www.ti.com/lit/ds/symlink/tps25947.pdf) and [Hynetek HUSB238 datasheet](https://en.hynetek.com/uploadfiles/site/219/news/1ad9e8fa-b39c-46a5-a984-152771d4ac69.pdf)

**Review state** — A16 is an unrouted fit study. The current circuit has not passed bench validation. Fabrication, cell installation and power-up remain on HOLD.
