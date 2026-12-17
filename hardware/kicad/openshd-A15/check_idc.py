"""Measure nominal J21 clearances in the exported A15 STEP using FreeCAD Python."""
from pathlib import Path
import FreeCAD
import Part

root = Path(__file__).resolve().parent
solids = Part.read(str(root / "build/A15-assembly.step")).Solids
boxes = [s.BoundBox for s in solids]


def matches(*dims):
    return [s for s, b in zip(solids, boxes)
            if all(abs(a - d) < 0.001 for a, d in
                   zip((b.XLength, b.YLength, b.ZLength), dims))]


def pair(*dims):
    a, b = matches(*dims)
    return sorted((a, b), key=lambda s: s.BoundBox.ZMin)


cells = pair(18.6, 65, 18.6)
main, daughter = pair(25.35, 5, 4.9)
lower, upper = pair(23, 6, 7.25)
strips = [s for s, b in zip(solids, boxes)
          if abs(b.YMin - 46) < .001 and abs(b.ZLength - 9.7) < .001]
if len(strips) != 2:
    raise ValueError("Expected two ribbon strips")
ribbon = Part.makeCompound(strips)
for name, part in [('main header', main), ('daughter header', daughter),
                   ('main plug', lower), ('daughter plug', upper), ('ribbon', ribbon)]:
    gaps = [part.distToShape(c)[0] for c in sorted(cells, key=lambda c: c.BoundBox.XMin)]
    print(f'{name} to left/right cell (mm): {gaps[0]:.3f} / {gaps[1]:.3f}')

print('plug to plug (mm): %.3f' % lower.distToShape(upper)[0])
print('equivalent ribbon length (mm): %.3f' % (ribbon.Volume / (19.05 * .7)))
print('ribbon max Y (mm): %.3f' % ribbon.BoundBox.YMax)
# Keep the two straight legs parallel and translate the return bend.
for length in (95, 100, 105):
    print(f'{length} mm ribbon estimated max Y (mm): {ribbon.BoundBox.YMax + (length - 100)/2:.3f}')

motor_region = [s for s, b in zip(solids, boxes)
                if 58 < b.YMin and b.YMax < 66 and b.XMin > -7
                and b.XMax < 7 and 1.59 < b.ZMin and b.ZMax < 8]
if not motor_region:
    raise ValueError('Missing M1 region solids')
print('ribbon to static M1 region (mm): %.3f' %
      min(ribbon.distToShape(s)[0] for s in motor_region))
board, = [s for s, b in zip(solids, boxes)
          if b.XLength > 40 and b.YLength > 40 and abs(b.ZMin - 21.1) < .01]
print('daughter PCB to nearest cell (mm): %.3f' %
      min(board.distToShape(c)[0] for c in cells))
print('daughter PCB bounds:', board.BoundBox)
for cell in cells:
    gap, points, _ = board.distToShape(cell)
    print('closest PCB and cell points:', points[0])
    print('vertical plane separation (mm): %.3f' % (board.BoundBox.ZMin - cell.BoundBox.ZMax))
