from pathlib import Path

import FreeCAD as App
import MeshPart
import Part

from haptic_leads import lead_paths, sweep

root = Path(__file__).resolve().parent
source = root / "input/thermal-fit/fit-Main_chassis.step"
output = root / "print-set/main-chassis-haptic-tangent-fit"
board = root.parents[2] / "hardware/kicad/openshd-A16"
chassis = Part.read(str(source))


def cylinder(x, y, radius, bottom, top):
    return Part.makeCylinder(radius, top - bottom, App.Vector(x, y, bottom))


# Registered chassis coordinates. The PCB underside seats at Z=6.
# Leave any existing deeper relief intact under the motor.
motor_center = (1.0, 138.6)
original = chassis
chassis = chassis.cut(cylinder(*motor_center, 5.2, 2.55, 6.05))
bosses = ((-4.5, 131.55, 3.5), (6.5, 131.55, 3.5))
for x, y, radius in bosses:
    chassis = chassis.fuse(cylinder(x, y, radius, 2.85, 6.0))
    chassis = chassis.cut(cylinder(x, y, 2.0, 2.58, 6.05))
    chassis = chassis.cut(cylinder(x, y, 1.7, 2.42, 2.60))

paths = lead_paths()
insulated = [sweep(path, .30) for path in paths]

# Clear the maximum rigid adhesive footprint towards the wire slot.
# Preserve the pilot bores and the uninterrupted boss tops.
outlet_relief = Part.makeBox(3.90, 3.60, 2.95, App.Vector(-.95, 130.40, 2.30))
channels = [sweep(path, .43).common(Part.makeBox(
    6, 12, 2.1, App.Vector(-2, 125, 2.30))) for path in paths]
cutters = [outlet_relief, *channels]
for x, y, _ in bosses:
    guard = cylinder(x, y, 2.30, 2.42, 6)
    assert sum(cut.common(guard).Volume for cut in cutters) < .001
chassis = chassis.cut(cutters)
chassis = chassis.removeSplitter()
assert chassis.isValid() and len(chassis.Solids) == 1
assert chassis.common(cylinder(*motor_center, 5.0, 2.915, 5.915)).Volume < 0.001
assert chassis.common(cylinder(1, 128.1, 1.25, 3.01, 6)).Volume < 0.001

for x, y, radius in bosses:
    assert chassis.common(cylinder(x, y, 1.7, 2.42, 6.0)).Volume < 0.001
    shoulder = cylinder(x, y, radius - .01, 5.99, 6.0).cut(cylinder(x, y, 2.01, 5.98, 6.01))
    assert abs(chassis.common(shoulder).Volume - shoulder.Volume) < 0.001

# Preserve H1's original boss, seat and pilot.
h1 = cylinder(1, 147.4, 3.16, 2.4, 6.01)
assert abs(chassis.common(h1).Volume - original.common(h1).Volume) < 0.001
motor = Part.read(str(board / "models/LCM1030A3097F-installed-fit.step"))
motor.rotate(App.Vector(), App.Vector(1, 0, 0), 180)
motor.translate(App.Vector(*motor_center, 5.915))
assert sum(body.common(chassis).Volume for body in motor.Solids) < .001
assert all(body.isValid() and body.common(chassis).Volume < .001 for body in insulated)
assert insulated[0].common(insulated[1]).Volume < .001
chassis.exportStep(str(output.with_suffix(".step")))
mesh = MeshPart.meshFromShape(Shape=chassis, LinearDeflection=0.05,
                              AngularDeflection=0.15, Relative=False)
assert mesh.isSolid()
mesh.write(str(output.with_suffix(".stl")))
print(f"Valid chassis solid, {chassis.Volume:.2f} mm³, {mesh.CountFacets} triangles")
