# A15 replacement evidence against A14

Read-only check of A14 Power, NFC, Storage and faceplate Headset schematic labels, placed KiCad footprint pads and nets, supplier data and the handoff cad-new payloads. All original holds remain. No routing, purchasing, RF or production approval.

## Power U5, L2, R13 and R14 · HOLD

[Diodes AP63300/AP63301 DS42002 pp. 3, 6, 17, 20](https://s3.amazonaws.com/snapeda/datasheet/AP63300WU-7_Diodes_Incorporated.pdf) gives AP63301WU-7 in TSOT26. A14 U5 pins 1–6 on BUCK_FB, BUCK_EN, BUCK_IN, GND, BUCK_SW and BUCK_BST agree. Use the existing pin numbering. C2158003 EasyEDA pads are rotated 180° from the board, 0.95 mm pitch like A14 but 0.80 × 0.532 mm versus 1.325 × 0.60 mm. Validate paste and land geometry before release. PWM-only operation changes light-load efficiency and emission behavior. Test standby draw, reverse current, ripple, load steps and thermal rise with simultaneous loads.

**Critical open path.** BUCK_IN has only U5.3 and C14.1. No source drives it. BUCK_EN has U5.2 only, which permits automatic startup per the datasheet but leaves no switch-controlled shutdown. Table 1 for 5 V uses 10 µF input, 2 × 22 µF output, 100 nF bootstrap and 6.8 µH. A14 C14/C15+C16/C17/L2 have those nominal values. Check effective capacitance at bias. The recommended 47 pF feed-forward parallel to R13 is absent. Check stability and transient response.

[FOJAN C2974029](https://www.lcsc.com/product-detail/Chip-Resistor-Surface-Mount_FOJAN_C2974029.html) 158 kΩ, 75 V and [TyoHM C325686](https://jlcpcb.com/partdetail/TyoHM-RMC060330_1K1N/C325686) 30.1 kΩ, 50 V are both 0603 ±1%, 100 mW. A14 R13 goes SYS_5V to FB and R14 FB to ground. 0.800 × (1 + 158/30.1) = 4.999 V. Worst opposite 1% resistor corners with 0.792–0.808 V CCM reference give 4.867–5.135 V before temperature, feedback current and transients. Check load limits. R14 precision must be reassessed.

[Magnetsyc C41384282](https://www.lcsc.com/product-detail/C41384282.html) lists 6.8 µH, 5 A, 6 A saturation and 48 mΩ, 7 × 6.6 mm. The handoff pads measure 2.60 × 3.50 mm at X ±3.035 versus A14 1.50 × 2.40 mm at ±2.75. **Replace the proxy footprint** and check clearance over the 8.67 mm pad span. For assumed 8.4 V maximum input, 5 V output, 3 A, 450 kHz minimum and 5.44 µH (assumed −20%), ideal ripple is 0.827 A peak-to-peak and peak 3.41 A. Resistive loss at 48 mΩ is about 0.44 W. Listed saturation exceeds 4.9 A maximum high-side limit by 1.1 A nominally. Obtain guaranteed hot saturation and bias curves, fault overshoot, DCR tolerance and actual temperature rise. No fault signoff from the catalog alone.

## NFC clock C92/C93

[CCTC C5448886](https://jlcpcb.com/partdetail/CCTC-TCC0603COG120G500CT/C5448886) 0603 12 pF ±2% C0G 50 V fits the nominal 0603 requirement. C92 and C93 connect Y1 XTI and XTO respectively to ground. They load the oscillator. They do not tune the antenna. Series-equivalent 6 pF plus parasitics must suit Y1 and the reader. Check clock startup and accuracy.

## U19 · HOLD

[UMW SN74LVC1G17 pp. 1–3](https://www.umw-ic.com/static/pdf/1665cf75375b4edd6148a1288b6c2adf.pdf) and [C7394021](https://www.lcsc.com/product-detail/C7394021.html) support SOT-23-5, non-inverting Schmitt. A14 SOT-23-5 maps NC, JACK_SENSE, GND, AMP_CTRL, 3V3 in order. JACK_SENSE runs through J21.22 to J8.6 on A14. AMP_CTRL drives U6.1. Recheck the new jack contact and connector assignments, pull network, detect levels, local bypass and mute polarity before populating.

## J4

[JLC C114218](https://jlcpcb.com/partdetail/HRS_Hirose-DM3AT_SFPEJM5/C114218) and [Hirose drawing](https://www.hirose.com/en/product/p/CL0609-0031-0-00) support retaining the existing DM3AT-SF-PEJM5 KiCad footprint subject to confirming unsuffixed ordering/process differences from (11). 1.10 mm signal pitch. By handoff pad geometry, EasyEDA 1–9 map to KiCad 1–9, EasyEDA 11 to KiCad 10 (detect A), EasyEDA 10/12/13/14 to KiCad 11 (ground shields). **Do not import pad numbers unchanged.** A14 detect pins 9/10 intentionally unconnected. Pads 2/3/4/5/6/7 carry CS/MOSI/3V3/SCK/GND/MISO. A14 B.Cu shell extends to Z−1.765, leaving 1.24 mm to the nominal A14 floor. Card ejects toward −X to X−19.725 and requires underside access.
