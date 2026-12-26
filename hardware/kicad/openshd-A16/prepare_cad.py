"""Normalize received STEP geometry for the A16 fit footprints (FreeCAD Python)."""
from pathlib import Path
import FreeCAD as App
import Import
import Part

root = Path(__file__).resolve().parent
manual = root.parents[2] / 'cad-multisource/manual'
models = root / 'models'
models.mkdir(exist_ok=True)


def transform(shape, rows):
    matrix = App.Matrix()
    for i, row in enumerate(rows, 1):
        for j, value in enumerate(row, 1):
            setattr(matrix, f'A{i}{j}', value)
    result = shape.copy()
    result.transformShape(matrix)
    return result


def save(shape, filename, count):
    assert shape.isValid() and len(shape.Solids) == count
    path = models / filename
    shape.exportStep(str(path))
    assert Part.read(str(path)).isValid()
    print(filename, len(shape.Solids), shape.BoundBox)


socket = Part.read(str(manual / 'MPN-M50-3151542.step'))
# Raw X runs along the contacts, raw Y rises from the board towards mating,
# and raw Z runs across the socket. Seat at raw Y=-2.20 (pegs extend below).
socket = transform(socket, ((1, 0, 0, -8.89), (0, 0, -1, 0), (0, 1, 0, 2.2)))
save(socket, 'M50-3151542.step', 31)

plug = Part.read(str(manual / 'MPN-M50-3901542.step'))
# On JR1, the body extends towards the panel top and the tails enter the card.
# Slice of the supplied solid at raw X=2.01 finds tail rows at raw Z=-2.50/-3.77.
# In the footprint frame these become Y=-2.00/-3.27; board seat is raw X=1.70.
plug = transform(plug, ((0, -1, 0, -8.89), (0, 0, 1, .5), (-1, 0, 0, 1.7)))
save(plug, 'M50-3901542.step', 31)

doc = App.newDocument('VibroSource')
Import.insert(str(root / 'build/MikroE-Vibro-Motor-2.step'), doc.Name)
doc.recompute()
motor = doc.getObject('M1').Shape
assert len(motor.Solids) == 11  # only the M1 component, excluding the carrier PCB
# The two J leads have raw X centres 10.08/12.78 and raw Y centre 22.868.
# Rotate them toward the footprint's positive X side and centre across its pads.
motor = transform(motor, ((0, -1, 0, 27.168), (1, 0, 0, -11.43), (0, 0, 1, 0)))
save(motor, 'VZ43FC1B5640007L-MikroE.step', 11)

jack = Part.read(str(manual / 'C5155561.step'))
# Raw X runs from the mouth towards the rear, raw Y across the contacts.
# Keep the original J8 mouth at model Y=8, with the housing seated at Z=0.
jack = transform(jack, ((0, 1, 0, 0), (-1, 0, 0, .15), (0, 0, 1, 0)))
save(jack, 'PJ-393-8P.step', 19)

# The inherited module has an invalid aggregate but all 553 solids are valid.
# Preserve its dimensions and seating while dropping non-solid import geometry.
carrier = Part.read(str(root.parent / 'openshd-A15/models/DualUSB44.step'))
save(Part.makeCompound(carrier.Solids), 'DualUSB44-solids.step', 553)

# HUSB raw terminals run on the Y edges, and its pin-one dot is at raw
# negative X/negative Y. Rotate them to the footprint's X-edge terminal rows.
pd = Part.read(str(manual.parent / 'C7471904.step'))
pd.rotate(App.Vector(), App.Vector(0,0,1), -90)
save(pd, 'HUSB238_002DD-oriented.step', 1)
