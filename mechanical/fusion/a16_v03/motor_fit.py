"""Fit solids for LEADER LCM1030A3097F, drawing LEADER-3097, Rev 0, sheet 9."""
from pathlib import Path

import FreeCAD as App
import Part

here = Path(__file__).resolve().parent
out = here.parents[2] / 'hardware/kicad/openshd-A16/models'
vector = App.Vector
# The model attaches to B.Cu. Local +Z goes towards the chassis,
# and local +Y heads towards the PCB wire slot after KiCad's back-side flip.
# Foam is shown compressed by 0.085 mm in the nominal A16 pocket.
foam = .215
body = Part.makeCylinder(5, 3, vector(0, 0, foam))
foam_pad = Part.makeCylinder(4, foam).cut(Part.makeCylinder(1, foam))
tape = Part.makeCylinder(4.5, .15, vector(0, 0, foam + 3))
bottom = foam + 3 + .15
junction = Part.makeBox(3.5, 3.2, 2.5, vector(-1.75, 4.8, bottom - 2.5))
local_fit = Part.makeCompound([body, foam_pad, tape, junction])
local_fit.exportStep(str(out / 'LCM1030A3097F-installed-fit.step'))

# Drawing lead reference. Insulation diameter and pitch are estimated from
# the illustration. The straight leads document length before installation.
leads = []
for x in (-.7, .7):
    start = vector(x, 6.8, bottom - .35)
    leads.append(Part.makeCylinder(.30, 25.5, start, vector(0, 1, 0)))
    leads.append(Part.makeCylinder(.10, 1.5, start + vector(0, 25.5, 0), vector(0, 1, 0)))
bench_fit = Part.makeCompound([*local_fit.Solids, *leads])
assert local_fit.isValid() and bench_fit.isValid()
bench_fit.exportStep(str(out / 'LCM1030A3097F-straight-lead-fit.step'))
