"""Fold the actual KiCad STEP exports into the nominal A16 assembly.

Run with FreeCAD Python after exporting both fit PCBs from KiCad. Coordinates
remain in the KiCad STEP frame. The panel breakaway bridges are trimmed at the
two finished board edges before rotating the populated riser.
"""
from pathlib import Path
import FreeCAD as App
import Part
from geometry import GAP, HEIGHT, WIDTH, SOCKET, FLOAT, EDGE

root = Path(__file__).resolve().parent
build = root / 'build'
main = Part.read(str(build / 'A16-main.step'))
panel = Part.read(str(build / 'A16-panel.step'))
assert main.isValid() and panel.isValid()

# KiCad STEP measures the physical substrate at Z=0..1.51 mm and seats F/B
# component models at +1.595 and -0.085 mm respectively.
main_seat = 1.595
face_seat = -0.085
face_shift = main_seat + GAP - face_seat
socket_y = -76.5
panel_daughter_edge = -72.4
card_bottom = -66.4
card_top = card_bottom + HEIGHT

def trim(shape, low, high):
    return shape.common(Part.makeBox(200, high-low, 20, App.Vector(40, low, -10)))

substrates = [p for p in panel.childShapes()
              if p.BoundBox.XLength > 60 and abs(p.BoundBox.ZLength-1.51) < .001]
assert len(substrates) == 1
substrate = substrates[0]
daughter_board = trim(substrate, -170, panel_daughter_edge)
riser_board = trim(substrate, card_bottom, card_top)
assert daughter_board.isValid() and riser_board.isValid()
assert abs(riser_board.BoundBox.XLength-WIDTH) < .001
assert abs(riser_board.BoundBox.YLength-HEIGHT) < .001

daughter = [daughter_board]
riser = [riser_board]
for p in panel.childShapes():
    if p.isSame(substrate):
        continue
    if p.BoundBox.YMax > panel_daughter_edge:
        assert len(p.Solids) == 31  # each Harwin male header
        riser.append(p)
    else:
        daughter.append(p)
assert len(riser) == 3

for p in daughter:
    p.translate(App.Vector(0, 0, face_shift))

# Both Harwin mating rows center on the socket line. The header center is
# 1.70 mm above the riser component seat, confirmed from its actual post tips.
# Raw panel top (positive STEP Y) becomes up, with the component face toward
# negative assembly Y. The lower card edge sits above the main socket by
# SOCKET + FLOAT + EDGE. This leaves the same float at each end.
card_z = main_seat + SOCKET + FLOAT + EDGE
y_shift = socket_y + main_seat + 1.70
z_shift = card_z - card_bottom
for p in riser:
    p.rotate(App.Vector(), App.Vector(1, 0, 0), 90)
    p.translate(App.Vector(0, y_shift, z_shift))

# Shorten the inherited shelf and encoder pillar midsections, preserving the
# screw seating faces and bottom mounts. Shift the four face fasteners with
# the seats. The main exported PCB itself remains untouched.
old_top = 21.1
new_top = face_shift
delta = old_top-new_top
fixed = []
changed = moved = 0
for p in main.childShapes():
    b = p.BoundBox
    if abs(b.ZMax-old_top)<.001 and (abs(b.XLength-69)<.001 or abs(b.XLength-5)<.001):
        low = p.common(Part.makeBox(200,200,20,App.Vector(40,-200,-10)))
        high = p.common(Part.makeBox(200,200,40,App.Vector(40,-200,10+delta)))
        high.translate(App.Vector(0,0,-delta))
        p = low.fuse(high).removeSplitter()
        assert p.isValid()
        changed += 1
    elif abs(b.ZMin-18.695)<.001 and abs(b.ZLength-6)<.001:
        p.translate(App.Vector(0,0,-delta))
        moved += 1
    fixed.append(p)
assert changed == 3, changed

assembled = Part.makeCompound(fixed + daughter + riser)
assert assembled.isValid()
path = build / 'A16-assembly.step'
assembled.exportStep(str(path))
result = Part.read(str(path))
assert result.isValid() and len(result.Solids) == len(assembled.Solids)
print('Main seating plane:', main_seat)
print('Daughter seating plane:', face_seat+face_shift, 'gap:', GAP)
print('Riser substrate:', riser[0].BoundBox)
print('Trimmed supports:', changed, 'shifted face hardware:', moved)
print('Complete assembly:', len(result.Solids), 'valid solids:', result.isValid())
print('Bounds:', result.BoundBox)
