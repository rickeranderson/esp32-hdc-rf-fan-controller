"""Generate print-oriented parts in mm with Python, manifold3d and numpy."""
from pathlib import Path
import manifold3d as m
import numpy as np
import struct

W, D, H = 72, 66, 36
wall, floor, support = 2, 2.4, 21
usb_y, sma_y = 24, 49

def box(x, y, z, a, b, c):
    return m.Manifold.cube((a, b, c)).translate((x, y, z))

def post(x, y, z, diameter, height):
    return m.Manifold.cylinder(height, diameter / 2, -1, 48).translate((x, y, z))

def export(part, name):
    assert part.status() == m.Error.NoError and len(part.decompose()) == 1
    mesh = part.to_mesh()
    triangles = mesh.vert_properties[mesh.tri_verts, :3]
    edges = {}
    with Path(__file__).with_name(name + '.stl').open('wb') as stream:
        stream.write(struct.pack('<80sI', name.encode(), len(triangles)))
        for indices, tri in zip(mesh.tri_verts, triangles):
            for a, b in zip(indices, np.roll(indices, 1)):
                key = tuple(sorted((a, b)))
                edges[key] = edges.get(key, 0) + 1
            n = np.cross(tri[1]-tri[0], tri[2]-tri[0])
            assert np.linalg.norm(n) > 0
            stream.write(struct.pack('<12fH', *(n / np.linalg.norm(n)), *tri.flatten(), 0))
    assert set(edges.values()) == {2}
    print(name, part.bounding_box(), round(part.volume()/1000, 1), 'cm3')

base = box(0,0,0,W,D,H) - box(wall,wall,floor,W-2*wall,D-2*wall,H)
lid = box(0,0,0,W,D,2.4)
for x in (6, W-6):
    for y in (6, D-6):
        base += post(x,y,0,8,H)
        base -= post(x,y,H-12,3.2,13)
        lid -= post(x,y,-1,2.9,5)

# USB faces left, SMA right. Keep both header rows clear.
base -= box(-1,usb_y-10,16,wall+2,20,H)
base -= box(W-wall-1,sma_y-7,15,wall+2,14,H)
for x in (10, 31):
    base += box(x,usb_y-6,0,12,12,support)
base += box(W-wall-19,sma_y-5,0,13,10,support)
for y in range(16, 53, 5):
    lid -= box(25,y,-1,22,2,5)
export(base, 'legacy-base')
export(lid, 'legacy-lid')
