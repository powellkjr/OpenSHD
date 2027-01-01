"""Place the PD-only A16 power study on the main fit PCB.

The selected ICs have drawing-derived lands. Passive packages are mechanical
reservations until their voltage bias, thermal and current ratings are selected.
"""
from pathlib import Path
import re
import shutil
import usb_input as usb

ROOT = Path(__file__).resolve().parent
CACHE = ROOT.parents[2] / 'cad-multisource'


def package(name, ref, value, x, y, side, body, pads, model, net, code=''):
    sign = 1 if side == 'F' else -1
    mirror = '' if side == 'F' else ' (justify mirror)'
    w, h = body
    out = [f'''(footprint "A16:{name}" (layer "{side}.Cu") (at {x} {y})
    (attr smd dnp)
    (property "Reference" "{ref}" (at 0 0) (layer "{side}.Fab") (effects (font (size .7 .7)){mirror}))
    (property "Value" "{value}" (at 0 0) (layer "{side}.Fab") (hide yes) (effects (font (size .6 .6)){mirror}))
    (property "JLCPCB Candidate" "{code}" (at 0 0) (layer "{side}.Fab") (hide yes) (effects (font (size 1 1)){mirror}))
    (fp_rect (start {-w/2} {-h/2}) (end {w/2} {h/2}) (stroke (width .1) (type default)) (fill none) (layer "{side}.Fab"))
    (fp_rect (start {-w/2-.5} {-h/2-.5}) (end {w/2+.5} {h/2+.5}) (stroke (width .05) (type default)) (fill none) (layer "{side}.CrtYd"))''']
    for pin, px, py, a, b, signal in pads:
        out.append(f'(pad "{pin}" smd rect (at {px:.4f} {sign*py:.4f}) (size {a} {b}) (layers "{side}.Cu" "{side}.Paste" "{side}.Mask") {net(signal)})')
    # Cached IC solids have a 0.02 mm underside offset; seat the terminals.
    z = .02 if code else 0
    if model:
        out.append(f'(model "{model}" (offset (xyz 0 0 {z})) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))')
    return '\n'.join(out) + ')'


def pd_pads():
    signals = ['VBUS_RAW', None, None, 'CC1', 'CC2', None, None,
               'PD_VSET', 'PD_ISET', None, 'GND']
    pads = []
    for i in range(10):
        x = -1.45 if i < 5 else 1.45
        y = -1 + i*.5 if i < 5 else 1-(i-5)*.5
        pads.append((i+1, x, y, .65, .30, signals[i]))
    pads.append((11, 0, 0, 1.7, 2.4, 'GND'))
    return pads


def charger_pads():
    signals = [None, 'VBUS_SAFE', 'VBUS_SAFE', 'BTST1', 'REGN', 'USB_DP', 'USB_DM',
               'VBUS_SAFE', 'VBUS_SAFE', 'GND', 'GND', None, 'GND',
               'CHG_SCL', 'CHG_SDA', 'TS', 'CHG_ILIM', 'BATP', 'BTST2', 'PROG',
               None, 'PACK_P', 'PACK_P', 'SDRV', 'BUCK_IN', 'SW2_CH',
               'GND', 'SW1_CH', 'PMID']
    pads = []
    def add(n, x, y, w, h):
        pads.append((n, x, y, w, h, signals[n-1]))
    # TI RQM0029A board-land drawing. Four corners are L-shaped lands,
    # represented as two overlapping rectangles of the same pin number.
    for n in range(2, 9):
        add(n, -1.9, -1.2+(n-2)*.4, .6, .2)
    for n in range(17, 24):
        y = 1.2-(n-17)*.4
        width = .7 if n == 17 else .68 if n == 18 else .65 if n == 19 else .6
        add(n, 2.2-width/2, y, width, .2)
    for n in range(10, 16):
        add(n, -1+(n-10)*.4, 1.9, .2, .6)
    for n in range(25, 30):
        h = .95 if n == 29 else 1.0
        add(n, .9-(n-25)*.45, -2.2+h/2, .2, h)
    for n, sx, sy, vx in [(1,-1,-1,1.35),(9,-1,1,1.4),
                          (16,1,1,1.4),(24,1,-1,1.35)]:
        add(n, sx*1.75, sy*1.6, .9, .2)
        add(n, sx*vx, sy*1.85, .2, .7)
    return pads


def place_power(s):
    existing = dict((name, (int(index), name)) for index, name in
                    re.findall(r'\(net (\d+) "([^"]+)"\)', s))
    aliases = {'GND':'/GND', 'VBUS_RAW':'/USB/VBUS_IN', 'CC1':'/USB/USB_CC1',
               'USB_DP':'/USB/USB_DP20', 'USB_DM':'/USB/USB_DM19',
               'CC2':'/USB/USB_CC2', 'SYS_5V':'/SYS_5V'}
    new = []
    def net(signal):
        if signal is None:
            return ''
        name = aliases.get(signal, '/Power/'+signal)
        if name not in existing:
            idx = max(i for i,_ in existing.values()) + 1
            existing[name] = (idx,name)
            new.append(f'(net {idx} "{name}")')
        idx, name = existing[name]
        return f'(net {idx} "{name}")'
    def remove(match):
        b = match.group()
        ref = re.search(r'\(property "Reference" "([^"]+)"', b)
        return '' if ref and ref.group(1) in {'U4','U10','C11','C12','C13','R22','R23','C44'} else b
    s = re.sub(r'\(footprint "[^\n]+\n.*?\n\t\)', remove, s, flags=re.S)
    # OFF/COM/ON pad convention from study; terminal orientation remains HOLD.
    def switch(match):
        b = match.group().replace('(at 140.45 15.526 180)', '(at 140.2 15.526 180)', 1)
        for pin, signal in [(1,'GND'),(2,'BUCK_EN'),(3,'BUCK_IN')]:
            b = re.sub(r'(\(pad "'+str(pin)+r'".*?)(\(net \d+ "[^"]+"\))',
                       lambda m: m.group(1)+net(signal), b, count=1, flags=re.S)
        return b
    s = re.sub(r'\(footprint "OpenSHD:SK12D07VG5".*?\n\t\)', switch, s, flags=re.S)
    # Move both B-cell contacts together to maintain the cell axis.
    s = s.replace('(at 161.8 84.3)', '(at 162.15 84.3)', 1)
    s = s.replace('(at 162.25 13.7 180)', '(at 162.6 13.7 180)', 1)

    for code, name in [('C7471904','HUSB238_002DD'),('C2876593','BQ25798RQMR')]:
        shutil.copy2(CACHE/(code+'.step'), ROOT/'models'/(name+'.step'))
    models = '${KIPRJMOD}/models/'
    output = [package('HUSB238_DFN10_EP','U20','HUSB238_002DD',137.5,24,'F',(3,3),pd_pads(),models+'HUSB238_002DD-oriented.step',net,'C7471904'),
              package('TI_RQM0029A','U4','BQ25792RQMR',127,47,'B',(4,4),charger_pads(),models+'BQ25798RQMR.step',net,'C2862876')]
    output.append(package('TI_RPW0010A','U21',usb.PART,124,29,'B',(2,2),usb.efuse_pads(),'',net))
    for name,value,body,pads,model,code in [
            ('TI_RPW0010A',usb.PART,(2,2),usb.efuse_pads(),'',''),
            ('HUSB238_DFN10_EP','HUSB238_002DD',(3,3),pd_pads(),models+'HUSB238_002DD-oriented.step','C7471904'),
            ('TI_RQM0029A','BQ25792RQMR',(4,4),charger_pads(),models+'BQ25798RQMR.step','C2862876')]:
        library = package(name,'REF**',value,0,0,'F',body,pads,model,lambda _: '',code)
        library = library.replace(f'"A16:{name}" (layer "F.Cu") (at 0 0)',f'"{name}" (version 20241229) (generator "pcbnew") (layer "F.Cu")')
        library = library.replace('(attr smd dnp)', '(attr smd)')
        (ROOT/'A16.pretty'/(name+'.kicad_mod')).write_text(library,encoding='utf8')

    # Back-side power cluster uses the former charger area and the open left
    # half of the main PCB. Reserve low-profile standard package volumes.
    rows = [
        ('C101','1u/25V','0805',134,26.8,'F','VBUS_RAW','GND'),
        ('R101','6.04k','0603',142,24,'F','PD_VSET','GND'),
        ('R102','4.53k','0603',142,26.5,'F','PD_ISET','GND'),
        ('R103','6.04k','0603',123.5,43.3,'B','PROG','GND'),
        ('R104','100R','0603',122.8,50.7,'B','PACK_P','BATP'),
        ('C102','1n/50V','0402',130.1,50.7,'B','SDRV','GND'),
        ('C103','4.7u/10V','0805',123.5,40.6,'B','REGN','GND'),
        ('R105','5.24k','0603',122.5,37.8,'B','REGN','TS'),
        ('R106','30.31k','0603',122.5,35.4,'B','TS','GND'),
        ('C104','47n/16V','0603',127,50.7,'B','BTST1','SW1_CH'),
        ('C105','47n/16V','0603',130.5,43.4,'B','BTST2','SW2_CH'),
        ('C106','10u/25V','1206',118,41,'B','VBUS_SAFE','GND'),
        ('C107','10u/25V','1206',118,44.5,'B','VBUS_SAFE','GND'),
        ('C108','100n/25V','0603',122.9,46.5,'B','VBUS_SAFE','GND'),
        ('C109','10u/16V','1206',118,48,'B','PACK_P','GND'),
        ('C110','10u/16V','1206',118,51.5,'B','PACK_P','GND'),
        ('C111','10u/25V','1206',127,36.5,'B','PMID','GND'),
        ('C112','10u/25V','1206',132,36.5,'B','PMID','GND'),
        ('C113','10u/25V','1206',132,40,'B','PMID','GND'),
        ('C114','100n/25V','0603',127,43.5,'B','PMID','GND'),
        ('C115','10u/16V','1206',136.5,43,'B','BUCK_IN','GND'),
        ('C116','10u/16V','1206',141.5,43,'B','BUCK_IN','GND'),
        ('C117','10u/16V','1206',146.5,43,'B','BUCK_IN','GND'),
        ('C118','10u/16V','1206',136.5,46.5,'B','BUCK_IN','GND'),
        ('C119','10u/16V','1206',141.5,46.5,'B','BUCK_IN','GND'),
        ('C120','100n/16V','0603',132.5,46.5,'B','BUCK_IN','GND'),
        ('C121','47p','0603',132.5,40.8,'F','SYS_5V','BUCK_FB'),
        ('R107','100k','0603',132,43.5,'F','BUCK_EN','GND'),
    ]
    rows.extend((ref,value,'0603',x,y,'B',a,b) for ref,value,x,y,a,b in usb.NETWORK)
    dims = {'0402':(1,.5,'1005'), '0603':(1.6,.8,'1608'),
            '0805':(2,1.25,'2012'), '1206':(3.2,1.6,'3216')}
    for ref,value,size,x,y,side,a,b in rows:
        w,h,metric=dims[size]
        kind='Resistor' if ref.startswith('R') else 'Capacitor'
        prefix='R' if kind=='Resistor' else 'C'
        name=f'{prefix}_{size}_{metric}Metric'
        model=f'${{KICAD9_3DMODEL_DIR}}/{kind}_SMD.3dshapes/{name}.step'
        pads=[(1,-w*.45,0,w*.55,h+.2,a),(2,w*.45,0,w*.55,h+.2,b)]
        output.append(package(name,ref,value,x,y,side,(w,h),pads,model,net))
    # Reserve the low-profile 4 mm inductor package, pending ISAT/thermal choice.
    name='L_Bourns-SRN4018'
    output.append(package(name,'L101','FXL0420-1R5-M',127,55.3,'B',(4,4),
                          [(1,-1.525,0,1.5,3.6,'SW1_CH'),(2,1.525,0,1.5,3.6,'SW2_CH')],
                          '${KICAD9_3DMODEL_DIR}/Inductor_SMD.3dshapes/'+name+'.step',net))
    pos=s.find('\n\t(footprint')
    s=s[:pos]+'\n'+'\n'.join(new)+s[pos:]
    return connect_charge_stat(s.rstrip()[:-1]+'\n'+'\n'.join(output)+'\n)\n')

def connect_charge_stat(board):
    """Expose both lands of the BQ25792 STAT pin to the indicator circuit."""
    nets = {name: int(index) for index, name in
            re.findall(r'\(net (\d+) "([^"]+)"\)', board)}
    added = []

    def net(signal):
        name = '/GND' if signal == 'GND' else '/Power/' + signal
        if name not in nets:
            nets[name] = max(nets.values()) + 1
            added.append(f'\t(net {nets[name]} "{name}")')
        return f'(net {nets[name]} "{name}")'

    def charger(match):
        block = match[0]
        updated, count = re.subn(
            r'(\(pad "1" smd rect [^\n]+) \)',
            lambda pad: f'{pad[1]} {net("CHG_STAT")})', block,
        )
        assert count == 2, count
        return updated

    board, count = re.subn(r'\(footprint "A16:TI_RQM0029A".*?\n(?=\(footprint|\))',
                          charger, board, flags=re.S)
    assert count == 1
    pos = board.index('\n\t(footprint')
    return board[:pos] + '\n' + '\n'.join(added) + board[pos:]
