"""Build a printable textured variant from the flat FreeCAD diffuser export."""
from pathlib import Path
from random import Random
from struct import Struct, pack
from math import hypot

folder = Path(__file__).resolve().parent
record = Struct("<12fH")
source = (folder / "diffuser.stl").read_bytes()
points = [row[i:i+3] for row in record.iter_unpack(source[84:]) for i in (3,6,9)]
width, height, thickness = [round(max(axis)-min(axis), 4) for axis in zip(*points)]
assert (width, height, thickness) == (61, 40.3, 1.6), "Review guide margins after resizing"
rng = Random(4112)
margin = 3
pitch = 0.30
depth = 0.10

def grid(length, border):
    span = length - 2 * border
    n = round(span / pitch)
    return [0] + [border + span*i/n for i in range(n+1)] + [length]

xs, zs = grid(width, margin), grid(height, 0.48)
mesh = bytearray(84)

def triangle(a, b, c):
    x,y,z = (v-u for u,v in zip(a,b))
    i,j,k = (v-u for u,v in zip(a,c))
    normal = (y*k-z*j, z*i-x*k, x*j-y*i)
    size = hypot(*normal)
    mesh.extend(record.pack(*(v/size for v in normal), *a, *b, *c, 0))

def quad(a,b,c,d):
    triangle(a,b,c)
    triangle(a,c,d)

# Recess texture into the nominal solid so no peaks protrude into the wall.
for side in (0,1):
    def vertex(x,z):
        d = rng.random()*depth if margin < x < width-margin and 0.48 < z < height-0.48 else 0
        return (x, thickness-d if side else d, z)
    rows = [[vertex(x,z) for x in xs] for z in zs]
    for lower, upper in zip(rows,rows[1:]):
        for a,b,c,d in zip(lower,lower[1:],upper[1:],upper):
            if side:
                quad(d,c,b,a)
            else:
                quad(a,b,c,d)
    # Join corresponding boundary segments without T-junctions.
    x = width if side else 0
    for a,b in zip(zs,zs[1:]):
        if not side:
            a,b = b,a
        quad((x,0,a),(x,thickness,a),(x,thickness,b),(x,0,b))
    z = height if side else 0
    for a,b in zip(xs,xs[1:]):
        if not side:
            a,b = b,a
        quad((a,0,z),(b,0,z),(b,thickness,z),(a,thickness,z))

mesh[80:84] = pack("<I", (len(mesh)-84)//record.size)
(folder / "diffuser-frosted.stl").write_bytes(mesh)
