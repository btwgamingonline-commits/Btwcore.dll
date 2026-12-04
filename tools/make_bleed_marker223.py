"""Build the overhead droplet for TES3MP's Morrowind NIF reader."""
from pathlib import Path
import time

if not hasattr(time, "clock"):
    time.clock = time.perf_counter

from PIL import Image, ImageDraw
from pyffi.formats.nif import NifFormat as Nif


def identity(node):
    node.scale = 1.0
    node.rotation.m_11 = node.rotation.m_22 = node.rotation.m_33 = 1.0
    return node


def build(data_path):
    model = data_path / "meshes/btw/skillfx101/bleed_overhead223.nif"
    texture = data_path / "textures/btw/skillfx101/bleed_overhead223.tga"
    model.parent.mkdir(parents=True, exist_ok=True)
    texture.parent.mkdir(parents=True, exist_ok=True)

    pixels = Image.new("RGBA", (128, 128))
    draw = ImageDraw.Draw(pixels)
    draw.polygon([(64, 9), (40, 47), (26, 76), (24, 91), (31, 106),
                  (44, 117), (64, 123), (84, 117), (97, 106),
                  (104, 91), (102, 76), (88, 47)], fill=(99, 16, 23, 245))
    draw.ellipse((32, 57, 96, 114), fill=(177, 30, 37, 245))
    draw.ellipse((42, 65, 55, 92), fill=(252, 119, 108, 245))
    pixels.resize((32, 32), Image.Resampling.LANCZOS).save(texture)

    file = Nif.Data(version=0x04000002)
    root, billboard, shape = (identity(node()) for node in
                             (Nif.NiNode, Nif.NiBillboardNode, Nif.NiTriShape))
    root.name = b"BTW Bleeding"
    root.flags = billboard.flags = shape.flags = 14
    for parent, child in ((root, billboard), (billboard, shape)):
        parent.num_children = 1
        parent.children.update_size()
        parent.children[0] = child
    quad = Nif.NiTriShapeData()
    shape.data = quad
    quad.num_vertices, quad.has_vertices = 4, True
    quad.vertices.update_size()
    for vertex, (x, y) in zip(quad.vertices, [(-4, -5), (4, -5), (4, 5), (-4, 5)]):
        vertex.x, vertex.y, vertex.z = x, y, 0
    quad.radius = 6.5
    quad.num_uv_sets, quad.has_uv = 1, True
    quad.uv_sets.update_size()
    for uv, (u, v) in zip(quad.uv_sets[0], [(0, 1), (1, 1), (1, 0), (0, 0)]):
        uv.u, uv.v = u, v
    quad.num_triangles, quad.num_triangle_points = 4, 12
    quad.triangles.update_size()
    for triangle, indices in zip(quad.triangles, [(0, 1, 2), (0, 2, 3), (2, 1, 0), (3, 2, 0)]):
        triangle.v_1, triangle.v_2, triangle.v_3 = indices
    material = Nif.NiMaterialProperty()
    material.flags, material.alpha = 1, 1.0
    for color in (material.ambient_color, material.diffuse_color, material.emissive_color):
        color.r = color.g = color.b = 1.0
    source = Nif.NiSourceTexture()
    source.use_external, source.is_static = 1, 1
    source.file_name = b"textures\\btw\\skillfx101\\bleed_overhead223.tga"
    mapping = Nif.NiTexturingProperty()
    mapping.flags, mapping.apply_mode, mapping.texture_count = 1, 2, 7
    mapping.has_base_texture = True
    mapping.base_texture.source = source
    mapping.base_texture.clamp_mode, mapping.base_texture.filter_mode = 3, 2
    alpha = Nif.NiAlphaProperty()
    alpha.flags, alpha.threshold = 4845, 32
    shape.num_properties = 3
    shape.properties.update_size()
    for index, prop in enumerate((material, mapping, alpha)):
        shape.properties[index] = prop

    file.roots = [root]
    with model.open("wb") as stream:
        file.write(stream)
    check = Nif.Data()
    with model.open("rb") as stream:
        check.read(stream)
    assert check.version == 0x04000002
    assert check.roots[0].children[0].children[0].data.num_vertices == 4


if __name__ == "__main__":
    build(Path(__file__).resolve().parents[1] / "client" / "Data Files")
