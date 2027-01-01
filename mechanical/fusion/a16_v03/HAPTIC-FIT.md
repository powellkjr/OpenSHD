# A16 haptic chassis fit

The current fit uses the 10 × 3 mm LEADER LCM1030A3097F under the
PCB and the WAGO 2059-322/998-403 above it. In registered chassis
coordinates the motor center is (1.00, 138.60) mm and the H8/H9 receiver
centers are (−4.50, 131.55) and (6.50, 131.55) mm. Each receiver has a
Ø7 mm body and Ø4 mm heat-set pilot. H1 and the cell seats keep their
existing registrations.

The motor pocket is Ø10.4 mm. The two receivers have about 0.24 mm
nominal clearance to the pocket and 0.25 mm to the adhesive outlet model.
The grouped PCB export omits wire solids. The existing PCB slot and
outlet relief are retained. Verify installed wire bend, strain relief,
and terminal grip with the relocated WAGO.

The [chassis script](haptic_chassis.py) takes the registered local
thermal-fit chassis STEP as input and writes separate STEP and STL fit
outputs. The native Fusion model still needs the corresponding relief
and boss changes. The [A16 placement handoff](../../../hardware/kicad/openshd-A16/ROUTING-HANDOFF.md)
records the PCB axes and the current check results.
