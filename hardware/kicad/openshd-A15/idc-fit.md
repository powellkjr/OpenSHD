# A15 J21 nominal fit

**HOLD.** These measurements apply to the [assembly STEP](build/A15-assembly.step) with 23 mm proxy plugs and nominal cell envelopes. They cover selected static distances only.

| Modeled pair | Minimum gap (mm) |
| --- | ---: |
| Main header housing to either cell | 0.896 |
| Daughter header housing to either cell | 0.861 |
| Main plug to either cell | 1.031 |
| Daughter plug to either cell | 1.024 |
| Ribbon to either cell | 2.975 |
| Plug to plug | 3.354 |
| Ribbon to static M1 region | 2.455 |
| Daughter PCB to either cell | 2.422 |

The 0.455 mm figure compares the board underside at Z21.100 with the cell crowns at Z20.645. The tongue stops at X±15.300, inboard of the crowns at X±21.800. At Y37.700 the closest points are on the board edge and the curved cell flank at X±16.643, Z19.084. Extending the board over the crowns would consume this extra clearance.

The ribbon volume divided by its 19.05 × 0.70 mm section gives 99.997 mm. If both straight legs share the length change equally and the bend retains its shape, the far edge moves from Y95.421 to Y100.421 across the 95–105 mm range. This estimate assumes the specified length is free ribbon between exits. Check the supplier measurement datum, actual backshell and strain relief, insertion path, motor sweep and shell before accepting the fit. The centered 23 mm plug has only 1 mm per side through the 25 mm waist. The 25.35 mm header cannot pass through that waist.

## Reproduce

Run [check_idc.py](check_idc.py) from this directory with FreeCAD 1.1 Python against the current export.

```bash
"/c/Program Files/FreeCAD 1.1/bin/python.exe" check_idc.py
```

The script selects solids by A15 dimensions and position. Recheck selectors after geometry changes. Zero distance can indicate contact or overlap. Electrical continuity, load capacity and tolerances remain open.
