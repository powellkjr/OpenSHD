# Enclosure and mechanical design

[A16 fit study](../hardware/kicad/openshd-A16/README.md) derives a trial 17.8 mm gap from M3×25 with 4 mm assumed engagement. Lower the junction card into the main socket, then lower the daughterboard. Confirm the insert and tolerance stack before fixing the card height.

A16 moves J8 left by 0.28 mm and inward by 0.45 mm, SW4 left by 0.25 mm, and both B-cell contacts right by 0.35 mm. The resulting nominal CAD clearances between J8 and SW4 and BT4 are 1.095 mm and 0.682 mm, respectively. The local KiCad copper, edge and courtyard checks pass. Update the enclosure plug and switch openings to the new positions and check cell spring travel and tolerances. [Folded A16 CAD study](../hardware/kicad/openshd-A16/cad-status.md)

A15 uses a 158 × 65.6 mm main PCB with 3 mm below it, a daughterboard 19.505 mm above it, and two removable 18650s with a 25 mm gap. Retain the ESP32 orientation and antenna keepout, the 46-LED ring, the Ø5 encoder pillar through Ø5.5 clearance, the M3×4 PCB screws and the M3×45 exterior screws. The SW4 tip, USB-C and TRRS openings share Y111.674. Check plug access, gasket, cell removal and acoustics against the enclosure. [A15 stack](../hardware/kicad/openshd-A15/stack.md)

The two keyed J21 headers use a 30-position 1.27 mm ribbon. The cable and mating geometry remain provisional pending physical fit, bend, strain relief and insertion checks. [Pin map](../hardware/kicad/openshd-A15/stack.csv) · [Fit measurements](../hardware/kicad/openshd-A15/idc-fit.md)

The editable Fusion testRig and local STEP provide enclosure and bench fit references. Their control carrier and battery details predate A15. [Fusion archive](<testRig - OpenSHD Parametric Mockup.f3d>) · [Local STEP](<OpenSHD - Mockup Fit Geometry.step>)
