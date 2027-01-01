"""Generate the two vertical sockets and the detached card in panel coordinates."""
import re
import csv
from pathlib import Path
from geometry import *
from power_placement import place_power
from nfc import BUTTON_NETS, place_nfc, rename_buttons

root = Path(__file__).resolve().parent
pins = list(csv.DictReader((root.parent/'openshd-A15/stack.csv').read_text().splitlines()))
for pin in pins:
    pin['Net'] = BUTTON_NETS.get(pin['Net'], pin['Net'])
assert [int(p['Main']) for p in pins] == list(range(1,31))
assert all(p['Main']==p['RequiredFace'] for p in pins)

def footprint(ref,x,y,side,nets,upper=None):
    socket = upper is None
    if socket:
        part = 'X1321FVS-2x15-C43D48'
        template = (root / 'A16.pretty' / (part + '.kicad_mod')).read_text(encoding='utf8')
        body = template[template.index('(attr smd)'):].replace('"REF**"', f'"{ref}"')
        body = body.replace(f'"{ref}" (at 0 -4) (layer "F.SilkS")',
                            f'"{ref}" (at 0 -4) (layer "F.Fab")')
        body = body.replace('"F.', f'"{side}.')
        body = re.sub(r'^(\(pad "(\d+)".*)\)$',
                      lambda match: f'{match[1]} {nets[pins[int(match[2]) - 1]["Net"]]})',
                      body, flags=re.M)
        return f'(footprint "A16:{part}" (layer "{side}.Cu") (at {x} {y})\n{body}'
    part = 'M50-3901542'
    layer = side+'.Fab'
    mirror = "(justify mirror)" if side=="B" else ""
    out = [f'''(footprint "A16:{part}_{ref}" (layer "{side}.Cu") (at {x} {y})
(property "Reference" "{ref}" (at 0 -3.6) (layer "{layer}") (effects (font (size .75 .75)) {mirror}))
(property "Value" "{part}" (at 0 0) (layer "{layer}") (effects (font (size .65 .65)) {mirror}))''']
    direction = -1 if upper else 1
    lo,hi = sorted([direction*EDGE,direction*(EDGE-1)])
    w = 9.525
    out.append(f'(fp_rect (start {-w} {lo}) (end {w} {hi}) (stroke (width .1) (type default)) (fill none) (layer "{layer}"))')
    for i,p in enumerate(pins):
        # Panel top becomes +Z, component face looks toward -Y.
        # Odd pins at lower assembly Y bend to the inner tail rows.
        x = round((i//2-7)*PITCH,4)
        sign = 1 if i%2==0 else -1
        row = FIRST + (PITCH if sign==1 else 0)
        pad = f'thru_hole circle (at {x} {-direction*row}) (size 1 1) (drill .65) (layers "*.Cu" "*.Mask")'
        out.append(f'(pad "{i+1}" {pad} {nets[p["Net"]]})')
    rotation = 180 if not upper else 0
    out.append(f'(model "${{KIPRJMOD}}/models/{part}.step" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 {rotation})))')
    return '\n'.join(out)+')'

def line(p,q):
    return f'(gr_line (start {p[0]} {p[1]}) (end {q[0]} {q[1]}) (stroke (width 0.1) (type default)) (layer "Edge.Cuts"))'

def jack(nets):
    # G-Switch drawing, transformed so the plug enters from the lower Y edge.
    # Shift the plug mouth left and retract it slightly for copper edge clearance.
    pads = {1: (-3.4, 2.8, 'MIC_BIAS'), 2: (-3.4, 5.7, 'GND'),
            3: (-3.4, 8.6, 'HP_R'), 4: (3.4, 8.9, 'HP_L'),
            5: (3.4, 1.9, None), 6: (3.4, 3.8, 'JACK_SENSE'),
            7: (3.4, 6.7, None), 8: (-3.4, 10.8, None)}
    out = ['''(footprint "A16:PJ-393-8P" (layer "F.Cu") (at 149.82 16.775999)
    (path "/4ec5aa1e-8da8-5525-ae03-ddc8762e2f20/82fe5601-b799-52d4-be86-c2c9516d4855")
    (attr smd dnp)
    (property "Reference" "J8" (at 0 0) (layer "F.Fab") (effects (font (size .75 .75))))
    (property "Value" "PJ-393-8P" (at 0 2) (layer "F.Fab") (effects (font (size .65 .65))))
    (property "Candidate MPN" "PJ-393-8P" (at 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1 1))))
    (property "JLCPCB Candidate" "C5155561" (at 0 0) (layer "F.Fab") (hide yes) (effects (font (size 1 1))))
    (fp_rect (start -3 -6.8) (end 3 6.5) (stroke (width .1) (type default)) (fill none) (layer "F.Fab"))
    (fp_rect (start -2.75 -8) (end 2.75 -6.8) (stroke (width .1) (type default)) (fill none) (layer "F.Fab"))
    (fp_rect (start -4.9 -8.25) (end 5.45 6.75) (stroke (width .05) (type default)) (fill none) (layer "F.CrtYd"))''']
    for pin, (x, position, name) in pads.items():
        net = nets.get(name, '')
        out.append(f'(pad "{pin}" smd rect (at {x} {position-6.8:.2f}) (size 2.5 1.4) (layers "F.Cu" "F.Paste" "F.Mask") {net})')
    for position in (2.3, 9.3):
        out.append(f'(pad "" np_thru_hole circle (at 0 {position-6.8:.2f}) (size 1.2 1.2) (drill 1.2) (layers "*.Cu" "*.Mask"))')
    out.append('(model "${KIPRJMOD}/models/PJ-393-8P.step" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))')
    return '\n'.join(out)+')'

library = root / 'A16.pretty'
library.mkdir(exist_ok=True)
library_jack = jack({}).replace('"A16:PJ-393-8P" (layer "F.Cu") (at 149.82 16.775999)',
                               '"PJ-393-8P" (version 20241229) (generator "pcbnew") (layer "F.Cu")')
library_jack = re.sub(r'\(path "[^"]+"\)\s*', '', library_jack)
library_jack = library_jack.replace('(attr smd dnp)', '(attr smd)').replace('"Reference" "J8"', '"Reference" "REF**"')
(library / 'PJ-393-8P.kicad_mod').write_text(library_jack, encoding='utf8')

for board,src,side in [('main','openshd','F'),('panel','faceplate/faceplate','B')]:
    s = (root.parent/'openshd-A15'/(src+'.kicad_pcb')).read_text(encoding='utf8')
    s = s.replace('${KIPRJMOD}/models/', '${KIPRJMOD}/../openshd-A15/'+('faceplate/' if side=='B' else '')+'models/')
    if board == 'main':
        s = s.replace('${KIPRJMOD}/../openshd-A15/models/VZ43FC1B5640007L-FIT.step', '${KIPRJMOD}/models/VZ43FC1B5640007L-MikroE.step')
        s = s.replace('${KIPRJMOD}/../openshd-A15/models/DualUSB44.step', '${KIPRJMOD}/models/DualUSB44-solids.step')
        # The inherited face assembly embeds the A15 daughterboard at its old
        # height. Export the updated A16 panel independently instead.
        s,n = re.subn(r'\(footprint "OpenSHD:A14_FaceAssembly".*?\n\t\)', '', s, flags=re.S)
        assert n == 1
        s = place_power(s)
        s = place_nfc(s)
    if board == 'panel':
        s = rename_buttons(s)
    s = re.sub(r'\(footprint "OpenSHD:IDC_Loop".*?\n\t\)','',s,flags=re.S)
    nets = {name.split('/')[-1]:net for net,name in re.findall(r'(\(net \d+ "([^"]+)"\))',s)}
    if board == 'main':
        s,n = re.subn(r'\(footprint "OpenSHD:SJ2-35464A-SMT-TR".*?\n\t\)',lambda _:jack(nets),s,flags=re.S)
        assert n == 1
    else:
        s = s.replace('SN74LVC1G17', 'SN74LVC1G14').replace('C7394021','C7835')
    socket = footprint('J21',140,120-CENTER,side,nets)
    s,n = re.subn(r'\(footprint "OpenSHD:IDC30_HC".*?\n\t\)',socket,s,flags=re.S)
    assert n==1
    if side=='B':
        # Two 2 mm bridges across a 6 mm routed gap. Central closed slot.
        y = 72.4
        assert abs(y-72.4)<1e-6
        bot = y-6
        top = bot-HEIGHT
        left,right = 140-WIDTH/2,140+WIDTH/2
        outer = [(126,y),(left,y),(left,top),(right,top),
                 (right,y),(154,y)]
        slot = [(130,y),(150,y),(150,bot),(130,bot),(130,y)]
        edges = [line(a,b) for path in [outer,slot] for a,b in zip(path,path[1:])]
        card = {}
        index = max(map(int,re.findall(r'\(net (\d+) "',s)))
        for j,name in enumerate(sorted({p['Net'] for p in pins}),1):
            card[name] = f'(net {index+j} "JR_{name}")'
        s = s.replace('\n\t(footprint', '\n'+'\n'.join(card.values())+'\n\t(footprint',1)
        edges.extend([footprint('JR1',140,top,'F',card,True),
                      footprint('JR2',140,bot,'F',card,False)])
        s,n = re.subn(r'\(gr_line\s+\(start 126 72.4\)\s+\(end 154 72.4\).*?\n\t\)','\n'.join(edges),s,flags=re.S)
        assert n==1
    (root/(board+'-fit.kicad_pcb')).write_text(s,encoding='utf8')
