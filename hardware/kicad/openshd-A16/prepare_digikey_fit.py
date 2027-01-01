"""Orient DigiKey model feet to the A16 footprint XY plane."""
from pathlib import Path
import json

import FreeCAD as App
import Part

root = Path(__file__).resolve().parent
source = root / 'build/digikey-cad'
pads = json.loads((source / 'alignment-pads.json').read_text())
parts = [
    ('AO3400A', 'C20917', 'Q1', (0, 0, 1), -90),
    ('AO4406A', 'C3279852', 'Q3', (1, 0, 0), 90),
    ('LMV339IDR', 'C7978', 'U6', (0, 0, 1), 0),
    ('PESD3V3L1BA-115', 'C51450', 'D13', (0, 0, 1), 0),
    ('TCA9534PWR', 'C783615', 'U22', (0, 0, 1), 0),
    ('TMUX1511PWR', 'C2866750', 'U25', (0, 0, 1), 0),
    ('SN74LVC1G14DBVR', 'C7835', 'U19', (1, 0, 0), 90),
]
for name, code, ref, axis, degrees in parts:
    model = Part.read(str(source / (name + '.step')))
    model.rotate(App.Vector(), App.Vector(*axis), degrees)
    model.translate(App.Vector(0, 0, -model.BoundBox.ZMin))
    contact_plane = Part.makePlane(30, 30, App.Vector(-15, -15, .025))
    contacts = model.section(contact_plane)
    section_points = [point for edge in contacts.Edges for point in edge.discretize(Number=9)]
    for pin, x, y, width, height in pads[ref]:
        flat_contact = any(
            face.BoundBox.ZMax < .012
            and abs(face.CenterOfMass.x - x) < width / 2
            and abs(face.CenterOfMass.y - y) < height / 2
            for face in model.Faces)
        edge_contact = any(abs(point.x - x) < width / 2 and abs(point.y - y) < height / 2
                           for point in section_points)
        assert flat_contact or edge_contact, (name, pin)
    out = root / 'models' / f'{code}-DigiKey-fit.step'
    model.exportStep(str(out))
    reopened = Part.read(str(out))
    assert reopened.isValid() and len(reopened.Faces) == len(model.Faces)
    print(f'{ref} {name}: {len(pads[ref])} pad contact checks passed')
