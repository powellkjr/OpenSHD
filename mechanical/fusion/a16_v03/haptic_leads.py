"""Direct AWG32 motor lead fit in registered chassis coordinates."""
from math import acos, tan

import FreeCAD as App
import Part

V = App.Vector
ROUTES = [
    [(.30, 131.8, 2.90), (.30, 128.50, 2.90), (.30, 128.50, 10.12),
     (-8.45, 128.50, 10.12), (-10.60, 128.50, 9.095), (-10.60, 129.525, 9.095)],
    [(1.70, 131.8, 2.90), (1.70, 127.15, 2.90), (1.70, 127.15, 9.095),
     (-7.6, 127.15, 9.095), (-7.6, 129.525, 9.095)],
]


def filleted_wire(points, radii):
    vertices = [V(*point) for point in points]
    edges = []
    previous = vertices[0]
    for start, corner, end, radius in zip(vertices, vertices[1:], vertices[2:], radii):
        incoming = corner - start
        outgoing = end - corner
        incoming.normalize()
        outgoing.normalize()
        angle = acos(max(-1, min(1, incoming.dot(outgoing))))
        if angle < .002:
            continue
        setback = radius * tan(angle / 2)
        first = corner - incoming * setback
        last = corner + outgoing * setback
        assert (first - previous).dot(incoming) > 0
        assert setback < (end - corner).Length
        normal = incoming.cross(outgoing)
        normal.normalize()
        center = first + normal.cross(incoming) * radius
        bisector = (first - center) + (last - center)
        bisector.normalize()
        edges.append(Part.makeLine(previous, first))
        edges.append(Part.Arc(first, center + bisector * radius, last).toShape())
        previous = last
    edges.append(Part.makeLine(previous, vertices[-1]))
    return Part.Wire(edges)


def sweep(path, radius):
    first = path.Edges[0]
    start = first.valueAt(first.FirstParameter)
    tangent = first.tangentAt(first.FirstParameter)
    profile = Part.Wire([Part.makeCircle(radius, start, tangent)])
    return path.makePipeShell([profile], True, False)


def lead_paths():
    radii = ((2.4, 2.05, 1.1, 1.0), (2.25, 1.2, 1.45))
    return [filleted_wire(points, bends) for points, bends in zip(ROUTES, radii)]


def lead_models(paths):
    insulated = [sweep(path, .30) for path in paths]
    bare = [Part.makeCylinder(.10, 4.50, V(*points[-1]), V(0, 1, 0))
            for points in ROUTES]
    return insulated, bare
