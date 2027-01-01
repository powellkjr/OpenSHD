"""Fold the actual KiCad STEP exports into the nominal A16 assembly.

Run with FreeCAD Python after exporting both fit PCBs from KiCad. Coordinates
remain in the KiCad STEP frame. The panel breakaway bridges are trimmed at the
two finished board edges before rotating the populated riser.
"""
from argparse import ArgumentParser
from pathlib import Path
import re
from math import cos, pi, sin
import subprocess
import FreeCAD as App
import Part
from geometry import (
    GAP, HEIGHT, WIDTH, SOCKET, FLOAT, EDGE, PITCH, XKB_FACE_TO_TAIL,
    SHORT_POST, SHORT_POST_EDGE, SHORT_POST_HEIGHT, SHORT_POST_PAD_CLEARANCE,
    SHORT_POST_SHOULDER, SHORT_POST_TIP,
)

parser = ArgumentParser(description=__doc__)
parser.add_argument("--short-post", action="store_true",
                    help="Export the drawing-based E-tec and XKB short-post fit assembly")
parser.add_argument("--named-groups", action="store_true",
                    help="Export the XKB fit assembly with a compact STEP product tree")
parser.add_argument("--kicad-cli", type=Path,
                    help="Refresh the filtered main PCB export for --named-groups")
args = parser.parse_args()
if args.kicad_cli and not args.named_groups:
    parser.error("--kicad-cli requires --named-groups")
short_post = args.short_post or args.named_groups

root = Path(__file__).resolve().parent
build = root / 'build'
main_source = 'A16-main-electronics.step' if args.named_groups else 'A16-main.step'
if args.kicad_cli:
    board = root / 'main-fit.kicad_pcb'
    refs = sorted(set(re.findall(r'\(property "Reference" "([^"]+)"',
                                 board.read_text(encoding='utf-8'))))
    electronics = ','.join(ref for ref in refs if not re.match(r'^(MECH|H[1-9]$)', ref))
    subprocess.run([str(args.kicad_cli), 'pcb', 'export', 'step', '--force',
                    '--subst-models', '-D', f'KIPRJMOD={root.as_posix()}',
                    '--component-filter', electronics, '-o', str(build / main_source),
                    str(board)], check=True)
main = Part.read(str(build / main_source))
panel = Part.read(str(build / 'A16-panel.step'))
assert main.isValid() and panel.isValid()

# KiCad STEP measures the physical substrate at Z=0..1.51 mm and seats F/B
# component models at +1.595 and -0.085 mm respectively.
main_seat = 1.595
face_seat = -0.085
face_shift = main_seat + GAP - face_seat
socket_y = -76.5
panel_daughter_edge = -72.4
card_bottom = -66.4
card_top = card_bottom + (SHORT_POST_HEIGHT if short_post else HEIGHT)

def trim(shape, low, high):
    return shape.common(Part.makeBox(200, high-low, 20, App.Vector(40, low, -10)))

substrates = [p for p in panel.childShapes()
              if p.BoundBox.XLength > 60 and abs(p.BoundBox.ZLength-1.51) < .001]
assert len(substrates) == 1
substrate = substrates[0]
daughter_board = trim(substrate, -170, panel_daughter_edge)
if args.named_groups:
    main_substrate, = [part for part in main.childShapes()
                       if abs(part.BoundBox.XLength - 65.6) < .001
                       and abs(part.BoundBox.ZLength - 1.51) < .001]
    for pcb in (main_substrate, daughter_board):
        for col in range(-7, 8):
            for row in (-.635, .635):
                assert pcb.isInside(App.Vector(140 + col * PITCH, socket_y + row, .755),
                                    .001, False)
        for x in (131.745, 148.255):
            assert pcb.isInside(App.Vector(x, socket_y, .755), .001, False)
    print('Both J21 substrates verified solid at all 32 former drill locations.', flush=True)

def etec_socket():
    """E-tec catalog page 71, S500. Wells are fit clearances for host pins."""
    length = 22 * 2.54 + 0.50
    housing = Part.makeBox(2.50, length, 5.00,
                           App.Vector(-1.25, -(length + 21 * 2.54) / 2, 0))
    wells = []
    tails = []
    for i in range(22):
        center = -i * 2.54
        wells.append(Part.makeBox(.85, .85, 3.05, App.Vector(-.425, center - .425, 2)))
        tails.append(Part.makeBox(.25, .70, 3.20, App.Vector(-.125, center - .35, -3.2)))
    return Part.makeCompound([housing.cut(Part.makeCompound(wells)), *tails])


def is_j21_model(part):
    b = part.BoundBox
    return (abs(b.XMin - 130.285) < .001
            and abs(b.YMin - (socket_y - 2.25)) < .001
            and abs(b.XLength - 19.43) < .001
            and len(part.Solids) == 31) or (
                abs(b.Center.x - 140) < .01 and abs(b.Center.y - socket_y) < .01
                and abs(b.XLength - 19.45) < .01 and abs(b.YLength - 4.8) < .01)


daughter = [daughter_board]
riser = []
for p in panel.childShapes():
    if p.isSame(substrate):
        continue
    if p.BoundBox.YMax > panel_daughter_edge:
        assert len(p.Solids) == 31
        if not short_post:
            riser.append(p)
    elif not (short_post and is_j21_model(p)):
        daughter.append(p)

for p in daughter:
    p.translate(App.Vector(0, 0, face_shift))

if short_post:
    assert SHORT_POST_PAD_CLEARANCE >= .25
    # Rebuild the card with the vendor hole pattern from the cleared coupon.
    card = Part.makeBox(WIDTH, SHORT_POST_HEIGHT, 1.51,
                        App.Vector(140 - WIDTH / 2, card_bottom, 0))
    setback = XKB_FACE_TO_TAIL - SHORT_POST_EDGE
    hole_rows = [edge + inward * (setback + row) for edge, inward
                 in ((card_bottom, 1), (card_top, -1))
                 for row in (-PITCH / 2, PITCH / 2)]
    holes = [Part.makeCylinder(.325, 1.51, App.Vector(140 + col * PITCH, row, 0))
             for row in hole_rows for col in range(-7, 8)]
    riser_board = card.cut(Part.makeCompound(holes))
    # Rotate the male seating face toward the sockets and keep the raw
    # mating-row center (1.70 above the riser seating face) registered.
    header = Part.read(str(root / 'models/C2689745.step'))
    post_end = -XKB_FACE_TO_TAIL - SHORT_POST
    header = header.common(Part.makeBox(40, 20, 20, App.Vector(-20, post_end, -10)))
    lower, upper = header.copy(), header.copy()
    upper.rotate(App.Vector(), App.Vector(0, 0, 1), 180)
    lower.translate(App.Vector(140, card_bottom + setback, main_seat))
    upper.translate(App.Vector(140, card_top - setback, main_seat))
    riser.extend([lower, upper])
    card_z = main_seat + SHORT_POST_SHOULDER + SHORT_POST_EDGE
    socket = Part.read(str(root / 'models/C2689674.step'))
    socket.translate(App.Vector(8.89, 0, 0))
    lower_socket, upper_socket = socket.copy(), socket.copy()
    lower_socket.translate(App.Vector(140, socket_y, main_seat))
    upper_socket.rotate(App.Vector(), App.Vector(1, 0, 0), 180)
    upper_socket.translate(App.Vector(140, socket_y, main_seat + GAP))
    daughter.append(upper_socket)
else:
    riser_board = trim(substrate, card_bottom, card_top)
    card_z = main_seat + SOCKET + FLOAT + EDGE

assert riser_board.isValid() and abs(riser_board.BoundBox.XLength-WIDTH) < .001
riser.insert(0, riser_board)
assert len(riser) == 3
y_shift = socket_y + main_seat + 1.70
z_shift = card_z - card_bottom
for p in riser:
    p.rotate(App.Vector(), App.Vector(1, 0, 0), 90)
    p.translate(App.Vector(0, y_shift, z_shift))

if short_post:
    assert abs(riser[1].BoundBox.ZMin - (main_seat + SHORT_POST_TIP)) < .001
    assert abs(riser[2].BoundBox.ZMax - (main_seat + GAP - SHORT_POST_TIP)) < .001
    for header in riser[1:]:
        assert header.common(riser_board).Volume < .001, 'tail overlaps riser substrate'

# Shorten the inherited shelf and encoder pillar midsections, preserving the
# screw seating faces and bottom mounts. Shift the four face fasteners with
# the seats. The main exported PCB itself remains untouched.
old_top = 21.1
new_top = face_shift
delta = old_top-new_top
fixed = []
changed = moved = sockets_removed = 0
host = None
for p in main.childShapes():
    b = p.BoundBox
    if short_post and is_j21_model(p):
        continue
    if short_post and abs(b.XLength - 55.88) < .001 and abs(b.YLength - 2.54) < .001:
        sockets_removed += 1
        continue
    if short_post and len(p.Solids) == 553:
        p.translate(App.Vector(0, 0, .43))
        host = p
    if not args.named_groups and abs(b.ZMax-old_top)<.001 and (abs(b.XLength-69)<.001 or abs(b.XLength-5)<.001):
        low = p.common(Part.makeBox(200,200,20,App.Vector(40,-200,-10)))
        high = p.common(Part.makeBox(200,200,40,App.Vector(40,-200,10+delta)))
        high.translate(App.Vector(0,0,-delta))
        p = low.fuse(high).removeSplitter()
        assert p.isValid()
        changed += 1
    elif not args.named_groups and abs(b.ZMin-18.695)<.001 and abs(b.ZLength-6)<.001:
        p.translate(App.Vector(0,0,-delta))
        moved += 1
    fixed.append(p)
assert changed == (0 if args.named_groups else 3), changed

if short_post:
    assert sockets_removed == 2 and host is not None
    j1 = etec_socket()
    j1.exportStep(str(root / 'models/BF1-022-S500-55-fit.step'))
    etec_headers = []
    for y in (-115.75, -90.35):
        socket = j1.copy()
        socket.rotate(App.Vector(), App.Vector(0, 0, 1), 90)
        socket.translate(App.Vector(116.6, y, main_seat))
        etec_headers.append(socket)
    fixed.extend(etec_headers)
    fixed.append(lower_socket)
    hb = host.BoundBox
    overhead = [p.BoundBox for shape in daughter for p in shape.Solids
                if p.BoundBox.XMin < hb.XMax and p.BoundBox.XMax > hb.XMin
                and p.BoundBox.YMin < hb.YMax and p.BoundBox.YMax > hb.YMin]
    clearance = min(b.ZMin for b in overhead) - hb.ZMax
    assert clearance > 0
    print(f'Hosyond conservative vertical clearance: {clearance:.3f} mm', flush=True)
    print(f'XKB tip above local seating plane: {SHORT_POST_TIP:.2f} mm', flush=True)

def mounting_references():
    """Current PCB axes and diffuser screw seating from the chassis CAD."""
    cad = root.parents[2] / 'mechanical/fusion/a16_v03'
    main_pcb = (root / 'main-fit.kicad_pcb').read_text(encoding='utf-8')
    panel_pcb = (root / 'panel-fit.kicad_pcb').read_text(encoding='utf-8')

    def axis(board, ref):
        footprint, = [block for block in re.split(r'(?=^\s*\(footprint ")', board, flags=re.M)
                      if f'(property "Reference" "{ref}"' in block]
        x, y = map(float, re.search(r'\(at ([-\d.]+) ([-\d.]+)', footprint).groups())
        return x, -y

    screw30 = Part.read(str(cad / 'input/91290A130-mcmaster.step'))
    screw5 = Part.read(str(root / 'models/McMaster-91290A110-M3x5.step'))
    insert = Part.read(str(root / 'models/McMaster-94459A769-insert.step'))
    chassis_name = 'main-chassis-haptic-tangent-fit.step'
    chassis = Part.read(str(cad / 'print-set' / chassis_name))
    chassis.translate(App.Vector(140, -168.55, -6))
    # The M3x30 head seats on the diffuser at chassis Z31.85.
    # Its library origin is 13.50 mm below the under-head plane.
    main_substrate, = [part for part in main.childShapes()
                       if abs(part.BoundBox.XLength - 65.6) < .001
                       and abs(part.BoundBox.ZLength - 1.51) < .001]
    screws, bosses = [], []
    stack_refs = ('H2', 'H3', 'H5', 'H6')
    for ref in ('H1', 'H2', 'H3', 'H4', 'H5', 'H6', 'H8', 'H9'):
        x, y = axis(main_pcb, ref)
        long = ref in stack_refs
        if long:
            panel_ref = f'H{stack_refs.index(ref) + 1}'
            assert (x, y) == axis(panel_pcb, panel_ref), (ref, panel_ref)
        else:
            panel_ref = None
        screw = (screw30 if long else screw5).copy()
        screw.translate(App.Vector(x, y, 31.85 - 6 - 13.50 if long else 1.51))
        assert screw.common(main_substrate).Volume < .001, ref
        if long:
            assert screw.common(daughter_board).Volume < .001, panel_ref
            # A free screw axis alone also passes when the hole is outside
            # the outline. Require a complete PCB land around the NPTH.
            for i in range(72):
                turn = i * pi / 36
                sample = App.Vector(x + 2.25 * cos(turn), y + 2.25 * sin(turn),
                                    face_shift + .755)
                assert daughter_board.isInside(sample, .001, False), panel_ref
        overlap = screw.common(chassis).Volume
        assert overlap < .01, (ref, overlap)
        receiver = insert.copy()
        receiver.translate(App.Vector(x, y, 0))
        # Show the boss envelope and pilot as regular cylinders. Only the
        # deep portion of the stack bosses needs a separate screw-tip bore.
        diameter = 5.2 if long else {'H8': 7.0, 'H9': 7.0}.get(ref, 6.3)
        height = 4.65 if long else 3.15
        boss = Part.makeCylinder(diameter / 2, height, App.Vector(x, y, -height))
        pilot = Part.makeCylinder(2.0, 3.429, App.Vector(x, y, -3.429))
        if long:
            relief = Part.makeCylinder(1.7, 4.31, App.Vector(x, y, -4.31))
            pilot = pilot.fuse(relief)
        boss = boss.cut(pilot)
        assert boss.isValid() and len(boss.Solids) == 1
        position = f'Main {ref}' + (f' / Daughter {panel_ref}' if panel_ref else '')
        screws.append((position + (' - M3x30 screw' if long else ' - M3x5 screw'), screw))
        screws.append((position + ' - M3 heat-set insert', receiver))
        bosses.append((position + f' - boss OD {diameter:g} / pilot ID 4 mm', boss))

    x, y = axis(main_pcb, 'H7')
    pillar = chassis.common(Part.makeCylinder(2.45, 19.48, App.Vector(x, y, 0)))
    assert pillar.Volume > 0
    bosses.append(('Main H7 - integral chassis pillar section', pillar))
    print('Verified four shared stack axes, eight screw passages and chassis receivers.', flush=True)
    return screws, bosses


hardware, bosses = mounting_references() if args.named_groups else ([], [])
assembled = Part.makeCompound(fixed + daughter + riser + [shape for _, shape in hardware + bosses])

assert assembled.isValid()

if args.named_groups:
    import Import

    path = build / 'A16-assembly-XKB-haptic-placement.step'
    doc = App.newDocument('A16Assembly')
    assembly = doc.addObject('App::Part', 'A16Assembly')
    assembly.Label = 'OpenSHD A16 - XKB fit'
    wago, = [shape for shape in fixed if len(shape.Faces) == 110
             and abs(shape.BoundBox.Center.x - 141) < .001
             and abs(shape.BoundBox.Center.y + 30.6) < .001]
    group_members = {
        'Main board': [
            ('Populated main PCB',
             Part.makeCompound([shape for shape in fixed[:-3] if shape is not host and shape is not wago])),
            ('Hosyond module', host),
        ],
        'Daughterboard': [('Populated daughter PCB', Part.makeCompound(daughter[:-1]))],
        'Riser': [('Short-post riser PCB', riser_board)],
        'Connectors': [
            ('Main J1 - E-tec 5 mm', etec_headers[0]),
            ('Main J3 - E-tec 5 mm', etec_headers[1]),
            ('Main J21 - XKB socket', lower_socket),
            ('Daughter J21 - XKB socket', upper_socket),
            ('JR1 - Upper XKB short post', riser[2]),
            ('JR2 - Lower XKB short post', riser[1]),
            ('J29 - WAGO 2059-322 998-403', wago),
        ],
        'Mounting hardware': hardware,
        'Chassis mount references': bosses,
    }
    for group_name, members in group_members.items():
        group = doc.addObject('App::Part', 'Group')
        group.Label = group_name
        assembly.addObject(group)
        for label, shape in members:
            item = doc.addObject('Part::Feature', 'Geometry')
            item.Label = label
            item.Shape = shape
            group.addObject(item)
    doc.recompute()
    Import.export([assembly], str(path))

    check = App.newDocument('STEPReadback')
    Import.insert(str(path), check.Name)
    imported_assembly, = check.RootObjects
    assert [group.Label for group in imported_assembly.Group] == list(group_members)

    def count_solids(obj):
        if hasattr(obj, 'Group') and obj.Group:
            return sum(count_solids(child) for child in obj.Group)
        return len(obj.Shape.Solids)

    solid_count = count_solids(imported_assembly)
    print('Imported STEP groups:', ', '.join(group_members))
else:
    path = build / ('A16-assembly-XKB-fit.step' if short_post else 'A16-assembly.step')
    assembled.exportStep(str(path))
    result = Part.read(str(path))
    assert result.isValid()
    solid_count = len(result.Solids)

assert solid_count == len(assembled.Solids)
print('Main seating plane:', main_seat)
print('Daughter seating plane:', face_seat+face_shift, 'gap:', GAP)
print('Riser substrate:', riser[0].BoundBox)
print('Trimmed supports:', changed, 'shifted face hardware:', moved)
print('Complete assembly:', solid_count, 'solids')
print('Bounds:', assembled.BoundBox)
