"""Check every physical A16 power-study endpoint against its KiCad netlist."""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parent
board = (root/'main-fit.kicad_pcb').read_text(encoding='utf8')
netlist = Path(sys.argv[1]) if len(sys.argv) > 1 else root/'Power.net'
study = netlist.read_text(encoding='utf8')
aliases = {'VBUS_RAW':'/USB/VBUS_IN','CC1':'/USB/USB_CC1','CC2':'/USB/USB_CC2',
           'GND':'/GND','SYS_5V':'/SYS_5V',
           '3V3':'/3V3','SDA5':'/SDA5','SCL6':'/SCL6'}
pcb = {}
for footprint in re.split(r'\(footprint ',board)[1:]:
    ref = re.search(r'\(property "Reference" "([^"]+)"',footprint)
    if not ref:
        continue
    for pad in re.split(r'\(pad ',footprint)[1:]:
        number = re.match(r'"([^"]*)"',pad).group(1)
        net = re.search(r'\(net \d+ "([^"]+)"\)',pad)
        if net:
            key = (ref.group(1),number)
            assert key not in pcb or pcb[key] == net.group(1), key
            pcb[key] = net.group(1)

checked = 0
for part in re.split(r'\(net \(code ',study)[1:]:
    name = re.search(r'\(name "([^"]+)"\)',part).group(1)
    if name.startswith('unconnected-'):
        continue
    name = name.lstrip('/')
    target = aliases.get(name,'/Power/'+name)
    for ref,pin in re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"\)',part):
        if ref.startswith('X'):
            continue  # unresolved logical boundaries deliberately absent
        actual = pcb.get((ref,pin))
        assert actual == target,(ref,pin,target,actual)
        checked += 1
print('Verified power-study physical endpoint nets:',checked)
