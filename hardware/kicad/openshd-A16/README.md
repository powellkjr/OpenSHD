# A16 · Vertical junction, power and NFC development

**HOLD for fabrication, routing, cell installation and power-up.** Preserve HOLD and DNP dispositions. The [main](main-fit.kicad_pcb) and [daughter panel](panel-fit.kicad_pcb) are unrouted fit studies. The main places the HUSB238, BQ25798 and TPS259470A with provisional supporting packages. Do not update the full board from the standalone schematic. See [CAD status](cad-status.md) and [assembly decisions](quote-only/decisions.csv).

## NFC

[PN7160 schematic study](NFC.kicad_sch) · [Generator](nfc.py) · [NXP hardware guide](https://www.nxp.com/docs/en/application-note/AN12988.pdf) · [NXP matching guide](https://www.nxp.com/docs/en/application-note/AN13219.pdf)

U9 is the I²C PN7160A1HN/C100E in HVQFN40. SDA5 and SCL6 use the existing 3.3 V host bus (GPIO5 and GPIO6). Grounded address straps select the 7-bit address 0x28. U22 is the [TI TCA9534PWR](https://www.ti.com/lit/ds/symlink/tca9534.pdf) on the same 3.3 V I²C bus. Its address straps select 0x20, C239 bypasses VCC, and P0 drives VEN. The existing pulldown holds VEN low while P0 is an input. Firmware must preload the output latch low before setting P0 to output, then assert VEN using NXP’s reset timing. An ESP32-only reset can leave VEN asserted. A stuck I²C bus can prevent a VEN reset, so verify bus recovery and system power-cycle behavior. IRQ stays on GPIO48 (J3.16). GPIO38 (J3.10) again reaches Flipper contact 6 through U14. Confirm the Hosyond pinout and isolate the onboard RGB data connection if it shares GPIO38 or GPIO48. Disable firmware use of that RGB pin. [A16 I/O review](../../../design/OpenSHD-GPIO-Map.md#a16-io-placement-review) DWL_REQ defaults low and has a service pad. The study assumes the shared 3.3 V supply for VBAT, VDD_UP and VDD_PAD. Verify regulator headroom, PN7160 power configuration and the bus pull-up/load budget. Implement the PN7160 NCI driver before reader bring-up.

The 58.5 × 30.75 mm all-layer keepout reserves the B.Cu etched coil area. The matching and receiver network and differential VNA pads are DNP HOLD. The study leaves the external-field wake detector unused. The NFC circuitry sits on B.Cu outside the coil keepout. KiCad reports no DRC violations involving these footprints. Check the populated underside against the case before freezing the fit. Select the 27.12 MHz crystal and bypass parts from the hardware reference. Synthesize the coil in the [NXP Antenna Design Hub](https://www.nxp.com/products/rfid-nfc/nfc-hf/nfc-readers/nfc-antenna-design-hub:NFC-ANTENNA-DESIGN-TOOL), then measure it with the enclosure, cells and candidate ferrite installed. Set matching values from the measured impedance and verify read/write performance. Coil geometry, routing and matching are deferred to the routing phase. Regenerate the fit PCB with KiCad 9’s bundled Python so the generator can flip the NFC footprints. See [OM27160A1HN / HW6635](https://www.nxp.com/design/design-center/development-boards-and-designs/PN7160-EVK).

For the first RF prototype, target reliable reads and writes with a representative tag from contact to 10 mm from the outside shell. Characterize performance out to 20 mm. Tune and measure with the final stack fitted. These distances are prototype targets.

## Daughter controls

J21 contacts 23, 25 and 28 carry active-low PTT, ISAC and encoder push to U22 P1, P2 and P3. Each input has a 10 kΩ pull-up to 3.3 V on the main PCB. The panel and breakaway card retain the same contact assignments. Encoder A/B remain on GPIO12/13 for quadrature, and SPI chip selects remain on native GPIO. A held PTT stays down while the expander keeps returning valid samples. The firmware releases PTT after 50 ms without a valid sample and requires a physical release before rearming. [GPIO map](../../../design/OpenSHD-GPIO-Map.md) · [A16 firmware profile](../../../firmware/README.md#install-and-build)

## Board status LED and Flipper

D12 is an OPSCO SK6812SIDE-A-S (C5378737) on B.Cu below SW4. GPIO15 drives the pixel through U23, a 5 V AHCT buffer. The LED uses switched system 5 V independently of the ring enable. One RGB pixel serves the board. Firmware shows steady orange during PTT transmit, cyan during receive, and a red double blink every five seconds when BQ25798 pack voltage is low. Transmit takes priority when both radio states are active. USB and Flipper TX/RX indications are reserved for their application data adapters. [Switch and LED fit mockup](status-led.svg)

Flipper contact 7 reaches GPIO4 via U14, with D10 protection restored. Contact 17 reaches GPIO14 via U15 and has a pull-up to switched F3V3 and local ESD protection. Test the analog transfer range and open-drain 1-Wire operation through the switch before release. The ES8311 takes its internal master clock from GPIO7 BCLK in I²S target mode. No dedicated MCLK GPIO is assigned. [ES8311 clock source](../../../design/OpenSHD-GPIO-Map.md#hosyond-gpio-allocation)

D14 is a Kingbright KPA-3010SECK-J3 side-emitting amber LED on B.Cu, 5.4 mm from the D12 center toward USB-C. Both lenses face the same board edge. The proposed shell windows are adjacent and the same width. A TLV76033 derives a separate 3.3 V indicator rail from protected charger input VBUS_SAFE. U4 STAT sinks the LED current, so charge indication works with SW4 off and consumes no ESP32 pin. Solid indicates charging, 1 Hz blink indicates charge suspension, and dark can mean complete, disabled or no source. [Kingbright package drawing](https://www.kingbright.com/attachments/file/psearch/000/00/00/KPA-3010SECK%28Ver.19A%29.pdf) · [TI charge status](https://www.ti.com/lit/ds/symlink/bq25798.pdf#page=48)

## Headset detection

J8 is G-Switch PJ-393-8P (C5155561), with CTIA pins 1=MIC_BIAS, 2=GND, 3=HP_R, 4=HP_L. The normally closed 2–6 pair grounds JACK_SENSE when empty. R39 pulls it to 3.3 V when the plug opens the pair. The pin-compatible TI SN74LVC1G14DBVR (C7835) replaces U19 and inverts JACK_SENSE for AMP_CTRL. Both parts remain DNP HOLD until continuity on an actual CTIA plug and amplifier muting are verified. Check the revised port and battery positions in the shell. [Main study](Headset-main.kicad_sch) · [Panel study](Headset-panel.kicad_sch) · [Generator](headset.py)

[![Downward assembly sequence](concept.svg)](concept.svg)

## Centered vertical connection

Drill and pad dimensions come from Harwin [M50-3151542 vertical SMT socket](https://content.harwin.com/asset/b3d47fd5-cb4d-4d9d-8bd3-531165998ec6/DRG-00646-Technical-Drawing-Datasheet-M50-315-pdf) and [M50-3901542 right-angle plug](https://content.harwin.com/asset/9ca0c90c-f09c-4591-a811-e21d17ecd2db/DRG-00663-Technical-Drawing-Datasheet-M50-390-pdf). Two of each, 2 × 15 at 1.27 mm. Both socket centers are assembly X0 Y43.5, KiCad X140 Y76.5. Main faces up and daughter faces down. The panel has a 6 mm slot and two 2 mm bridges. Define cutting method, fixture, corner radii and edge finish with the assembler. Separate before fitting headers to avoid stressing joints.

1. With shell open and face and shell screws absent, lower JR2 into main J21. The card component side faces negative assembly Y. The panel top edge becomes the upper edge.
2. Support the card in a fixture. Lower daughter J21 onto JR1. Keep both interfaces engaged while the daughter seats on the supports. Install fasteners afterward. Avoid lateral insertion and structural loading of connectors.
3. Mark the negative-X end and provide physical anti-reversal keying before release. The connectors are unshrouded. Allow up to 1.5 N insertion per contact, or 45 N for 30. Check the fixture and solder loads.

[![Nominal card and assembled section](riser.svg)](riser.svg)

### Fastener determines the gap

[geometry.py](geometry.py) starts with M3×25 under the head, 4 mm assumed engagement, zero extra allowance and two 1.6 mm finished boards. Subtract boards, allowance and engagement to obtain **17.8 mm**. Positive allowance consumes length. Measure the insert, boss, washer, recess, screw tolerance and bottoming before freezing. The old assembly origin only registers imported geometry.

Subtract two sets of 2.20 mm socket, 0.65 mm free space and 1.50 mm shoulder-to-edge distance. The resulting **24 × 9.10 mm** card carries four rows of Ø0.65 finished holes. Inner rows are 2.56 mm apart. The 24 mm width leaves 0.5 mm per side in the nominal cell corridor before tab residue. Each header has 3.8 mm posts. Centered engagement is 3.15 mm per socket, 0.95 mm into the board. Provide Ø0.71 through clearance at all 30 positions and keep both outer faces clear. With one shoulder seated, a 4.05 mm pin and a 1.95 mm socket can project 0.50 mm beyond a 1.6 mm PCB.

The free space is shared. Socket height and header bend each vary ±0.25 mm per end. Together these can consume 1.0 of the 1.30 mm total float before board and fastener tolerances. At the loose extreme all 2.30 mm could collect at one end, leaving 1.25 mm on a minimum 3.55 mm post versus a nominal 1.20 mm contact point. Specify centering or retention and confirm contact wipe, alignment and vibration.

### Fit results and limits

[sweep.py](sweep.py) uses the A15 assembly and independent face export. Removing 126 obsolete IDC solids leaves 237 face solids. All six swept-box checks for card, tails, sockets and pin exits returned zero intersections. The initial minimum bare cell to daughter substrate distance was 1.047 mm. Shortening both shelves and the encoder pillar through their midsections and shifting the four face fasteners cleared 38 seat intersections. The 12 remaining approach candidates are face and shell fastening hardware omitted during insertion.

Use [assemble.py](assemble.py) and [CAD status](cad-status.md) for A16 geometry and model provenance. Legacy support references and 1.51 mm exported substrates require reconciliation with finished dimensions. Check actual insert, cell and component extremes, shell, antenna keepout, fasteners and assembly forces.

### KiCad 9 checks

| Study | DRC results | Unconnected |
|---|---|---:|
| Main | 30 socket hole clearance errors, 8 hole spacing warnings, 11 inherited copper clearances, 93 library warnings | 439 |
| Daughter and card | 30 socket hole clearance errors, 8 hole spacing warnings, 55 library warnings | 408 |

The card has its own JR_ nets. All four 30-position patterns match the [logical map](../openshd-A15/stack.csv) after folding the headers. Physical continuity, polarity, voltage drop and simultaneous load remain open. The legacy MCLK_TBD junction contact remains undriven. Each contact is rated 1 A. Three parallel 5 V contacts leave no derating at 3 A even with perfect sharing.

### JLCPCB drill review

[JLCPCB rigid board capabilities](https://jlcpcb.com/capabilities/pcb-capabilities) list 0.50 mm minimum NPTH, 0.45 mm pad-hole spacing and 0.20 mm NPTH-to-track clearance. They do not separately guarantee mixed locator and pin NPTHs or NPTH-to-SMT-pad clearance. Treat these spacing rules as conservative screens pending written DFM confirmation.

| Feature | Measured | Result |
|---|---:|---|
| JR1 and JR2 Ø0.65 PTH on 1.27 pitch | 0.620 mm web | Nominal spacing passes |
| J21 Ø0.71 and Ø0.75 NPTH | 0.560 mm pin-to-pin web | Diameter and regular pitch pass |
| J21 locator to nearest pin | 0.168 mm web | Below spacing screen and 0.2495 mm KiCad rule |
| J21 pin bore to SMT copper | 0.110 mm | Below clearance screen and 0.250 mm KiCad rule |

Harwin specifies Ø0.65 ±0.05 mm for the header. Standard JLC through-hole tolerance +0.13/−0.08 mm does not guarantee this. JLC lists a special ±0.05 mm press-fit process under specific conditions. Confirm applicability to soldered holes and socket registration. Do not waive socket DRC, clip pegs or shrink bores. Obtain DFM approval or change socket and re-evaluate the stack.

## Power

[Editable KiCad sheet](Power.kicad_sch) · [PDF](Power.pdf) · [Generator](power.py) · [Input network](usb_input.py)

[HUSB238](https://cdn-learn.adafruit.com/assets/assets/000/125/150/original/husb238_datasheet_full.pdf) requests 9 V and 3 A independently of the [BQ25798](https://www.ti.com/lit/ds/symlink/bq25798.pdf). U20 preserves the inherited U16 expansion inverter reference. U4 PROG 6.04 kΩ selects 2S at 1.5 MHz. SYS feeds BUCK_IN, C14 and U5.3. SW4 drives U5.2 low or to BUCK_IN with a pulldown. Check terminal orientation, EN rating and the [A15 regulator values](../openshd-A15/electrical.md). The legacy charger, placeholder protection and external CC pull-downs were removed. Complete the protected pack interface before any power-up.

U21 [TPS259470ARPWR](https://www.ti.com/lit/ds/symlink/tps25947.pdf) replaces X2. U20 runs directly from the port. Its optional GATE is open because it can assert at power-on. U21 controls inrush with C201, blocks reverse current and limits sustained overload independently of U4 registers. ITIMER is open for fastest response. FLT and AUXOFF are unused. The RPW0010A footprint uses split L lands. Check stencil, thermal layout and package orientation.

**Supported source assumption.** Use only a compliant PD source with a 9 V / 3 A fixed PDO and confirmed U20 factory options. Per HUSB238 RDO determination, current is the lower of the factory setting and resistor request. With the documented default 3.25 A ceiling and 3 A strap, a qualifying PDO must offer 3 A. A voltage reading alone cannot prove this. Confirm the actual factory ceiling and RDO with a protocol analyzer before lifting HOLD. A lower factory setting, unexpected PDO, non-PD high-voltage adapter or residual high VBUS across reset can defeat this assumption. No independent contract-valid signal exists. Do not rely on U21 as a PD decoder. Resolve the [USB Comm declaration](https://en.hynetek.com/2421.html) for _002DD.

| State | Switch off | Switch on |
|---|---|---|
| Battery alone | Buck disabled, measure leakage | Pack supplies load |
| Attach, weak or strong 5 V, fallback to 5 V | U21 off, no charging | Pack supplies load if available |
| Qualified 9 V | U21 feeds U4, charging subject to TS and charge state | SYS supplied first, remaining input available for charge. Pack can supplement peaks |
| Reset or reconnect | U21 opens when voltage falls below UVLO. Verify discharge timing | Verify pack takeover |
| Overvoltage | OVLO isolates input above threshold | Pack supplies load if available |

[Calculated limits](check_input.py) use ±0.1% resistors, threshold extremes and ±100 nA comparator leakage. UVLO rises at 7.813–8.116 V and falls at 7.105–7.406 V. OVLO rises at 10.856–11.280 V and recovers at 9.873–10.294 V. These are static thresholds. The eFuse 1.65 kΩ setting has a 1.8–2.2 A datasheet band at the specified test point. Include resistor tolerance, temperature, input capacitor current and finite response in validation.

R113/R114 bias ILIM_HIZ from REGN independently of the ESP32. At 5 V REGN the calculated ceiling is 1.21 A. Sweeping 4.6–5.2 V and ±1.5 µA leakage gives 1.000–1.324 A before regulation error. This sensitivity sweep does not guarantee performance at 9 V. Keep EN_EXTILIM enabled. A lower detected source limit can reduce charge rate. U4 CE is low. TI's 2S reset settings are 8.4 V and 1 A battery charge current. SW4 controls only the buck. Verify startup, D+/D− detection, watchdog, TS, protection, balancing, cell ratings, thermal behavior and termination before use. The intended cold-start path requires no firmware. All X interfaces are DNP logical boundaries.

U25 TMUX1511PWR connects U4 at 0x6B to SDA GPIO5 and SCL GPIO6. Switched 3.3 V powers the switch and enables its two channels. The existing host-side I²C pull-ups serve both segments while the switch is on. Verify off-state leakage with USB-C connected and SW4 off, check both rails during switching, and measure I²C rise times with the Flipper attached. U4 INT stays open. The firmware checks pack voltage with the ADC in one-shot mode. [TI switch datasheet](https://www.ti.com/lit/ds/symlink/tmux1511.pdf) · [TI charger datasheet](https://www.ti.com/lit/ds/symlink/bq25798.pdf)

ERC reports nine open pins, one undriven SCL input, 55 symbol library and three footprint link warnings. U4 STAT, D+/D−, QON and INT plus U20 D+/D− and SDA/SCL need disposition. Embedded study symbols use simplified pin types. All 134 connected physical power endpoints match the exported netlist. No hardware tests performed.

## Reproduce

Run from this directory with Python 3 and KiCad 9 on PATH. Use FreeCAD Python for the assembly checks.

```bash
python boards.py
python power.py
kicad-cli sch export netlist Power.kicad_sch -o Power.net
python verify_power_placement.py
python check_input.py
kicad-cli sch export pdf Power.kicad_sch -o Power.pdf
kicad-cli sch erc Power.kicad_sch -o Power.rpt
kicad-cli pcb drc main-fit.kicad_pcb -o main.rpt
kicad-cli pcb drc panel-fit.kicad_pcb -o panel.rpt
python study.py
"/c/Program Files/FreeCAD 1.1/bin/python.exe" sweep.py
proj=$(pwd -W)
kicad-cli pcb export step --force --subst-models --define-var "KIPRJMOD=$proj" -o build/A16-main.step main-fit.kicad_pcb
kicad-cli pcb export step --force --subst-models --define-var "KIPRJMOD=$proj" -o build/A16-panel.step panel-fit.kicad_pcb
"/c/Program Files/FreeCAD 1.1/bin/python.exe" assemble.py
```
