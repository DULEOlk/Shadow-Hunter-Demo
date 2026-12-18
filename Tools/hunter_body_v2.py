import bpy as b
from math import sin, cos, pi, tau
from pathlib import Path
from mathutils import Vector

# A more faithful pass on the Shadow Hunter concept.  Dimensions are authored in
# centimetres and converted once at mesh creation time.
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / '美术素材' / 'Hunter'
OUT.mkdir(exist_ok=True)

b.ops.wm.read_factory_settings(use_empty=True)
b.context.scene.unit_settings.system = 'METRIC'
b.context.scene.unit_settings.scale_length = 0.01

parts = []


def material(name, color, metallic=0.0, roughness=0.45, coat=0.0, emission=None):
    m = b.data.materials.new(name)
    m.diffuse_color = (*color, 1.0)
    m.use_nodes = True
    p = m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value = (*color, 1.0)
    p.inputs['Metallic'].default_value = metallic
    p.inputs['Roughness'].default_value = roughness
    if 'Coat Weight' in p.inputs:
        p.inputs['Coat Weight'].default_value = coat
    if emission:
        p.inputs['Emission Color'].default_value = (*emission, 1.0)
        p.inputs['Emission Strength'].default_value = 1.5
    return m


coat = material('Charcoal', (0.012, 0.010, 0.014), 0.18, 0.30, 0.18)
coat_edge = material('Lapel', (0.032, 0.028, 0.037), 0.24, 0.34, 0.15)
leather = material('Patina', (0.006, 0.005, 0.008), 0.34, 0.27, 0.28)
shadow = material('Shadow', (0.002, 0.001, 0.005), 0.34, 0.24, 0.40)
violet = material('Veins', (0.12, 0.008, 0.28), 0.20, 0.22, 0.20, (0.08, 0.0, 0.18))
lining = material('Wine', (0.10, 0.006, 0.022), 0.05, 0.33)
brass = material('AntiqueBrass', (0.38, 0.16, 0.035), 0.84, 0.22)
steel = material('Gunmetal', (0.055, 0.052, 0.065), 0.86, 0.24)
silver = material('HonedSilver', (0.42, 0.41, 0.39), 0.93, 0.17)
skin_void = material('Void', (0.0004, 0.00025, 0.0008), 0.0, 0.93)


def finish(o, mat, bevel=0.0, smooth=True):
    o.data.materials.append(mat)
    if bevel:
        mod = o.modifiers.new('Tailored edge', 'BEVEL')
        mod.width = bevel * 0.01
        mod.segments = 3
        mod.limit_method = 'ANGLE'
        b.context.view_layer.objects.active = o
        b.ops.object.modifier_apply(modifier=mod.name)
    if smooth and hasattr(o.data, 'polygons'):
        for p in o.data.polygons:
            p.use_smooth = True
    parts.append(o)
    return o


def cube(name, loc, dims, mat, bevel=0.0, rotation=None):
    b.ops.mesh.primitive_cube_add(location=tuple(v * 0.01 for v in loc))
    o = b.context.object
    o.name = name
    o.dimensions = tuple(v * 0.01 for v in dims)
    if rotation:
        o.rotation_euler = rotation
    b.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(o, mat, bevel, False)


def sphere(name, loc, scale, mat, segments=24, rings=16):
    b.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=rings, location=tuple(v * 0.01 for v in loc))
    o = b.context.object
    o.name = name
    o.scale = tuple(v * 0.01 for v in scale)
    b.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(o, mat, 0.0, True)


def cylinder(name, loc, radius, depth, mat, vertices=24, rotation=None, bevel=0.0):
    b.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius * 0.01, depth=depth * 0.01, location=tuple(v * 0.01 for v in loc))
    o = b.context.object
    o.name = name
    if rotation:
        o.rotation_euler = rotation
    return finish(o, mat, bevel, True)


def cone_between(name, a, c, r1, r2, mat, vertices=20, bevel=0.0):
    a, c = Vector(a), Vector(c)
    delta = c - a
    mid = (a + c) * 0.5
    b.ops.mesh.primitive_cone_add(vertices=vertices, radius1=r1 * 0.01, radius2=r2 * 0.01, depth=delta.length * 0.01, location=mid * 0.01)
    o = b.context.object
    o.name = name
    o.rotation_euler = delta.to_track_quat('Z', 'Y').to_euler()
    return finish(o, mat, bevel, True)


def torus(name, loc, major, minor, mat, rotation=None):
    b.ops.mesh.primitive_torus_add(major_radius=major * 0.01, minor_radius=minor * 0.01, major_segments=40, minor_segments=10, location=tuple(v * 0.01 for v in loc))
    o = b.context.object
    o.name = name
    if rotation:
        o.rotation_euler = rotation
    return finish(o, mat, 0.0, True)


def frustum(name, z0, z1, w0, d0, w1, d1, y, mat):
    # A softly tapered, closed tailored block.
    V = []
    for z, w, d in [(z0, w0, d0), (z1, w1, d1)]:
        V.extend([(-w, y - d, z), (w, y - d, z), (w, y + d, z), (-w, y + d, z)])
    F = [(0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    me = b.data.meshes.new(name)
    me.from_pydata([tuple(v * 0.01 for v in p) for p in V], [], F)
    me.update()
    o = b.data.objects.new(name, me)
    b.context.collection.objects.link(o)
    return finish(o, mat, 1.2, True)


def panel(name, points, thickness, mat, bevel=0.0):
    # Extruded polygon. Points are in cm, front is the negative-y side.
    n = len(points)
    V = [(x * 0.01, y * 0.01, z * 0.01) for x, y, z in points]
    V += [(x * 0.01, (y + thickness) * 0.01, z * 0.01) for x, y, z in points]
    F = [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    for i in range(n):
        j = (i + 1) % n
        F.append((i, j, n + j, n + i))
    me = b.data.meshes.new(name)
    me.from_pydata(V, [], F)
    me.update()
    o = b.data.objects.new(name, me)
    b.context.collection.objects.link(o)
    return finish(o, mat, bevel, True)


def tail(side, mat, yoff=0.0, name='Tail'):
    s = float(side)
    # Inner edge stays narrow so the centre split reads clearly in silhouette.
    rows = [
        (112, 6, 25, -5.0 + yoff, 1.6),
        (100, 8, 29, -2.0 + yoff, 1.7),
        (78, 10, 33, 0.8 + yoff, 1.8),
        (52, 9, 37, 2.5 + yoff, 1.7),
        (27, 8, 41, 3.8 + yoff, 1.5),
    ]
    V = []
    for z, inner, outer, y, depth in rows:
        V.extend([(s * inner, y, z), (s * outer, y + 0.8 * sin(z * 0.09), z)])
        V.extend([(s * inner, y + depth, z), (s * outer, y + depth, z)])
    F = []
    for r in range(len(rows) - 1):
        a = r * 4
        c = (r + 1) * 4
        F.extend([(a, a + 1, c + 1, c), (a + 2, c + 2, c + 3, a + 3), (a, c, c + 2, a + 2), (a + 1, a + 3, c + 3, c + 1)])
    me = b.data.meshes.new(name)
    me.from_pydata([(x * 0.01, y * 0.01, z * 0.01) for x, y, z in V], [], F)
    me.update()
    o = b.data.objects.new(name, me)
    b.context.collection.objects.link(o)
    return finish(o, mat, 0.7, True)


# Feet, trousers and boots.
for s in (-1, 1):
    x = s * 10.5
    frustum('Trousers', 34, 102, 7.0, 6.2, 8.2, 7.0, 0.0, leather)
    cylinder('Boot shaft', (x, -0.5, 19), 6.2, 28, leather, 24, bevel=1.0)
    sphere('Boot toe', (x, -6.2, 5.5), (7.0, 10.0, 5.0), leather)
    cube('Boot sole', (x, -6.2, 1.8), (14.5, 21, 2.4), steel, bevel=1.0)
    for z in (12, 18, 24):
        torus('Boot welt', (x, -0.5, z), 6.1, 0.35, brass, rotation=(pi / 2, 0, 0))

# Long split coat and wine-red lining behind it.
tail(-1, coat, 0.0, 'Coat tail L')
tail(1, coat, 0.0, 'Coat tail R')
tail(-1, lining, 1.7, 'Lining L')
tail(1, lining, 1.7, 'Lining R')

# Torso, waistcoat and front construction.
frustum('Long coat torso', 104, 143, 17.5, 7.0, 24.0, 9.5, 0.0, coat)
panel('Waistcoat', [(-13, -9.3, 108), (13, -9.3, 108), (12, -9.5, 137), (-12, -9.5, 137)], 1.1, leather, 0.6)
panel('Left lapel', [(-2, -10.4, 140), (-16, -10.0, 137), (-9, -10.1, 123), (-2, -10.2, 130)], 0.8, coat_edge, 0.5)
panel('Right lapel', [(2, -10.4, 140), (16, -10.0, 137), (9, -10.1, 123), (2, -10.2, 130)], 0.8, coat_edge, 0.5)
panel('Tie', [(-2.1, -10.8, 138), (2.1, -10.8, 138), (2.7, -10.8, 122), (0, -10.9, 118), (-2.7, -10.8, 122)], 0.8, lining, 0.35)
for z in (116, 124, 132):
    sphere('Brass button', (0, -10.8, z), (1.0, 0.6, 1.0), brass, 16, 10)

# Belt and hardware.
cube('Belt front', (0, -8.7, 105), (39, 3.0, 5.0), leather, 0.8)
cube('Belt buckle', (0, -10.5, 105), (8.0, 1.5, 6.5), brass, 0.6)
cube('Buckle inset', (0, -11.3, 105), (4.2, 0.8, 2.8), leather, 0.3)
for x in (-17, 17):
    cube('Belt keeper', (x, -10.0, 105), (2.0, 1.0, 6.0), brass, 0.25)

# Shoulder mantle and a high split collar.
panel('Mantle L', [(-4, 1.0, 144), (-19, 1.4, 143), (-30, 0.8, 140), (-35, -0.8, 136), (-29, -3.5, 133), (-21, -4.6, 134), (-9, -5.6, 148)], 2.0, coat_edge, 0.8)
panel('Mantle R', [(4, 1.0, 144), (19, 1.4, 143), (30, 0.8, 140), (35, -0.8, 136), (29, -3.5, 133), (21, -4.6, 134), (9, -5.6, 148)], 2.0, coat_edge, 0.8)
panel('High collar L', [(-8, -1.0, 147), (-18, -2.0, 153), (-15, -5.0, 160), (-5, -5.8, 154)], 1.4, leather, 0.7)
panel('High collar R', [(8, -1.0, 147), (18, -2.0, 153), (15, -5.0, 160), (5, -5.8, 154)], 1.4, leather, 0.7)

# Arms.  The left arm is deliberately corrupted with a glossy shadow wrap.
for s in (-1, 1):
    shoulder = (s * 23, 0.0, 137)
    elbow = (s * 31, -1.0, 111)
    wrist = (s * 35, -3.0, 91)
    arm_mat = shadow if s < 0 else leather
    cone_between('Upper sleeve', shoulder, elbow, 8.0, 6.2, coat, 24, 0.7)
    cone_between('Lower sleeve', elbow, wrist, 6.0, 4.8, arm_mat, 24, 0.7)
    for t in (0.2, 0.48, 0.76):
        a = Vector(elbow).lerp(Vector(wrist), t)
        cone_between('Sleeve strap', a - Vector((s * 1.1, 0, 1.5)), a + Vector((s * 1.1, 0, 1.5)), 4.95, 4.95, coat_edge, 18, 0.3)
    hand = (s * 36, -4.0, 82)
    sphere('Glove palm', hand, (5.7, 4.2, 8.2), arm_mat)
    for i in range(4):
        spread = (i - 1.5) * 2.0
        p0 = (s * (36 + spread), -5.0, 79)
        p1 = (s * (37 + spread * 1.2), -6.0, 72 - abs(spread) * 0.7)
        cone_between('Claw finger', p0, p1, 1.8, 0.8, arm_mat, 14, 0.2)
        if s < 0:
            cone_between('Shadow drip', p1, (p1[0], p1[1] - 0.4, p1[2] - 5.0 - i * 0.8), 0.55, 0.08, shadow, 10, 0.1)
    if s < 0:
        for i in range(4):
            x = s * (32.3 + i * 1.8)
            cone_between('Violet vein', (x, -7.0, 105 - i * 2), (x + s * 1.0, -7.1, 91 - i * 2), 0.7, 0.3, violet, 10, 0.1)

# Neck and faceless head.
cylinder('Neck', (0, 0.0, 153), 7.0, 13, leather, 24, bevel=0.8)
sphere('Faceless head', (0, 0.0, 163), (10.4, 8.5, 13.8), skin_void)

# Fedora with a broad brim, crown, band and brass clasp.
cylinder('Hat brim', (0, 0, 177), 20.5, 2.2, leather, 48, bevel=1.1)
cylinder('Hat crown', (0, 0, 183), 11.2, 12.0, leather, 40, bevel=1.2)
cylinder('Hat crown top', (0, 0, 189), 9.3, 2.0, leather, 40, bevel=0.8)
torus('Hat band', (0, -0.1, 178.8), 11.3, 1.0, lining)
cube('Hat clasp', (10.4, -1.5, 179), (2.6, 1.2, 3.1), brass, 0.35)
cube('Hat clasp inset', (10.4, -2.2, 179), (1.0, 0.5, 1.4), leather, 0.1)

# Shoulder stitching and coat seams.
for s in (-1, 1):
    cone_between('Shoulder seam', (s * 8, -6.5, 146), (s * 24, -5.0, 140), 0.42, 0.30, coat_edge, 10)
    cone_between('Side seam', (s * 18, -8.3, 108), (s * 31, 1.8, 48), 0.32, 0.2, coat_edge, 10)
# The chain is a visibly separate brass accent across the vest.
chain_points = [(-7, -11.0, 130), (-4.5, -11.8, 126), (0, -12.2, 124), (4.5, -11.8, 126), (7, -11.0, 130)]
for a, c in zip(chain_points, chain_points[1:]):
    cone_between('Pocket chain', a, c, 0.36, 0.36, brass, 10)

# Join the authored pieces into one deformable body object for the existing Manny rig.
b.ops.object.select_all(action='DESELECT')
for o in parts:
    o.select_set(True)
b.context.view_layer.objects.active = parts[0]
b.ops.object.join()
body = b.context.object
body.name = 'Hunter_A_Prototype'
b.ops.object.transform_apply(location=True, rotation=True, scale=True)
b.ops.object.mode_set(mode='EDIT')
b.ops.mesh.select_all(action='SELECT')
b.ops.mesh.remove_doubles(threshold=0.00001)
b.ops.mesh.normals_make_consistent(inside=False)
b.ops.uv.smart_project(island_margin=0.002)
b.ops.object.mode_set(mode='OBJECT')

# Studio render for quick review.
scene = b.context.scene
scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x = 720
scene.render.resolution_y = 900
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.film_transparent = False
world = b.data.worlds.new('Shadow Hunter Studio')
world.color = (0.012, 0.010, 0.016)
scene.world = world
for loc, energy, size, color in [((-180, -260, 280), 980, 180, (0.62, 0.68, 1.0)), ((180, -140, 210), 180, 150, (1.0, 0.20, 0.14)), ((0, 90, 250), 380, 120, (0.45, 0.16, 1.0))]:
    b.ops.object.light_add(type='AREA', location=tuple(v * 0.01 for v in loc))
    l = b.context.object
    l.data.energy = energy
    l.data.shape = 'DISK'
    l.data.size = size * 0.01
    l.data.color = color
    l.rotation_euler = (Vector((0, 0, 1.05)) - l.location).to_track_quat('-Z', 'Y').to_euler()
b.ops.mesh.primitive_plane_add(size=8, location=(0, 0, -0.5))
floor = b.context.object
floor.data.materials.append(material('StudioFloor', (0.008, 0.007, 0.011), 0.0, 0.55))
b.ops.object.camera_add(location=(215 * 0.01, -475 * 0.01, 180 * 0.01))
cam = b.context.object
cam.rotation_euler = (Vector((0, 0, 1.02)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
cam.data.lens = 68
scene.camera = cam
scene.render.filepath = str(OUT / 'Hunter_A_Prototype.png')

# Save source and exports.
b.ops.wm.save_as_mainfile(filepath=str(OUT / 'Hunter_A_Prototype.blend'))
b.ops.object.select_all(action='DESELECT')
body.select_set(True)
b.context.view_layer.objects.active = body
b.ops.export_scene.fbx(filepath=str(OUT / 'Hunter_A_Prototype.fbx'), use_selection=True, apply_scale_options='FBX_SCALE_UNITS')
b.ops.export_scene.gltf(filepath=str(OUT / 'Hunter_A_Prototype.glb'), use_selection=True)
b.ops.render.render(write_still=True)
print('HUNTER_V2', body.dimensions[:], len(body.data.polygons))
