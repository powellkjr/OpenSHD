"""Continuous box sweeps against the retained A15 solids, before shell closure."""
from pathlib import Path
import FreeCAD as App
import Part
from geometry import *

parts = Part.read(str(Path(__file__).resolve().parents[1]/"openshd-A15/build/A15-assembly.step")).Solids
# Remove only the outgoing IDC pair, plug pair and cable within their local bounds.
def old(p):
    b = p.BoundBox
    return (b.XMin >= -12.68 and b.XMax <= 12.68 and
            (any(lo <= b.YMin and b.YMax <= hi and low <= b.ZMin and b.ZMax <= high
                 for lo,hi,low,high in [(39.99,46.01,12,21.11),(48.99,55.01,1.59,10.56)])
             or (abs(b.YMin-46)<.001 and abs(b.ZLength-9.7)<.001)))

kept = [p for p in parts if not old(p)]
print("Removed IDC solids",len(parts)-len(kept))
base = 1.595
assert len(parts)-len(kept)==126
# Identify subassembly membership by matching the independent face export.
def key(p,offset=0):
    b=p.BoundBox
    return tuple(round(v,3) for v in (b.XMin,b.YMin,b.ZMin+offset,b.XMax,b.YMax,b.ZMax+offset))

raw=Part.read(str(Path(__file__).resolve().parents[1]/"openshd-A15/build/A15-daughterboard.step")).Solids
keys={key(p,21.1) for p in raw}
face=[p for p in kept if key(p) in keys]
main=[p for p in kept if key(p) not in keys]
print('Retained face parts',len(face))
assert len(face)==len(raw)-61
for p in face:
    p.translate(App.Vector(0,0,base+GAP-21.1))

def sweep(name,solids,width,y0,y1,z0,z1):
    tool = Part.makeBox(width,y1-y0,z1-z0,App.Vector(-width/2,y0,z0))
    hits = [p for p in solids if tool.BoundBox.intersect(p.BoundBox)
            and tool.common(p).Volume > 1e-6]
    print(name,len(hits),"intersections")
    for p in hits[:5]:
        print(p.BoundBox)
    return len(hits)

# Sweeping fixed card upward relative to descending face is equivalent.
# In moving face coordinates the card starts BELOW the face and rises to final Z.
top = base+GAP
for label,group,z0,z1 in [('main',main,base,48),('face',face,-12,top)]:
    sweep(label+' card and tails',group,WIDTH,CENTER-1.85,CENTER+4.1,z0,z1)
    sweep(label+' socket',group,19.78,CENTER-2.75,CENTER+2.75,z0,z1)
# Outside faces at the through-pin field, excluding PCB substrates.
for label,group,z0,z1 in [('main',main,base-2.1,base),('face',face,top,top+2.1)]:
    components=[p for p in group if not (p.BoundBox.XLength>60 and abs(p.BoundBox.ZLength-1.51)<.001)]
    sweep(label+' pin exits',components,18.5,CENTER-1,CENTER+1,z0,z1)
for c in [p for p in main if abs(p.BoundBox.YLength-65)<.001 and abs(p.BoundBox.XLength-18.6)<.001]:
    pcb, = [p for p in face if p.BoundBox.XLength>60 and abs(p.BoundBox.ZLength-1.51)<.001]
    print("bare cell to face",round(pcb.distToShape(c)[0],3))

# Trial shortening at a mid-height plane, preserving the seat geometry.
delta=21.1-top
assert 0<delta<5
adjusted=[]
changed=0
for p in main:
    b=p.BoundBox
    if abs(b.ZMax-21.1)<.001 and (abs(b.XLength-69)<.001 or abs(b.XLength-5)<.001):
        low=p.common(Part.makeBox(100,140,20,App.Vector(-50,-50,-10)))
        high=p.common(Part.makeBox(100,140,30,App.Vector(-50,-50,10+delta)))
        high.translate(App.Vector(0,0,-delta))
        p=low.fuse(high).removeSplitter()
        assert p.isValid()
        changed+=1
    elif abs(b.ZMin-18.695)<.001 and abs(b.ZLength-6)<.001:
        p.translate(App.Vector(0,0,-delta))
    adjusted.append(p)
assert changed==3
main=adjusted
# Entire downward approach from above, using conservative swept face boxes.
fixed=[(p,p.BoundBox) for p in main]
count=0
for b in face:
    bb=b.BoundBox
    for a,ab in fixed:
        if ab.ZMax <= bb.ZMin+.001 or ab.XMax<=bb.XMin or ab.XMin>=bb.XMax or ab.YMin>=bb.YMax or ab.YMax<=bb.YMin:
            continue
        if ab.intersect(bb) and a.common(b).Volume>.001:
            print('seat',ab,bb)
            count+=1
        elif ab.ZMax>bb.ZMax:
            print('approach candidate',ab,bb)
print('Seat intersections',count)

# Simple solid envelopes. The pin field is implicit within the socket volume.
def box(w,d,h,y,z):
    return Part.makeBox(w,d,h,App.Vector(-w/2,y-d/2,z))
card=[box(WIDTH,FACE,HEIGHT,CENTER+1.7+FACE/2,base+(GAP-HEIGHT)/2)]
for z in [base,top-SOCKET]:
    card.append(box(19.43,3.4,SOCKET,CENTER,z))
for z in [base+SOCKET+FLOAT,top-SOCKET-FLOAT-1]:
    card.append(box(19.05,3.4,1,CENTER,z))
out=Path(__file__).resolve().parent/'build'
out.mkdir(exist_ok=True)
Part.makeCompound(main+face+card).exportStep(str(out/'A16-fit.step'))
