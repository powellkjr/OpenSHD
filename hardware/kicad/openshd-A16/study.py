"""Generate section and check geometric constraints and electrical endpoints."""
from pathlib import Path
from geometry import *
import csv
import re

root=Path(__file__).resolve().parent
print(f"Gap {GAP:.3f}, card {WIDTH} x {HEIGHT:.3f}, inner rows {INNER:.3f}")
print(f"Nominal insertion per socket {3.8-FLOAT:.2f}, total float {2*FLOAT:.2f}")
print(f"Nominal tip depth into PCB {3.8-FLOAT-SOCKET:.2f}")
print(f"Pin projection past opposite face, worst fully seated {4.05-1.95-MAIN:.2f}")
assert abs(HEIGHT+2*(EDGE+FLOAT+SOCKET)-GAP)<1e-6
assert WIDTH<25 and 3.8-FLOAT>1.2
names=[r['Net'] for r in csv.DictReader((root.parent/'openshd-A15/stack.csv').read_text().splitlines())]
for board,refs in [('main',['J21']),('panel',['J21','JR1','JR2'])]:
    s=(root/(board+'-fit.kicad_pcb')).read_text(encoding='utf8')
    for ref in refs:
        fp=s.split('(property "Reference" "'+ref+'"')[1].split('(footprint ')[0]
        pads=re.findall(r'\(pad "(\d+)" .*?\(at ([-.\d]+) ([-.\d]+)\).*?\(net \d+ "([^"]+)"',fp)
        assert len(pads)==30
        for i,(num,x,y,net) in enumerate(pads):
            assert int(num)==i+1 and ('/'+net.split('/')[-1] if ref=='J21' else net)==('/' if ref=='J21' else 'JR_')+names[i],(num,net,names[i])
            assert abs(float(x)-(i//2-7)*PITCH)<1e-6
            # Fold each tail into its actual pin row in assembly coordinates.
            if ref=='J21':
                row=-float(y)
            else:
                row=FIRST+PITCH/2-float(y)*(1 if ref=='JR1' else -1)
            assert (row<0)==(i%2==0)
        print(board,ref,'30/30 intended logical endpoints')
if (root/'Power.net').exists():
    data=(root/'Power.net').read_text(encoding='utf8')
    for net,expected in {'BUCK_IN':['U4.25','U5.3','C14.1','SW4.3'],
                         'BUCK_EN':['U5.2','SW4.2','R107.1'],
                         'CHG_ILIM':['U4.17','R113.2','R114.1'],
                         'VBUS_RAW':['U20.1','U21.5','R108.1','R110.1'],
                         'USB_ILM':['U21.9','R112.1'],
                         'GND':['SW4.1','U4.10','U4.11'],
                         'VBUS_SAFE':['U21.6','U4.2','U4.3','U4.8','U4.9'],
                         'PACK_P':['U4.22','U4.23','R104.1']}.items():
        body=data.split('(name "/'+net+'")')[1].split('(net (code')[0]
        actual={a+'.'+b for a,b in re.findall(r'\(node \(ref "(.*?)"\) \(pin "(.*?)"\)',body)}
        assert set(expected)<=actual,(net,actual)
    print('Power netlist endpoints passed')

svg=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 970 560" font-family="Segoe UI, sans-serif" font-size="16" fill="#153548"><rect width="970" height="560" fill="#f7fafc"/>']
def rect(x,y,w,h,color):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{color}"/>')
def label(x,y,t,size=16):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}">{t}</text>')
label(28,37,'A16   /   Vertical installation     •     nominal section in mm     •     HOLD',23)
label(28,75,'Junction card   /   component side',18)
label(521,75,'Assembled   /   looking along X',18)
scale=16
cy=264
rect(44,cy-HEIGHT*8,WIDTH*scale,HEIGHT*scale,'#f8d18b')
for sign in [-1,1]:
    edge=cy+sign*HEIGHT*8
    shoulder=edge+sign*EDGE*scale
    for i in range(15):
        x=236+(i-7)*PITCH*scale
        rect(x-3,min(shoulder,shoulder+sign*3.8*scale),6,3.8*scale,'#ad7325')
        for depth in [FIRST,FIRST+PITCH]:
            svg.append(f'<circle cx="{x}" cy="{edge-sign*depth*scale}" r="7" fill="#955a17"/><circle cx="{x}" cy="{edge-sign*depth*scale}" r="4" fill="white"/>')
    rect(84,min(shoulder,shoulder-sign*scale),304,scale,'#25475f')
    plane=cy+sign*GAP*8
    rect(524,min(plane,plane+sign*MAIN*scale),390,MAIN*scale,'#228878')
    rect(674,min(plane,plane-sign*SOCKET*scale),54,SOCKET*scale,'#25475f')
    rect(674,min(shoulder,shoulder-sign*scale),54,scale,'#25475f')
    for k in [-1,1]:
        x=701+k*.635*scale
        tail=shoulder-sign*(SETBACK+(.0 if k==1 else PITCH))*scale
        svg.append(f'<path d="M{x} {shoulder+sign*3.8*scale}V{tail}H760" fill="none" stroke="#c88624" stroke-width="6"/>')
rect(728,cy-HEIGHT*8,MAIN*scale,HEIGHT*scale,'#f8d18b')
label(539,192,'Daughter ↓')
label(539,346,'Main ↑')
label(777,255,f'{HEIGHT:.2f} card')
label(777,280,f'{GAP:.2f} gap')
label(36,455,f'{WIDTH} × {HEIGHT:.2f} PCB   /   2 × 15 at each end')
label(36,482,f'Hole rows {FIRST:.2f} and {FIRST+PITCH:.2f} from each edge')
label(36,509,f'{INNER:.2f} between inner rows   /   Ø0.65 finished')
label(521,455,'M3 × 25   /   4 engagement   /   zero allowance')
label(521,482,f'{FLOAT:.2f} nominal shoulder gap per end')
label(521,509,'Lower card first, then daughterboard.')
svg.append('</svg>')
(root/'riser.svg').write_text('\n'.join(svg)+'\n',encoding='utf8')
