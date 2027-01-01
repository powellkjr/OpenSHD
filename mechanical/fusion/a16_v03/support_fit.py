"""Check the A16 chassis support blocks against the raised Hosyond fit."""
from pathlib import Path

import FreeCAD as App
import Import
import Part

here = Path(__file__).resolve().parent
a16 = here.parents[2] / 'hardware/kicad/openshd-A16'
output = a16 / 'build'
front, rear = sorted(
    Part.read(str(here / 'input/thermal-fit/fit-Regenerated_Print_Blocks.step')).Solids,
    key=lambda shape: shape.BoundBox.YMin,
)
for support in (front, rear):
    support.translate(App.Vector(140, -168.55, -6))

host = Part.read(str(a16 / 'models/DualUSB44-solids.step'))
host.translate(App.Vector(3.7, -17.355, 11.64))
host.rotate(App.Vector(), App.Vector(0, 0, 1), 90)
host.translate(App.Vector(116.6, -115.75, 1.595 + .43))


def overlaps(block):
    bounds = block.BoundBox
    hits = []
    for component in host.Solids:
        if bounds.intersect(component.BoundBox):
            common = block.common(component)
            if common.Volume > .001:
                hits.extend(common.Solids)
    return hits


assert not overlaps(front)
collisions = Part.makeCompound(overlaps(rear))
assert collisions.Volume > .001
bounds = collisions.BoundBox
margin = .25
relief = Part.makeBox(bounds.XLength + 2 * margin, bounds.YLength + 2 * margin,
                      bounds.ZLength + 2 * margin,
                      App.Vector(bounds.XMin - margin, bounds.YMin - margin, bounds.ZMin - margin))
candidate = rear.cut(relief).removeSplitter()
assert candidate.isValid() and len(candidate.Solids) == 1
assert not overlaps(candidate)
# Preserve a 0.70 mm exclusion band around each 3.40 mm bore
# and keep the relief clear of the outer side docks.
for x in (118, 162):
    passage = Part.makeCylinder(2.4, 20, App.Vector(x, -87.35, 1))
    assert relief.common(passage).Volume < .001
assert relief.BoundBox.XMin > 106.75 and relief.BoundBox.XMax < 173.25

doc = App.newDocument('A16Supports')
group = doc.addObject('App::Part', 'ChassisSupports')
group.Label = 'A16 chassis support fit'
for name, body in [('Front support block', front), ('Rear support - Hosyond relief candidate', candidate)]:
    item = doc.addObject('Part::Feature', 'Support')
    item.Label = name
    item.Shape = body
    group.addObject(item)
doc.recompute()
path = (output / 'A16-chassis-supports-fit.step').resolve()
Import.export([group], str(path))
result = Part.read(str(path))
assert result.isValid() and len(result.Solids) == 2
print(f'Original Hosyond overlap: {collisions.Volume:.4f} mm3')
print('Rear relief in KiCad STEP frame:', relief.BoundBox)
print('Rear support remains one solid and clears the modeled Hosyond.')
