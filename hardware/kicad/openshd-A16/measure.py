"""Run with FreeCAD Python against the A15 reference assembly."""
from pathlib import Path
import FreeCAD as App
import Part

parts = Part.read(str(Path(__file__).resolve().parents[1] / "openshd-A15/build/A15-assembly.step")).Solids
cells = [p for p in parts if abs(p.BoundBox.YLength-65)<.001 and abs(p.BoundBox.XLength-18.6)<.001]
assert len(cells)==2
for p in parts:
    b = p.BoundBox
    if b.XLength > 45 and b.ZMin > 20:
        print(b, [round(p.distToShape(c)[0], 4) for c in cells])
        for cell in cells:
            low, high = 0., 8.
            for _ in range(15):
                dz = (low+high)/2
                moved = p.copy()
                moved.translate(App.Vector(0,0,-dz))
                if moved.distToShape(cell)[0] < 1e-6:
                    high = dz
                else:
                    low = dz
            print(cell.BoundBox, "vertical travel to contact", round(high,3))
