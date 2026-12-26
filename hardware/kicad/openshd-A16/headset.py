"""Generate A16 headset circuit study sheets from the A15 circuit."""
from pathlib import Path
import re
import uuid

root = Path(__file__).resolve().parent
old = root.parent / 'openshd-A15'

main = (old / 'Headset.kicad_sch').read_text(encoding='utf8')
main = main.replace('SJ2-35464A-SMT-TR', 'PJ-393-8P')
main = main.replace('OpenSHD:PJ-393-8P" (at 0 0 0)', 'A16:PJ-393-8P" (at 0 0 0)')
main = main.replace('"Footprint" "OpenSHD:PJ-393-8P"', '"Footprint" "A16:PJ-393-8P"')
main = main.replace('J8 pins 4 and 6 contact ring 2. Expect JACK_SENSE low inserted. Verify continuity and mute polarity before fitting U19.',
                    'J8 pin 2 is CTIA ground. NC shunt 2-6 opens on insertion. JACK_SENSE high inserted; confirm continuity before fitting U19.')
main = main.replace('"JLCPCB Candidate" ""', '"JLCPCB Candidate" "C5155561"')
# Keep existing wire positions while remapping pin numbers to the new contact order.
start = main.index('(symbol "PJ-393-8P_1_1"')
end = main.index('\n)))', start)
symbol = main[start:end]
symbol = symbol.replace('(number "2"', '(number "4"')
symbol = re.sub(r'(\(name "Ring2".*?\(number ")4"', r'\g<1>2"', symbol)
symbol = symbol.replace('Tip_SW', 'Sleeve_NC').replace('Ring2_detect', 'Ring2_NC')
for number, name, y in ((7, 'Ring1_NC', -5.08), (8, 'Tip_NC', 5.08)):
    symbol += f'\n (pin passive line (at 17.78 {y} 180) (length 3.81) (name "{name}" (effects (font (size 1 1)))) (number "{number}" (effects (font (size 1 1)))))'
main = main[:start] + symbol + main[end:]
main = main.replace('(pin "6" (uuid "b593075f-6ac2-5cfd-bd86-672dbfcbfa73"))',
                    '(pin "6" (uuid "b593075f-6ac2-5cfd-bd86-672dbfcbfa73"))' +
                    ''.join(f'(pin "{n}" (uuid "{uuid.uuid5(uuid.NAMESPACE_URL, "openshd-a16-j8-"+str(n))}"))' for n in (7,8)))
main = main.replace('(no_connect(at 67.31 68.58))', '(no_connect(at 67.31 68.58))\n(no_connect(at 67.31 63.5))\n(no_connect(at 67.31 73.66))')
panel = (old / 'faceplate/Headset.kicad_sch').read_text(encoding='utf8')
panel = panel.replace('SN74LVC1G17', 'SN74LVC1G14').replace('C7394021', 'C7835')
panel = panel.rstrip()[:-1] + '\n(text "A16: JACK_SENSE low absent, high inserted. U19 inverts to AMP_CTRL high absent, low inserted. Preserve HOLD." (exclude_from_sim no)(at 18 34 0)(effects (font (size 1.2 1.2)) (justify left)))\n)\n'

for name, sheet in [('Headset-main', main), ('Headset-panel', panel)]:
    # These are standalone study sheets; assign the original root UUID to the instance paths.
    sheet_uuid = re.search(r'\(uuid "([^"]+)"\)', sheet).group(1)
    sheet = re.sub(r'\(instances\(project "[^"]+"\(path "[^"]+"',
                   f'(instances(project "{name}"(path "/{sheet_uuid}"', sheet)
    (root / f'{name}.kicad_sch').write_text(sheet, encoding='utf8')
