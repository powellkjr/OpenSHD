# A15 · NOT FOR FABRICATION

Unrouted study. A14 remains unchanged. [Drawings](A15-dimensions.pdf) · [Assembly](build/A15-assembly.step) · [Quote files](quote-only/) · [Pin matrix](stack.csv) · [Power](electrical.md) · [Peripherals](peripherals.md)

SW4 is now on top. Its tip, USB and TRRS end flush at Y111.674. Preserve this plane next revision. Check the recess, gasket and plug access against an updated shell. A14 cell axes and 25 gap, ESP orientation, 3 floor gap, 46 LEDs and NFC reserve remain. A Ø5 pillar passes through Ø5.5 at the encoder. M3×4 screws and shelf supports remain independent of the cable.

## J21 replaces FW/FLE

[Hong Cheng drawing](https://datasheet.lcsc.com/datasheet/pdf/6834aa30dc3343afb0d4ae1ce4aca46c.pdf) and [XFCN cable](https://datasheet.lcsc.com/datasheet/pdf/888c5af318491e5680180583fdf877fb.pdf). Two C56143526 SMT headers. P1 daughter underside Y43, P2 main top Y52. Pin 1 negative X. Verify all 30 straight-through connections and keys before power. 29 adds SYS_5V and 30 GND. Housing 25.35 ±0.30 fits curved cell flanks nominally. At maximum header height 5.4 and nominal cells about 27.16 is available near the main, 0.75 per side at maximum width. Unknown cell and assembly tolerances. No clearance for passing the housing through the waist. Pre-mate before cells. The daughter underside plane is 0.455 mm above the cell crowns. The nearest modeled PCB edge is 2.422 mm from either cell. See [J21 fit measurements](idc-fit.md). Motor shifted to Y62. Check weight sweep and cable clips.

No supplier model returned for IDC halves. Header drawing model and 23 mm plug proxies, 100 ±5 ribbon, R4.5 bend assumed. Validate plug dimensions, insertion stroke, insulation, strain relief, length variation and lid. Targeted STEP checks include internal pin/plastic and jack model overlaps. No full tolerance or RF approval.

Three 1 A feeds and eight returns. LED white test 1.656 A plus assumed 1 W at 85% efficiency adds 0.235 A, 1.891 A before other loads. Equal share 0.63 A per feed. Assuming 0.10 m at 0.35 ohm/m and 20 milliohm per end gives 65 mV drop with eight equal returns. Cable specification of 3 ohms max requires clarification. No cable current rating established. Verify surge, hardware limiting, thermal rise, return sharing, backfeed and 2S protection. BUCK_IN undriven. Do not power.

Full quote includes 26 DNP HOLD and SW4 HOLD. Use one main variant and one daughter. Optional Flipper includes ExpansionPower. Candidate comparison in decisions.csv. Retained sockets, jack, motor, microphone and speaker pending compatibility. J1/J3 C22160621 and J8 C4992439 are lookup candidates. Recheck V3 warning codes C14663 C1713 C15849 C2836319 C25804. Old five-unit estimate 161.1877 is incomplete and inapplicable. Require fresh allocation. Main 292 and daughter 369 unconnected items. ERC 63+8 errors and five warnings. Zero geometric and parity errors. No release.
