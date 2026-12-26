"""Regression checks for the A16 input design. No hardware claims."""
from itertools import product
from pathlib import Path
from usb_input import NETWORK, NETS, efuse_pads
from math import hypot
import re

values = {r:float(v.split('k')[0])*1000 for r,v,*_ in NETWORK if r.startswith('R')}
tol=(.999,1.001)
def trip(high,low,thresholds):
    corners=[]
    for a,b,v,i in product(tol,tol,thresholds,(-.1e-6,.1e-6)):
        ra,rb=values[high]*a,values[low]*b
        corners.append(v*(1+ra/rb)+i*ra)
    return min(corners),max(corners)

for name,high,low in [('UV','R108','R109'),('OV','R110','R111')]:
    rise=trip(high,low,(1.183,1.223))
    fall=trip(high,low,(1.076,1.116))
    print(name,'rising %.3f to %.3f V'%rise,'falling %.3f to %.3f V'%fall)
    if name=='UV':
        assert 5.5<fall[0] and rise[1]<8.55
    else:
        assert 9.45<fall[0] and rise[1]<11.4

limits=[]
for a,b,v,i in product(tol,tol,(4.6,5.2),(-1.5e-6,1.5e-6)):
    ra,rb=values['R113']*a,values['R114']*b
    limits.append(((v-i*ra)*rb/(ra+rb)-1)/.8)
print('BQ divider only %.3f to %.3f A'%(min(limits),max(limits)))
assert min(limits)>0 and max(limits)<1.8
assert values['R112']==1650
assert {p[0]:p[-1] or '-' for p in efuse_pads()}==dict(enumerate(NETS.split(),1))
root=Path(__file__).resolve().parent
for board in ('main','panel'):
    s=(root/(board+'-fit.kicad_pcb')).read_text(encoding='utf8')
    fp=s.split('(property "Reference" "J21"')[1].split('(footprint ')[0]
    holes=[tuple(map(float,m)) for m in re.findall(r'np_thru_hole circle \(at ([^ ]+) ([^)]+)\) \(size ([^ ]+)',fp)]
    pads=[tuple(map(float,m)) for m in re.findall(r'smd rect \(at ([^ ]+) ([^)]+)\) \(size ([^ ]+) ([^)]+)',fp)]
    assert len(holes)==32 and len(pads)==30
    web=min(hypot(x-u,y-v)-(d+e)/2 for x,y,d in holes for u,v,e in holes if (x,y)!=(u,v))
    copper=min(hypot(max(abs(x-u)-w/2,0),max(abs(y-v)-h/2,0))-d/2 for x,y,d in holes for u,v,w,h in pads)
    print(board,'J21 web %.3f mm, NPTH to pad %.3f mm'%(web,copper))
    assert min(d for _,_,d in holes)>=.5
    if web<.45 or copper<.2:
        print('HOLD: below conservative JLC spacing screens')
for ref in ('JR1','JR2'):
    fp=s.split('(property "Reference" "'+ref+'"')[1].split('(footprint ')[0]
    rows=[tuple(map(float,m)) for m in re.findall(r'thru_hole circle \(at ([^ ]+) ([^)]+)\) \(size ([^ ]+) [^)]+\) \(drill ([^)]+)',fp)]
    assert len(rows)==30
    web=min(hypot(x-u,y-v)-(d+e)/2 for x,y,_,d in rows for u,v,_,e in rows if (x,y)!=(u,v))
    print(ref,'drill web %.3f mm'%web)
    assert web>=.45
