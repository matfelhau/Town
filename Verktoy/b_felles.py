"""Felles verktøy for Blender: former, hår og materialer. Alt lages fra bunnen, ingen ferdige modeller."""
import bpy, math, random
import numpy as np
from mathutils import Vector, Matrix, noise as mnoise
from mathutils.bvhtree import BVHTree

PI = math.pi
rnd = random.Random(7)


def srgb(h, a=1.0):
    h = h.lstrip('#')
    f = lambda c: c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return tuple(f(int(h[i:i + 2], 16) / 255) for i in (0, 2, 4)) + (a,)


def tom():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def samling(navn, skjul=False):
    s = bpy.data.collections.new(navn)
    if not skjul:
        bpy.context.scene.collection.children.link(s)
    return s


def nett(navn, v, f, mat=None, uv=None, glatt=True, sam=None, matnr=None, farge=None):
    """v: liste eller array av punkter. f: liste av flater, eller array (n, k). uv: ett par per flatehjørne"""
    me = bpy.data.meshes.new(navn)
    v = np.asarray(v, dtype=np.float32)
    if isinstance(f, np.ndarray):
        n, k = f.shape
        me.vertices.add(len(v)); me.vertices.foreach_set('co', v.ravel())
        me.loops.add(n * k); me.loops.foreach_set('vertex_index', f.astype(np.int32).ravel())
        me.polygons.add(n); me.polygons.foreach_set('loop_start', np.arange(0, n * k, k, dtype=np.int32))
        me.update(calc_edges=True)
    else:
        me.from_pydata([tuple(map(float, p)) for p in v], [], f)
    if uv is not None:
        u = me.uv_layers.new(name='UV'); u.data.foreach_set('uv', np.asarray(uv, dtype=np.float32).ravel())
    if farge is not None:
        a = me.color_attributes.new('Farge', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.asarray(farge, dtype=np.float32).ravel())
    if glatt:
        me.polygons.foreach_set('use_smooth', np.ones(len(me.polygons), dtype=bool))
    for m in (mat if isinstance(mat, (list, tuple)) else [mat]):
        if m: me.materials.append(m)
    if matnr is not None: me.polygons.foreach_set('material_index', np.asarray(matnr, dtype=np.int32))
    me.validate()
    o = bpy.data.objects.new(navn, me)
    (sam or bpy.context.scene.collection).objects.link(o)
    return o


def mod(o, slag, **k):
    m = o.modifiers.new(slag, slag)
    for a, b in k.items(): setattr(m, a, b)
    return m


def bak(o):
    """Gjør modifikatorene om til ekte form"""
    g = bpy.context.evaluated_depsgraph_get(); g.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(g))
    o.modifiers.clear(); o.data = me
    return o


def sammen(navn, objs, sam=None):
    """Slår mange objekter sammen til ett"""
    objs = [o for o in objs if o]
    for o in objs:
        if o.modifiers: bak(o)
    bpy.ops.object.select_all(action='DESELECT') if bpy.context.object else None
    with bpy.context.temp_override(active_object=objs[0], selected_editable_objects=objs, selected_objects=objs):
        bpy.ops.object.join()
    o = objs[0]; o.name = navn
    if sam:
        for c in list(o.users_collection): c.objects.unlink(o)
        sam.objects.link(o)
    return o


# ------------------------------------------------ former
def ringer(R, n=24, mat=None, navn='loft', lukk=(1, 1), sub=1, bolge=None):
    """R: (x, y, z, rx, ry[, helling om x]). Ringer oppover, satt sammen til en hud. bolge(a, i) ganges med radien"""
    v, f, uv = [], [], []
    lengde = [0.0]
    for i, r in enumerate(R):
        t = r[5] if len(r) > 5 else 0
        for k in range(n):
            a = 2 * PI * k / n; q = bolge(a, i) if bolge else 1
            x, y = math.cos(a) * r[3] * q, math.sin(a) * r[4] * q
            v.append((r[0] + x, r[1] + y * math.cos(t), r[2] + y * math.sin(t)))
        if i: lengde.append(lengde[-1] + math.dist(R[i][:3], R[i - 1][:3]) + abs(R[i][3] - R[i - 1][3]) * 0.8)
    om = 2 * PI * max(r[3] for r in R)
    for i in range(len(R) - 1):
        for k in range(n):
            f.append((i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k))
            uv += [(k / n * om, lengde[i]), ((k + 1) / n * om, lengde[i]), ((k + 1) / n * om, lengde[i + 1]), (k / n * om, lengde[i + 1])]
    for ende, i in ((0, 0), (1, len(R) - 1)):
        if lukk[ende]:
            f.append(tuple(range(i * n, i * n + n))[::1 if ende else -1]); uv += [(0, lengde[i])] * n
    o = nett(navn, v, f, mat, uv)
    if sub: mod(o, 'SUBSURF', levels=sub, render_levels=sub)
    return o


def ror(P, r, n=10, mat=None, navn='ror', flat=1.0, glatt=5, sub=0):
    """Et rør gjennom punktene med egen tykkelse i hvert punkt. flat gjør det flatt som en reim"""
    P = [Vector(p) for p in P]; r = r if isinstance(r, (list, tuple)) else [r] * len(P)
    if glatt and len(P) > 2:
        Q, S = [], []
        for i in range(len(P) - 1):
            a, b, c, d = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
            for k in range(glatt):
                t = k / glatt
                Q.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)); S.append(r[i] + (r[i + 1] - r[i]) * t)
        P, r = Q + [P[-1]], S + [r[-1]]
    v, f, uv, L = [], [], [], 0; opp = Vector((0.03, 0.02, 1))
    X = None; Ls = []
    for i, p in enumerate(P):
        d = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized()
        if X is None: X = d.cross(opp if abs(d.z) < 0.95 else Vector((1, 0.1, 0))).normalized()
        else: X = (X - d * X.dot(d)).normalized()
        Y = d.cross(X)
        if i: L += (p - P[i - 1]).length
        Ls.append(L)
        for k in range(n):
            a = 2 * PI * k / n; v.append(p + X * math.cos(a) * r[i] + Y * math.sin(a) * r[i] * flat)
    om = 2 * PI * max(r)
    for i in range(len(P) - 1):
        for k in range(n):
            f.append((i * n + k, i * n + (k + 1) % n, (i + 1) * n + (k + 1) % n, (i + 1) * n + k)); uv += [(k / n * om, Ls[i]), ((k + 1) / n * om, Ls[i]), ((k + 1) / n * om, Ls[i + 1]), (k / n * om, Ls[i + 1])]
    f.append(tuple(range(n))[::-1]); f.append(tuple(range((len(P) - 1) * n, len(P) * n))); uv += [(0, 0)] * (2 * n)
    o = nett(navn, v, f, mat, uv)
    if sub: mod(o, 'SUBSURF', levels=sub, render_levels=sub)
    return o


def kule(p, r, mat=None, n=24, m=16, navn='kule', f=None, rot=None):
    r = r if isinstance(r, (list, tuple)) else (r, r, r); v, fl, uv = [], [], []
    for j in range(m + 1):
        for i in range(n):
            a, b = 2 * PI * i / n, PI * j / m - PI / 2
            q = Vector((math.cos(a) * math.cos(b), math.sin(a) * math.cos(b), math.sin(b)))
            s = f(q) if f else 1; w = Vector((q.x * r[0] * s, q.y * r[1] * s, q.z * r[2] * s))
            if rot: w = rot @ w
            v.append(Vector(p) + w)
    for j in range(m):
        for i in range(n):
            fl.append((j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)); uv += [(i / n, j / m), ((i + 1) / n, j / m), ((i + 1) / n, (j + 1) / m), (i / n, (j + 1) / m)]
    return nett(navn, v, fl, mat, uv)


def torus(p, R, r, mat, rot=None, n=36, m=10, sy=1):
    v, f = [], []
    for i in range(n):
        for j in range(m):
            a, b = 2 * PI * i / n, 2 * PI * j / m; w = Vector((math.cos(a) * (R + r * math.cos(b)), math.sin(a) * (R + r * math.cos(b)) * sy, r * math.sin(b)))
            v.append(Vector(p) + (rot @ w if rot else w)); f.append((i * m + j, ((i + 1) % n) * m + j, ((i + 1) % n) * m + (j + 1) % m, i * m + (j + 1) % m))
    return nett('torus', v, f, mat)


def eske(p, s, mat, rot=None, kant=0.008):
    v = [Vector((x * s[0] / 2, y * s[1] / 2, z * s[2] / 2)) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]
    v = [Vector(p) + (rot @ q if rot else q) for q in v]
    f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]; uv = []
    ak = [(1, 2), (1, 2), (0, 2), (0, 2), (0, 1), (0, 1)]
    for q, (a, b) in zip(f, ak):
        a, b = (a, b) if s[a] >= s[b] else (b, a)
        for i in q:
            w = ((i >> 2) & 1, (i >> 1) & 1, i & 1); uv.append((w[a] * s[a] / 2, w[b] * s[b] / 2))
    o = nett('eske', v, f, mat, uv, glatt=False)
    if kant: mod(o, 'BEVEL', width=kant, segments=2)
    return o


def lokker(L, mat, n=6, navn='haar'):
    """Hår som mange spisse lokker. L: liste av (punkter, tykkelse[, spiss])"""
    V, F, UV = [], [], []
    for l in L:
        P, r = l[0], l[1]; sp = l[2] if len(l) > 2 else 0.12
        P = [Vector(p) for p in P]; k0 = len(V); X = None; m = len(P)
        for i, p in enumerate(P):
            d = (P[min(i + 1, m - 1)] - P[max(i - 1, 0)]); d = d.normalized() if d.length > 1e-6 else Vector((0, 0, 1))
            if X is None: X = d.cross(Vector((0.2, 0.3, 1))).normalized()
            else: X = (X - d * X.dot(d)).normalized()
            Y = d.cross(X); t = i / (m - 1); w = r * (min(1, 0.55 + t * 1.8) if t < 0.3 else 1) * (1 - (1 - sp) * max(0, (t - 0.45) / 0.55) ** 1.3)
            for k in range(n):
                a = 2 * PI * k / n; V.append(p + X * math.cos(a) * w + Y * math.sin(a) * w * 0.8)
        for i in range(m - 1):
            for k in range(n):
                F.append((k0 + i * n + k, k0 + i * n + (k + 1) % n, k0 + (i + 1) * n + (k + 1) % n, k0 + (i + 1) * n + k)); UV += [(k / n, i / m), ((k + 1) / n, i / m), ((k + 1) / n, (i + 1) / m), (k / n, (i + 1) / m)]
    return nett(navn, V, np.array(F), mat, UV)


# ------------------------------------------------ materialer
class Nt:
    def __init__(s, navn):
        s.m = bpy.data.materials.new(navn); s.m.use_nodes = True; s.t = s.m.node_tree; s.t.nodes.clear()
        s.ut = s.t.nodes.new('ShaderNodeOutputMaterial'); s.b = s.t.nodes.new('ShaderNodeBsdfPrincipled'); s.t.links.new(s.b.outputs[0], s.ut.inputs[0])

    def n(s, slag, inn=None, **k):
        q = s.t.nodes.new('ShaderNode' + slag)
        for a, b in k.items(): setattr(q, a, b)
        for a, b in (inn or {}).items(): s.sett(q.inputs[a], b)
        return q

    def sett(s, inn, v):
        if hasattr(v, 'is_output'): s.t.links.new(v, inn)
        else: inn.default_value = v

    def p(s, **k):
        for a, b in k.items(): s.sett(s.b.inputs[a.replace('_', ' ')], b)

    def ma(s, op, a, b=0.0, c=None):
        q = s.n('Math', operation=op); s.sett(q.inputs[0], a); s.sett(q.inputs[1], b)
        if c is not None: s.sett(q.inputs[2], c)
        return q.outputs[0]

    def uv(s, sx=1, sy=1, objekt=False):
        q = s.n('TexCoord'); m = s.n('Mapping'); s.t.links.new(q.outputs['Object' if objekt else 'UV'], m.inputs[0]); m.inputs['Scale'].default_value = (sx, sy, sx if objekt else 1); return m.outputs[0]

    def stoy(s, vec, sk=5.0, det=4.0, ru=0.55, forv=0.0): return s.n('TexNoise', {'Vector': vec, 'Scale': sk, 'Detail': det, 'Roughness': ru, 'Distortion': forv}).outputs[0]

    def ramp(s, fac, *st):
        q = s.n('ValToRGB'); s.sett(q.inputs[0], fac); e = q.color_ramp.elements
        while len(e) < len(st): e.new(0.5)
        for x, (pos, f) in zip(e, st): x.position = pos; x.color = srgb(f) if isinstance(f, str) else (f, f, f, 1)
        return q.outputs[0]

    def bland(s, fac, a, b, slag='MIX'):
        q = s.n('Mix', data_type='RGBA', blend_type=slag); s.sett(q.inputs[0], fac); s.sett(q.inputs[6], srgb(a) if isinstance(a, str) else a); s.sett(q.inputs[7], srgb(b) if isinstance(b, str) else b); return q.outputs[2]

    def bump(s, h, styrke=0.4, avst=0.01): s.p(Normal=s.n('Bump', {'Height': h, 'Strength': styrke, 'Distance': avst}).outputs[0])

    def oy(s): return s.n('NewGeometry').outputs['Random Per Island']


MAT = {}


def mat(navn, f):
    if navn not in MAT: k = Nt(navn); f(k); MAT[navn] = k.m
    return MAT[navn]


def skift(h, l):
    """Lysere eller mørkere utgave av en farge"""
    c = [int(h[i:i + 2], 16) for i in (1, 3, 5)]; return '#' + ''.join('%02x' % max(0, min(255, int(v * l if l < 1 else v + (255 - v) * (l - 1)))) for v in c)


def hud(farge):
    def f(n):
        a = n.n('VertexColor', layer_name='Farge').outputs[0]; o = n.uv(1, 1, True)
        g = n.stoy(o, 60, 3); b = n.bland(a, farge, n.bland(0.62, farge, '#d8453c')); n.p(Base_Color=n.bland(n.ma('MULTIPLY', g, 0.25), b, skift(farge, 0.72)), Roughness=0.48, Subsurface_Weight=0.22, Subsurface_Radius=(0.03, 0.012, 0.006), Specular_IOR_Level=0.4); n.bump(n.stoy(o, 240, 2), 0.12, 0.002)
    return mat('hud' + farge, f)


def haarmat(farge):
    def f(n):
        i = n.oy(); u = n.uv(5, 0.5); g = n.stoy(u, 6, 3); n.p(Base_Color=n.bland(g, n.ramp(i, (0, skift(farge, 0.62)), (0.6, farge), (1, skift(farge, 1.22))), skift(farge, 0.55)), Roughness=0.42, Specular_IOR_Level=0.5, Sheen_Weight=0.2); n.bump(g, 0.5, 0.004)
    return mat('haar' + farge, f)


def stoff(farge, slag='lin', to=None):
    """lin, strikk, rute, denim, laer, ull, stripe, straa, flekk"""
    def f(n):
        u = n.uv(); s = n.n('SeparateXYZ', {'Vector': u}); x, y = s.outputs[0], s.outputs[1]; o = n.uv(1, 1, True); skitt = n.stoy(o, 7, 5); base = srgb(farge); h = None; ru = 0.85
        S = lambda v, k, fas=0.0: n.ma('SINE', n.ma('MULTIPLY_ADD', v, k, fas))
        if slag in ('lin', 'denim', 'rute', 'flekk'):
            h = n.ma('ADD', S(x, 1500), S(y, 1500)); rynke = n.stoy(o, 9, 3, 0.5, 0.8)
            if slag == 'denim': base = n.bland(n.ma('MULTIPLY', n.stoy(n.uv(160, 30), 1, 2), 0.7), farge, skift(farge, 1.5))
            if slag == 'rute':
                k = to or skift(farge, 0.3); a = n.ma('GREATER_THAN', S(x, 52), 0.1); b = n.ma('GREATER_THAN', S(y, 52), 0.1); base = n.bland(n.ma('MULTIPLY', n.ma('ADD', a, b), 0.42), farge, k); t = n.ma('GREATER_THAN', S(x, 52, 1.6), 0.985); t2 = n.ma('GREATER_THAN', S(y, 52, 1.6), 0.985); base = n.bland(n.ma('MULTIPLY', n.ma('MAXIMUM', t, t2), 0.7), base, '#f0d9a0')
            h = n.ma('ADD', n.ma('MULTIPLY', h, 0.05), n.ma('MULTIPLY', rynke, 2.2))
        if slag in ('strikk', 'stripe'):
            z = n.ma('ABSOLUTE', S(x, 210)); m = n.ma('ABSOLUTE', n.ma('SINE', n.ma('ADD', n.ma('MULTIPLY', y, 260), n.ma('MULTIPLY', z, 1.5)))); h = n.ma('MULTIPLY', n.ma('ADD', z, m), 0.7)
            if slag == 'stripe': base = n.bland(n.ma('GREATER_THAN', S(y, 62), 0.0), farge, to or '#f2e6cc')
            base = n.bland(n.ma('MULTIPLY', n.ma('SUBTRACT', 1.0, z), 0.5), base, (0.02, 0.015, 0.02, 1))
        if slag == 'laer': h = n.ma('ADD', n.stoy(o, 90, 5), n.ma('MULTIPLY', n.stoy(o, 14, 4, 0.6, 1.2), 1.6)); base = n.bland(n.stoy(o, 12, 6), skift(farge, 0.6), skift(farge, 1.2)); ru = 0.5
        if slag == 'ull': h = n.n('TexVoronoi', {'Vector': o, 'Scale': 34.0}).outputs[0]; base = n.bland(h, skift(farge, 0.62), farge)
        if slag == 'straa': w = S(y, 420); v = S(x, 330, 0.0); h = n.ma('ADD', n.ma('MULTIPLY', w, 0.8), n.ma('MULTIPLY', v, 0.5)); base = n.bland(n.stoy(n.uv(30, 160), 1, 3), skift(farge, 0.55), skift(farge, 1.25)); ru = 0.6
        n.p(Base_Color=n.bland(n.ma('MULTIPLY', n.ramp(skitt, (0.45, 0.0), (0.75, 1.0)), 0.35), base, skift(farge, 0.45)), Roughness=ru, Sheen_Weight=0.35 if slag != 'laer' else 0.0, Sheen_Roughness=0.5); n.bump(h, 0.75, 0.005)
    return mat('stoff' + farge + slag, f)


def metall(farge, ru=0.35, irr=None):
    def f(n):
        o = n.uv(1, 1, True); g = n.stoy(o, 9, 8, 0.65); a = n.ramp(g, (0.35, skift(farge, 0.5)), (0.65, farge)); m = 1.0
        if irr: k = n.ramp(n.stoy(o, 5, 8, 0.7, 0.6), (0.42, 0.0), (0.56, 1.0)); a = n.bland(k, a, n.bland(g, irr, skift(irr, 0.6))); m = n.ma('SUBTRACT', 1.0, k)
        n.p(Base_Color=a, Metallic=m, Roughness=n.ma('MULTIPLY_ADD', g, 0.45, ru - 0.15)); n.bump(g, 0.25, 0.004)
    return mat('metall' + farge + str(irr), f)


def enkel(farge, ru=0.5, glod=0.0, **k):
    def f(n):
        n.p(Base_Color=srgb(farge), Roughness=ru, **k)
        if glod: n.p(Emission_Color=srgb(farge), Emission_Strength=glod)
    return mat('enkel' + farge + str(glod) + str(ru), f)


def tre_mat(farge='#8a5a36', navn='tre', planker=0, loddrett=False, slitt=0.4):
    """Tre langs U. planker: antall bord per UV-enhet på tvers"""
    def f(n):
        s = n.n('SeparateXYZ', {'Vector': n.uv()}); x, y = s.outputs[0], s.outputs[1]
        if loddrett: x, y = y, x
        i = n.oy(); k = i; h = 0.0
        if planker:
            q = n.ma('MULTIPLY', y, planker); k = n.n('TexWhiteNoise', {'W': n.ma('ADD', n.ma('FLOOR', q), n.ma('MULTIPLY', i, 91.0))}, noise_dimensions='1D').outputs[0]; e = n.ma('ABSOLUTE', n.ma('SUBTRACT', n.ma('FRACT', q), 0.5)); h = n.ramp(e, (0.44, 1.0), (0.49, 0.0))
        v = n.n('CombineXYZ', {0: n.ma('MULTIPLY_ADD', x, 2.2, n.ma('MULTIPLY', k, 37.0)), 1: n.ma('MULTIPLY', y, 34), 2: n.ma('MULTIPLY', k, 19.0)}).outputs[0]
        aar = n.stoy(v, 1.0, 7, 0.62, 1.1); fin = n.stoy(n.n('CombineXYZ', {0: n.ma('MULTIPLY', x, 9), 1: n.ma('MULTIPLY', y, 230), 2: k}).outputs[0], 1, 3); g = n.ma('MULTIPLY_ADD', fin, 0.35, n.ma('MULTIPLY', aar, 0.75))
        c = n.ramp(g, (0.34, skift(farge, 0.38)), (0.5, farge), (0.72, skift(farge, 1.3))); c = n.bland(n.ma('MULTIPLY', k, 0.45), c, skift(farge, 0.5)); c = n.bland(n.ma('MULTIPLY', n.ramp(n.stoy(n.uv(1, 1, True), 1.3, 6), (0.45, 0.0), (0.7, 1.0)), slitt), c, '#8b8578')
        if planker: c = n.bland(h, '#1a0f0b', c); hh = n.ma('ADD', n.ma('MULTIPLY', h, 1.5), n.ma('MULTIPLY', g, 0.6))
        else: hh = g
        n.p(Base_Color=c, Roughness=0.72, Specular_IOR_Level=0.3); n.bump(hh, 0.6, 0.012)
    return mat(navn, f)
