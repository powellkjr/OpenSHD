"""Generate the A16 PN7160 schematic and apply its unrouted PCB study."""
from pathlib import Path
import os
import re
from uuid import NAMESPACE_URL, uuid5

ROOT = Path(__file__).resolve().parent
PART = 'PN7160A1HN/C100E'
QFN = 'Package_DFN_QFN:HVQFN-40-1EP_6x6mm_P0.5mm_EP4.1x4.1mm'
# PN7160 product data sheet, table 7, HVQFN40 column and exposed pad.
PINS = '''
ADR0 GND
DWL_REQ NFC_DWL
ADR1 GND
VSS_PAD GND
SDA SDA5
VDD_PAD 3V3
SCL SCL6
IRQ NFC_IRQ
VSS_A GND
VEN NFC_VEN
IC11 -
VBAT2 3V3
VDD_UP 3V3
VDD_TX TVDD
RXN RXN
RXP RXP
VDD_VMID VMID
TVDD_IN TVDD
TX2 TX2
VSS_TX GND
TX1 TX1
TVDD_IN2 TVDD
ANT1 -
ANT2 -
VDD_HF -
VDD_A VDD_INT
VDD VDD_INT
VBAT 3V3
XTAL2 XTAL2
XTAL1 XTAL1
VDD_D VDD_INT
NC32 -
NC33 -
NC34 -
NC35 -
NC36 -
DCDC_EN -
IC38 -
WKUP_REQ GND
CLK_REQ -
EP GND
'''.strip().splitlines()

C = 'Capacitor_SMD:C_0402_1005Metric'
R = 'Resistor_SMD:R_0402_1005Metric'
L = 'Inductor_SMD:L_0603_1608Metric'
TP = 'TestPoint:TestPoint_Pad_D1.0mm'
# ref, value, footprint, PCB X/Y, nets in pad order. RF values are deliberately open.
ROWS = [
    ('C230', '4.7u', 'Capacitor_SMD:C_0603_1608Metric', 144, 114, '3V3 GND'),
    ('C231', '100n VBAT', C, 146, 114, '3V3 GND'),
    ('C232', '100n VDD_PAD', C, 145, 118, '3V3 GND'),
    ('C233', '100n VDD_UP', C, 145, 122, '3V3 GND'),
    ('C234', 'TVDD bypass HOLD', C, 149, 124, 'TVDD GND'),
    ('C235', 'VMID bypass HOLD', C, 151, 124, 'VMID GND'),
    ('C236', 'VDD bypass HOLD', C, 155, 118, 'VDD_INT GND'),
    ('Y1', '27.12MHz / load HOLD', 'Crystal:Crystal_SMD_3225-4Pin_3.2x2.5mm', 158, 119, 'XTAL1 GND XTAL2 GND'),
    ('C237', 'XTAL1 load HOLD', C, 157, 116, 'XTAL1 GND'),
    ('C238', 'XTAL2 load HOLD', C, 159, 116, 'XTAL2 GND'),
    ('R230', '100k VEN pulldown', R, 143, 118, 'NFC_VEN GND'),
    ('R231', '10k DWL pulldown', R, 143, 120, 'NFC_DWL GND'),
    ('TP230', 'DWL_REQ', TP, 143, 122, 'NFC_DWL'),
    ('TP231', 'VEN host HOLD', TP, 141, 118, 'NFC_VEN'),
    ('TP232', 'IRQ host HOLD', TP, 141, 120, 'NFC_IRQ'),
    ('L230', 'L0+ HOLD', L, 155, 122, 'TX1 EMC_P'),
    ('L231', 'L0- HOLD', L, 153, 124, 'TX2 EMC_N'),
    ('C240', 'C0+ HOLD', C, 157, 122, 'EMC_P GND'),
    ('C241', 'C0- HOLD', C, 155, 124, 'EMC_N GND'),
    ('C242', 'C1+ HOLD', C, 159, 122, 'EMC_P MATCH_P'),
    ('C243', 'C1- HOLD', C, 157, 124, 'EMC_N MATCH_N'),
    ('C244', 'C2+ HOLD', C, 161, 122, 'MATCH_P GND'),
    ('C245', 'C2- HOLD', C, 159, 124, 'MATCH_N GND'),
    ('R232', 'Rs+ HOLD', R, 163, 122, 'MATCH_P COIL_P'),
    ('R233', 'Rs- HOLD', R, 161, 124, 'MATCH_N COIL_N'),
    ('C246', 'CRX+ HOLD', C, 163, 118, 'MATCH_P RX_TAP_P'),
    ('C247', 'CRX- HOLD', C, 161, 120, 'MATCH_N RX_TAP_N'),
    ('R234', 'RRX+ HOLD', R, 161, 118, 'RX_TAP_P RXP'),
    ('R235', 'RRX- HOLD', R, 163, 120, 'RX_TAP_N RXN'),
    ('TP233', 'Coil + / VNA', TP, 165, 122, 'COIL_P'),
    ('TP234', 'Coil - / VNA', TP, 165, 124, 'COIL_N'),
]


def uid(key):
    return uuid5(NAMESPACE_URL, 'OpenSHD/A16/NFC/' + key)


def place_nfc(board):
    library = Path(os.environ.get('KICAD9_FOOTPRINT_DIR',
                                  'C:/Program Files/KiCad/9.0/share/kicad/footprints'))
    legacy = re.compile(r'\n\t\(footprint .*?\n\t\)', re.S)
    removed = set()

    def remove_old(match):
        footprint = match[0]
        ref = re.search(r'\(property "Reference" "([^"]+)"', footprint)[1]
        if '"/NFC/' in footprint or ref in {'U9', 'R19'}:
            removed.add(ref)
            return ''
        return footprint

    board = legacy.sub(remove_old, board)
    assert removed == {'U9', 'R19', 'Y1', 'C33', 'C34', 'C35', 'C36', 'C37',
                       'C38', 'C39', 'C40', 'C41', 'C92', 'C93'}
    board = re.sub(r'\n\t\(net \d+ "/(?:NFC/[^"]*|NFC_CS)"\)', '', board)
    nets = {name: int(number) for number, name in re.findall(r'\(net (\d+) "([^"]+)"\)', board)}
    added = []

    def net(signal):
        if signal == '-':
            return ''
        name = '/' + signal if signal in {'3V3', 'GND', 'SDA5', 'SCL6', 'NFC_IRQ', 'NFC_VEN', 'NFC_DWL'} else '/NFC/' + signal
        if name not in nets:
            nets[name] = max(nets.values()) + 1
            added.append(f'\t(net {nets[name]} "{name}")')
        return f'(net {nets[name]} "{name}")'

    def footprint(ref, value, ident, x, y, signals):
        group, name = ident.split(':')
        source = (library / (group + '.pretty') / (name + '.kicad_mod')).read_text(encoding='utf-8')
        source = re.sub(r'^\(footprint "[^"]+"', f'(footprint "{ident}"', source)
        source = source.replace('(layer "F.Cu")', f'(layer "F.Cu") (at {x} {y})', 1)
        source = source.replace('(property "Reference" "REF**"', f'(property "Reference" "{ref}"', 1)
        source = re.sub(r'(\(property "Reference"[^\n]*\n\s*\(at [^\n]*\n\s*\(layer ")F.SilkS',
                        r'\g<1>F.Fab', source, count=1)
        source = source.replace(f'(property "Value" "{name}"', f'(property "Value" "{value}"', 1)
        source = re.sub(r'\(attr ([^)]+)\)', r'(attr \1 dnp)', source, count=1)

        def assign(match):
            pad = int(match[1])
            assert 1 <= pad <= len(signals), (ref, pad)
            return match[0][:-1] + ' ' + net(signals[pad - 1]) + ')'

        pad_matches = list(re.finditer(r'\(pad "(\d+)"[^\n]*.*?\n\t\)', source, re.S))
        assert {int(pad[1]) for pad in pad_matches} == set(range(1, len(signals) + 1)), ref
        return '\t' + re.sub(r'\(pad "(\d+)"[^\n]*.*?\n\t\)', assign, source, flags=re.S).strip()

    output = [footprint('U9', PART, QFN, 150, 119.5, [pin.split()[1] for pin in PINS])]
    output.extend(footprint(ref, value, ident, x, y, signals.split())
                  for ref, value, ident, x, y, signals in ROWS)
    pos = board.index('\n\t(footprint')
    board = board[:pos] + '\n' + '\n'.join(added) + board[pos:]
    return board.rstrip()[:-1] + '\n' + '\n'.join(output) + '\n)\n'


def write_schematic():
    font = '(effects (font (size 1.27 1.27)))'
    hidden = '(effects (font (size 1 1)) (hide yes))'
    libraries, items = [], []

    def part(ref, value, footprint, x, y, pins):
        count = (len(pins) + 1) // 2
        height = count * 2.54
        width = 16.51 if ref == 'U9' else 6.35
        symbols, instances = [], []
        for i, (name, signal) in enumerate(pins):
            number = i + 1
            side = -1 if i < count else 1
            dx = side * (width + 3.81)
            dy = (i % count) * 5.08 - height + 2.54
            angle = 0 if side < 0 else 180
            symbols.append(f'(pin passive line (at {dx} {-dy:.2f} {angle}) (length 3.81) '
                           f'(name "{name}" {font}) (number "{number}" {font}))')
            at = f'{x+dx:.2f} {y+dy:.2f}'
            identity = uid(f'{ref}/label/{number}')
            if signal == '-':
                items.append(f'(no_connect (at {at}) (uuid "{identity}"))')
            elif signal in {'SDA5', 'SCL6'}:
                items.append(f'(global_label "{signal}" (shape bidirectional) (at {at} {180-angle}) '
                             f'(effects (font (size 1 1)) (justify right)) (uuid "{identity}"))')
            else:
                align = 'right' if side < 0 else 'left'
                items.append(f'(label "{signal}" (at {at} {180-angle}) '
                             f'(effects (font (size 1 1)) (justify {align} bottom)) (uuid "{identity}"))')
            instances.append(f'(pin "{number}" (uuid "{uid(f"{ref}/pin/{number}")}"))')
        fields = f'(property "Footprint" "{footprint}" (at {x} {y} 0) {hidden})'
        libraries.append(f'(symbol "A16_NFC:{ref}" (pin_names (offset 0.5)) (in_bom yes) (on_board yes) '
                         f'(property "Reference" "{ref[0]}" (at 0 0 0) {font}) '
                         f'(property "Value" "{value}" (at 0 0 0) {font}) {fields} '
                         f'(symbol "{ref}_0_1" (rectangle (start {-width} {height}) (end {width} {-height}) '
                         '(stroke (width 0.254) (type default)) (fill (type background)))) '
                         f'(symbol "{ref}_1_1" {" ".join(symbols)}))')
        items.append(f'(symbol (lib_id "A16_NFC:{ref}") (at {x} {y} 0) (unit 1) '
                     f'(in_bom yes) (on_board yes) (dnp yes) (uuid "{uid(ref)}") '
                     f'(property "Reference" "{ref}" (at {x} {y-height-5.08:.2f} 0) {font}) '
                     f'(property "Value" "{value}" (at {x} {y-height-2.54:.2f} 0) {font}) {fields} '
                     f'{" ".join(instances)} (instances (project "NFC" (path "/{uid("root")}" '
                     f'(reference "{ref}") (unit 1)))))')

    part('U9', PART, QFN, 66.04, 106.68, [row.split() for row in PINS])
    for i, (ref, value, footprint, _, _, signals) in enumerate(ROWS):
        part(ref, value, footprint, 137.16 + 66.04 * (i // 10), 45.72 + 17.78 * (i % 10),
             [('~', signal) for signal in signals.split()])
    note = 'A16 PN7160 I2C | HOLD / DNP | Coil and RF values pending impedance measurement'
    items.append(f'(text "{note}" (at 17.78 17.78 0) (effects (font (size 2 2)) (justify left)) '
                 f'(uuid "{uid("heading")}"))')
    (ROOT / 'NFC.kicad_sym').write_text(
        '(kicad_symbol_lib (version 20241209) (generator "kicad_symbol_editor")\n'
        + '\n'.join(symbol.replace('symbol "A16_NFC:', 'symbol "', 1) for symbol in libraries)
        + '\n)\n', encoding='utf-8')
    (ROOT / 'NFC.kicad_sch').write_text(
        f'(kicad_sch (version 20250114) (generator "eeschema") (uuid "{uid("root")}") (paper "A3")\n'
        + '(lib_symbols\n' + '\n'.join(libraries) + '\n)\n' + '\n'.join(items)
        + '\n(sheet_instances (path "/" (page "1")))\n)\n', encoding='utf-8')


if __name__ == '__main__':
    write_schematic()
