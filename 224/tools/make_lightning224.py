"""Generate the texture-free, finite Spellforge arc in native Morrowind NIF."""
from math import cos, sin, tau, sqrt
from pathlib import Path
import time

if not hasattr(time, "clock"):
    time.clock = time.perf_counter

from pyffi.formats.nif import NifFormat as Nif


def identity(node):
    node.flags = 14
    node.scale = 1.0
    node.rotation.m_11 = node.rotation.m_22 = node.rotation.m_33 = 1.0
    return node


def mesh(name, paths, radius, rgb, pulse, blend, depth):
    shape = identity(Nif.NiTriShape())
    shape.name = name.encode("ascii")
    data = shape.data = Nif.NiTriShapeData()
    vertices, normals, triangles = [], [], []
    sides = 5
    for path in paths:
        first = len(vertices)
        for x, y, z in path:
            for side in range(sides):
                angle = tau * side / sides
                nx, nz = cos(angle), sin(angle)
                vertices.append((x + radius * nx, y, z + radius * nz))
                normals.append((nx, 0, nz))
        for index in range(len(path) - 1):
            for side in range(sides):
                a = first + index * sides + side
                b = first + index * sides + (side + 1) % sides
                triangles.extend(((a, a + sides, b + sides), (a, b + sides, b)))
    data.num_vertices = len(vertices)
    data.has_vertices = data.has_normals = True
    data.vertices.update_size()
    data.normals.update_size()
    for target, xyz in zip(data.vertices, vertices):
        target.x, target.y, target.z = xyz
    for target, xyz in zip(data.normals, normals):
        target.x, target.y, target.z = xyz
    data.center.y = 50
    data.radius = sqrt(max(x*x + (y-50)**2 + z*z for x,y,z in vertices))
    data.num_triangles, data.num_triangle_points = len(triangles), 3 * len(triangles)
    data.triangles.update_size()
    for target, indices in zip(data.triangles, triangles):
        target.v_1, target.v_2, target.v_3 = indices

    material = Nif.NiMaterialProperty()
    material.flags, material.alpha = 1, pulse[0][1]
    material.emissive_color.r, material.emissive_color.g, material.emissive_color.b = rgb
    alpha = material.controller = Nif.NiAlphaController()
    alpha.target = material
    alpha.flags, alpha.frequency = 12, 1.0
    alpha.start_time, alpha.stop_time = 0.0, pulse[-1][0]
    alpha.data = Nif.NiFloatData()
    group = alpha.data.data
    group.num_keys, group.interpolation = len(pulse), 1
    group.keys.update_size()
    for key, (when, opacity) in zip(group.keys, pulse):
        key.time, key.value = when, opacity

    shape.num_properties = 3
    shape.properties.update_size()
    for idx, prop in enumerate((material, blend, depth)):
        shape.properties[idx] = prop
    return shape


def write(path):
    main = [(0, 0, 0), (-1.2, 9, 0.8), (2.3, 20, -1.8), (-2.4, 31, -1.3),
            (1.1, 41, 1.4), (-0.8, 51, 2.7), (2.4, 61, -0.9), (-1.8, 74, -2.1),
            (1.1, 84, 1.3), (-0.6, 93, -0.7), (0, 100, 0)]
    branches = [
        [main[2], (3.7, 27, -1.0), (4.2, 34, 2.1), (2.8, 37, 2.7), main[4]],
        [main[5], (-3.7, 58, 3.4), (-3.2, 65, 0.6), (-4.0, 70, -0.7), main[7]],
    ]
    blend = Nif.NiAlphaProperty()
    blend.flags = 1 | (6 << 1)  # SRC_ALPHA, ONE
    depth = Nif.NiZBufferProperty()
    depth.flags = 1  # Depth test on, writes off.

    root = identity(Nif.NiNode())
    root.name = b"BTW Spellforge Arc"
    children = (
        mesh("Arc core", [main], 0.56, (.56, .80, 1.0),
             [(0, .8), (.026, 1.0), (.072, .63), (.127, .78),
              (.190, .31), (.280, 0)], blend, depth),
        mesh("Arc halo", [main], 1.95, (.10, .38, 1.0),
             [(0, .32), (.035, .51), (.113, .24), (.185, .11), (.280, 0)], blend, depth),
        mesh("Arc branches", branches, 0.26, (.23, .61, 1.0),
             [(0, .16), (.038, .65), (.092, .29), (.137, .43),
              (.196, .06), (.280, 0)], blend, depth),
    )
    root.num_children = len(children)
    root.children.update_size()
    for idx, child in enumerate(children):
        root.children[idx] = child
    file = Nif.Data(version=0x04000002)
    file.roots = [root]
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as out:
        file.write(out)

    check = Nif.Data()
    with path.open("rb") as inp:
        check.read(inp)
        assert inp.tell() == path.stat().st_size
    assert check.version == 0x04000002
    for child in check.roots[0].children:
        assert child.data.num_vertices <= 55
        assert 0 <= min(v.y for v in child.data.vertices)
        assert max(v.y for v in child.data.vertices) <= 100
        assert abs(child.properties[0].controller.stop_time - 0.280) < 1.e-5
        assert child.properties[0].controller.data.data.keys[-1].value == 0
    core = check.roots[0].children[0].data.vertices
    assert core[0].y == 0 and core[-1].y == 100


if __name__ == "__main__":
    path = Path(__file__).resolve().parents[1] / "client/Data Files/meshes/btw/lightning224/arc.nif"
    write(path)
