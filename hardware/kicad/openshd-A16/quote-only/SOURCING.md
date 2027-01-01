# A16 sourcing and capability review

Checked 2026-12-30. [Five-set LCSC snapshot](sourcing-audit.csv) is grouped by exact MPN and catalog code. The Python audit queried 67 distinct LCSC codes. It found 53 exact-match groups with immediate stock and pricing, seven without enough immediate stock, five without a product result, and two inherited candidates whose MPNs are still unverified. Four more exact MPN groups are sourced separately, and 92 placed references still lack an exact MPN. HOLD and candidate entries remain visible.

The CSV uses public USD tiers at the needed quantity or published minimum. It does not include order increments absent from the API, taxes, tariffs, shipping, feeder fees, assembly, or customer consigned/preordered parts. Confirm those in a JLCPCB quote before ordering. LCSC retail stock is a fallback and must be checked separately from the JLCPCB assembly warehouse.

## Routing and cost decisions

| Item | Verified evidence | Action |
| --- | --- | --- |
| U4, U20, U21 | LCSC snapshot has 10,930 BQ25798RQMR at $2.8509, 15,638 HUSB238_002DD at $0.5898, and 10,302 TPS259470ARPWR at $1.3855. | Keep the exact parts. Verify JLCPCB lane and PD/charger startup as planned. |
| U9 PN7160 | 1,234 at $3.7472 through LCSC. DigiKey snapshot $9.09 with stock. | Keep the footprint if NFC is a requirement. Confirm the assembly source, then close the coil, matching, and NCI firmware. [DigiKey](https://www.digikey.com/en/products/detail/nxp-usa-inc/PN7160A1HN-C100E/15650151) |
| J1/J3 Samtec | Zero LCSC immediate stock. Samtec shows $4.373 each at one and zero distributor stock in the reviewed listing. Two per set. | Obtain a committed exact-part source or qualify a socket with the same stack height, plating and geometry before freezing placement. [Samtec](https://www.samtec.com/products/slw-122-01-l-s) |
| Main/panel J21 and riser JR1/JR2 | DigiKey snapshots $7.31 per socket and $3.86 per right-angle plug, both stocked. Two of each, about $22 per set at single-unit prices. | Main known cost driver. Exact Harwin CAD is already cached. Close drill/land DFM before routing and get a discounted quote or qualify a lower-cost stack if needed. [Socket](https://www.digikey.com/en/products/detail/harwin-inc/M50-3151542/2762128) · [Plug](https://www.digikey.com/en/products/detail/harwin-inc/M50-3901542/2762127) |
| J4 Hirose | Zero in the live LCSC snapshot. Same MPN has distributor stock. | Keep the footprint if preordering/consignment is available. Official Hirose CAD is now installed. [Mouser](https://www.mouser.com/en/ProductDetail/Hirose-Connector/DM3AT-SF-PEJM5?qs=LZSZKJVF%252B2WTDKp%252BR7IYAQ%3D%3D) |
| U5, U24, SW2/SW3 | Zero LCSC immediate stock; exact AP63301WU-7, TLV76033DBZR and C&K PTS647SM38SMTR2 LFS found at DigiKey. | Confirm consignment or qualify substitutes before changing the footprints. [U5](https://www.digikey.com/en/products/detail/diodes-incorporated/AP63301WU-7/10491607) · [U24](https://www.digikey.com/en/products/detail/texas-instruments/TLV76033DBZR/7402851) · [Switch](https://www.digikey.com/en/products/detail/c-k/PTS647SM38SMTR2-LFS/9649861) |
| C15849 and C23182 | Zero LCSC immediate stock in this snapshot. Site and warehouse views can disagree. | Check the JLCPCB assembly warehouse. If needed, qualify 0603 replacements against voltage, effective capacitance, dielectric and resistor power/tolerance. |
| U26/U27 thermal interlock | Stocked at DigiKey, about $3.38–$3.59 for TLV1704AIPWR and $0.54 for TLV809EA43DBZR at one. | Current circuit uses the exact stocked TI orderables. If assembly pricing makes it unattractive, compare against a correctly scaled LM393 circuit and keep the same independent startup inhibit. [Comparator](https://www.digikey.com/en/products/detail/texas-instruments/TLV1704AIPWR/5012683) · [Supervisor](https://www.digikey.com/en/products/detail/texas-instruments/TLV809EA43DBZR/11310647) |
| LS1 speaker | JLCPCB listing shows zero. Same Sky exact CMS-131304-SMT-TR is stocked at DigiKey at $3.44 in the checked snapshot. | Quote preorder/consignment and get Same Sky CAD from its manufacturer portal. Do not use JLCPCB's nominal estimate as a purchasable unit price. [JLCPCB](https://jlcpcb.com/partdetail/JLCPCBAssembly-CMS_131304_SMTTR/C9900205221) · [DigiKey](https://www.digikey.com/en/products/detail/same-sky-formerly-cui-devices/CMS-131304-SMT-TR/22521379) · [Manufacturer CAD](https://www.sameskydevices.com/product/resource/3dmodel/cms-131304-smt-tr) |
| Motor and WAGO candidates | LEADER listed by JLCPCB at $0.674 for one with 200 stock in the reviewed listing. WAGO was $1.65 and stocked through DigiKey. | Confirm the actual assembly lane and approved lead attachment. Keep both on HOLD while the mounting and terminal lands are still concepts. [Motor](https://jlcpcb.com/partdetail/LEADER-LCM1030A3097F/C2839832) · [WAGO](https://www.digikey.com/en/products/detail/wago-corporation/2059-322-998-403/15601657) |
| L101 and protected 2S pack | No selected orderable part or quote. | Select the charger inductor against the 1.5 MHz mode, saturation and temperature limits, and validate the 2S protector and exact cell charge envelope before routing this power stage. |

## CAD provenance

The offline retrieval script checked 69 catalogued targets. It produced 58 valid cached STEP candidates, seven generic KiCad packages, and four without STEP or generic packages. The STEP count includes third-party artwork. The missing set is the Samtec socket, D14 LED, the future 10 mm motor, and WAGO. U26/U27 have standard package models from the board footprints and no LCSC code. Keep D14's drawing-based envelope and the motor prototype overlay separate from exact CAD. J4 now uses the official Hirose STEP, registered to the current pads, and both Harwin junction parts use manufacturer models.

## Capability gaps and low-cost additions

- Finish NFC read/write, including the loop, matching and ferrite in the real enclosure, plus the PN7160 NCI driver. The unused field-wake feature is outside the current plan.
- Validate actual 2S charging and protection, including cell selection, autonomous cutoff, PD source qualification and pack balancing/protection. The design currently assumes a compliant 9 V PD source. Ordinary 5 V charging is now an A16 requirement. The existing eFuse still blocks it pending source-budget and input-path redesign.
- Finish physical bring-up for the mic/speaker path, haptics, Flipper control and U8 compass. Check compass bias with the motor and speaker active. The moved microSD connector still needs an insertion/ejection check.
- Lowest-cost addition is a firmware service screen or log reporting charger status, pack voltage and charger/ESP32 die temperatures using hardware already present. For a small PCB-only addition, expose NTC1, NTC2, CHG_OK and CE as compact labeled probe pads, placed clear of keepouts. That makes either cell's cutoff and off-state startup measurable. An optional isolated charge-inhibit flag to a spare U22 input is a later option if runtime fault reporting is needed.

## Reproduce

```bash
python tools/cad/fetch_openshd_cad_v4.py --revision A16 --offline
python tools/cad/audit_a16_sourcing.py --refresh --lot 5 \
  --snapshot mechanical/fusion/a16_v03/input/placement-review/lcsc-stock-snapshot.json \
  --output hardware/kicad/openshd-A16/quote-only/sourcing-audit.csv
```

An L101 fit candidate is [Coilcraft XGL4020-102MEC](https://www.coilcraft.com/en-us/products/power/shielded-inductors/molded-inductor/xgl/xgl4020/xgl4020-102/), 1 µH, 4 × 4 × 2.1 mm maximum seated height, with 6.3 A saturation at 20% inductance loss and 12 A RMS at 40 °C rise per Coilcraft. JLCPCB lists [C5357696](https://jlcpcb.com/partdetail/Coilcraft-XGL4020102MEC/C5357696). Check land pattern, bottom clearance and peak current after the 5 V/9 V source policy is set before assigning it.
