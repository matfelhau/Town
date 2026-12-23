"""Folkene i full 3D. Hver person bygges av kropp, ansikt, hår og klær, så alle får eget uttrykk. Ser mot -Y."""
from b_felles import *


def felt(o, hudf, kinn=1.0):
    """Rødme på kinn, nese og ører"""
    me = o.data; n = len(me.vertices); co = np.empty(n * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); r = np.zeros(n)
    for p, s, w in kinn: r += w * np.exp(-((co - np.array(p)) ** 2).sum(1) / s ** 2)
    f = np.ones((n, 4), np.float32); f[:, :3] = np.clip(r, 0, 1)[:, None]
    a = me.color_attributes.new('Farge', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', f.ravel())


def hand(p, d, tommel, hudm, r=1.0, grep=0.9):
    """Hånd i p. d peker ut av ermet, tommel peker der tommelen er. grep krummer fingrene"""
    p, d = Vector(p), Vector(d).normalized(); t = Vector(tommel); t = (t - d * t.dot(d)).normalized(); inn = d.cross(t).normalized(); deler = [kule(p + d * 0.045 * r, (0.042 * r, 0.05 * r, 0.03 * r), None, 14, 10, rot=Matrix((t, d, inn)).transposed())]
    for i in range(4):
        q = p + d * 0.075 * r + t * (0.03 - i * 0.02) * r; a, l = d, 0.032 * r; P = [q - d * 0.02 * r]
        for k in range(3): P.append(P[-1] + a * l); a = (a * math.cos(grep) + inn * math.sin(grep)).normalized()
        deler.append(ror(P, [0.0145 * r, 0.0145 * r, 0.0135 * r, 0.0115 * r], 8, None))
    deler.append(ror([p + d * 0.02 * r + t * 0.025 * r, p + d * 0.045 * r + t * 0.055 * r, p + d * 0.075 * r + t * 0.06 * r + inn * 0.02 * r], [0.018 * r, 0.0165 * r, 0.012 * r], 8, None))
    o = sammen('hand', deler); mod(o, 'REMESH', mode='VOXEL', voxel_size=0.0052 * r); mod(o, 'SMOOTH', factor=0.6, iterations=4); bak(o); o.data.materials.clear(); o.data.materials.append(hudm); felt(o, None, [(p + d * 0.08, 0.05, 0.35)]); o.data.polygons.foreach_set('use_smooth', np.ones(len(o.data.polygons), bool)); return o


def stovel(p, mat, vinkel=0.0, r=1.0):
    p = Vector(p); M = Matrix.Rotation(vinkel, 3, 'Z'); q = lambda x, y, z: p + M @ Vector((x * r, y * r, z * r)); saale = stoff('#2b1d18', 'laer')
    a = sammen('stovel', [ror([q(0, 0.02, 0.26), q(0, 0.02, 0.16), q(0, 0.015, 0.07)], [0.088 * r, 0.08 * r, 0.078 * r], 16, None), kule(q(0, -0.075, 0.062), (0.075 * r, 0.125 * r, 0.062 * r), None, 20, 12, rot=M), kule(q(0, 0.03, 0.055), (0.072 * r, 0.08 * r, 0.055 * r), None, 16, 10, rot=M)]); mod(a, 'REMESH', mode='VOXEL', voxel_size=0.009); mod(a, 'SMOOTH', factor=0.6, iterations=6); bak(a); a.data.materials.clear(); a.data.materials.append(mat); a.data.polygons.foreach_set('use_smooth', np.ones(len(a.data.polygons), bool))
    s = []
    for k in range(26):
        t = 2 * PI * k / 26; x, y = math.cos(t) * 0.08, -0.05 + math.sin(t) * 0.155; s.append(q(x * (1 if y < 0 else 0.92), y, 0.014))
    b = nett('saale', [v + Vector((0, 0, z)) for z in (-0.014, 0.016) for v in s], [tuple(range(26))[::-1], tuple(range(26, 52))] + [(i, (i + 1) % 26, 26 + (i + 1) % 26, 26 + i) for i in range(26)], saale, glatt=False); mod(b, 'BEVEL', width=0.006, segments=2)
    c = [torus(q(0, 0.02, 0.265), 0.088 * r, 0.013 * r, mat)] + [ror([q(-0.035, -0.06 - i * 0.022, 0.135 - i * 0.017), q(0, -0.075 - i * 0.022, 0.145 - i * 0.018), q(0.035, -0.06 - i * 0.022, 0.135 - i * 0.017)], 0.006 * r, 6, stoff('#c9ab7a', 'lin')) for i in range(3)]
    return [a, b] + c


def person(o, sam=None):
    """o: se FOLK nederst. Gir ett samlet objekt med føttene i origo"""
    G = o.get; D = []; hudf = o['hud']; H = hud(hudf); bred = G('bred', 1.0); mage = G('mage', 0.0); hz = 1.47; barn = G('barn', 0)
    # bein og støvler
    fot = G('fot', [(-0.115, 0.0, 0), (0.115, 0.0, 0)]); bm = o['bukse']
    if not G('kjole'):
        for s, (x, y, z) in zip((-1, 1), fot):
            D.append(ror([(s * 0.1 * bred, 0, 0.8), (s * 0.108 * bred + (x - s * 0.115) * 0.4, y * 0.4 - 0.015, 0.5 + z * 0.6), (x, y + 0.01, 0.24 + z)], [0.115 * bred, 0.098 * bred, 0.092], 18, bm)); D.append(torus((x, y + 0.012, 0.255 + z), 0.092, 0.018, bm))
    for s, (x, y, z) in zip((-1, 1), fot): D += stovel((x, y, z), o['stovler'], s * 0.18)
    # overkropp
    tm = o['topp']; b = bred
    if G('kjole'): D.append(ringer([(0, 0, 0.2, 0.30 * b, 0.27 * b), (0, 0, 0.23, 0.31 * b, 0.28 * b), (0, 0, 0.5, 0.245 * b, 0.215 * b), (0, 0, 0.78, 0.175 * b, 0.145 * b), (0, 0, 0.88, 0.16 * b, 0.13 * b)], 48, o['kjole'], lukk=(0, 0), bolge=lambda a, i: 1 + 0.045 * math.sin(a * 11) * max(0, 1 - i * 0.3)))
    D.append(ringer([(0, 0, 0.68, 0.17 * b, 0.135 * b), (0, 0, 0.7, 0.182 * b, 0.145 * b + mage * 0.5), (0, -mage * 0.5, 0.84, 0.184 * b + mage * 0.4, 0.145 * b + mage), (0, -mage * 0.3, 1.0, 0.186 * b + mage * 0.2, 0.142 * b + mage * 0.7), (0, 0, 1.13, 0.19 * b, 0.13 * b + mage * 0.2), (0, 0, 1.215, 0.155 * b, 0.105 * b), (0, 0, 1.26, 0.085, 0.08), (0, 0, 1.275, 0.07, 0.07)], 32, tm, bolge=lambda a, i: 1 + 0.012 * math.sin(a * 5 + i * 2.1)))
    if not G('skjerf'): D.append(torus((0, -0.005, 1.262), 0.082, 0.02, tm))
    D.append(ror([(0, 0.01, 1.2), (0, 0, 1.36)], 0.062, 14, H)); kropp = lambda z, y=-0.3: None
    if G('belte'): D += [ringer([(0, -mage * 0.3, z, 0.187 * b + mage * 0.3, 0.15 * b + mage * 0.75) for z in (0.735, 0.785)], 36, stoff(o['belte'], 'laer'), lukk=(0, 0), sub=1), eske((0, -0.152 * b - mage * 1.03, 0.76), (0.07, 0.018, 0.06), metall('#d9a441'), kant=0.006)]
    if G('seler'):
        for s in (-1, 1): D.append(ror([(s * 0.1 * b, -0.147 * b - mage * 0.98, 0.78), (s * 0.103 * b, -0.147 * b - mage * 0.98, 0.93), (s * 0.108 * b, -0.142 * b - mage * 0.5, 1.09), (s * 0.105 * b, -0.075 * b, 1.225), (s * 0.095 * b, 0.02, 1.245), (s * 0.08, 0.115 * b, 1.1)], 0.02, 8, stoff(o['seler'], 'laer'), flat=0.4))
    if G('forkle'):
        m = o['forkle']; v, f = [], []
        for j in range(9):
            for i in range(9):
                u, t = i / 8 * 2 - 1, j / 8; z = 1.1 - t * 0.62; w = 0.1 + 0.075 * min(1, t * 2.4) + t * 0.03; r = (0.15 * b + mage) if not G('kjole') else 0.15 * b + max(0, t - 0.4) * 0.17; v.append((u * w, -r * math.sqrt(max(0.05, 1 - (u * w / (0.235 * b + mage)) ** 2)) - 0.013 - 0.01 * math.sin(u * 9) * t, z))
        for j in range(8):
            for i in range(8): f.append((j * 9 + i, j * 9 + i + 1, j * 9 + i + 10, j * 9 + i + 9))
        q = nett('forkle', v, f, m, [(v[i][0], v[i][2]) for p in f for i in p]); mod(q, 'SOLIDIFY', thickness=0.012); mod(q, 'SUBSURF', levels=1, render_levels=1); D.append(q); D += [ror([(s * 0.09, -0.15 * b - mage * 0.6, 1.09), (s * 0.085, -0.07, 1.24), (0, 0.075, 1.27)], 0.011, 8, m) for s in (-1, 1)]; D.append(eske((0, -0.17 * b - mage * 1.02, 0.86), (0.15, 0.016, 0.1), m, kant=0.007))
    for z in G('knapper', []): D.append(kule((G('knappx', 0), -0.148 * b - mage * 0.95 + (0.012 if z > 1.05 else 0), z), (0.015, 0.008, 0.015), metall('#e0b458'), 12, 8))
    # armer: skulder, albue og håndledd
    for s, (al, hl, ut, tom_) in zip((-1, 1), o['armer']):
        sk = Vector((s * 0.165 * b, 0, 1.165)); al, hl = Vector(al), Vector(hl); D.append(ror([sk - Vector((s * 0.05, 0, -0.012)), sk, al, hl], [0.07 * b ** 0.5, 0.078 * b ** 0.5, 0.066 * b ** 0.5, 0.056 * b ** 0.5], 18, tm)); d = (hl - al).normalized(); D.append(ror([hl - d * 0.03, hl + d * 0.012], [0.064, 0.064], 16, G('mansjett', tm))); D.append(hand(hl + d * 0.005, Vector(ut) if ut else d, tom_, H, 1.12 * (b ** 0.3), G('grep', 0.75)))
    # hode: kule som formes av kjeve, kinn og panne, med nese og ører smeltet inn
    kj, kn = G('kjeve', 1.0), G('kinn', 0.0); hx, hy, hzr = 0.178 * G('hodeb', 1), 0.182, 0.212 * G('hodeh', 1)
    def form(q):
        k = 1.0
        if q.z < 0: k *= 1 - 0.17 * (2 - kj) * abs(q.z) ** 1.6 * (1 if abs(q.x) > 0.01 else 1)
        k += 0.05 * (1 + kn) * math.exp(-((abs(q.x) - 0.62) ** 2 + (q.z + 0.28) ** 2) / 0.09) * (q.y < 0.1); k += 0.05 * kj * math.exp(-(q.x ** 2 / 0.10 + (q.z + 0.86) ** 2 / 0.05)) * (q.y < 0.2); k -= 0.05 * math.exp(-((abs(q.x) - 0.38) ** 2 / 0.05 + (q.z - 0.08) ** 2 / 0.03)) * (q.y < 0); k += 0.025 * math.exp(-(q.x ** 2 / 0.4 + (q.z - 0.34) ** 2 / 0.02)) * (q.y < 0); return k
    C = Vector((0, -0.012, hz)); nr, nl, nz = G('nese', (0.034, 0.05, -0.035)); deler = [kule(C, (hx, hy, hzr), None, 48, 32, f=form), kule((0, -0.185 - nl * 0.3, hz + nz), (nr, nl, nr * 0.86), None, 16, 12), ror([(0, -0.168, hz + 0.05), (0, -0.18 - nl * 0.2, hz + nz)], [nr * 0.42, nr * 0.72], 10, None)] + [kule((s * nr * 0.8, -0.18 - nl * 0.12, hz + nz - nr * 0.2), (nr * 0.5, nr * 0.6, nr * 0.45), None, 10, 8) for s in (-1, 1)]
    for s in (-1, 1): R = Matrix.Rotation(s * 0.35, 3, 'Z'); deler += [torus((s * (hx + 0.012), 0.0, hz - 0.008), 0.033, 0.0125, None, R @ Matrix.Rotation(PI / 2, 3, 'Y'), 20, 8, 0.72), kule((s * (hx + 0.002), 0.004, hz - 0.008), (0.012, 0.026, 0.034), None, 10, 8)]
    h = sammen('hode', deler); mod(h, 'REMESH', mode='VOXEL', voxel_size=0.0062); mod(h, 'SMOOTH', factor=0.55, iterations=7); bak(h); h.data.materials.clear(); h.data.materials.append(H); h.data.polygons.foreach_set('use_smooth', np.ones(len(h.data.polygons), bool)); bpy.context.view_layer.update()
    ro = G('rodme', 0.55); felt(h, None, [((s * 0.105, -0.15, hz - 0.055), 0.05, ro) for s in (-1, 1)] + [((0, -0.21 - nl * 0.3, hz + nz), 0.035, ro * 1.1)] + [((s * 0.2, 0, hz), 0.045, 0.5) for s in (-1, 1)]); D.append(h)
    bvh = BVHTree.FromPolygons([v.co for v in h.data.vertices], [tuple(p.vertices) for p in h.data.polygons])
    def paa(x, z, ut=0.0):
        p, nn, _, _ = bvh.ray_cast(Vector((x, -0.6, z)), Vector((0, 1, 0))); return (p + nn * ut) if p else Vector((x, -0.15, z))
    # øyne med lokk. aapen 0 til 1. blikk flytter irisen
    er = G('oye', 0.037); ex = 0.068 * G('hodeb', 1); bl = G('blikk', (0, 0))
    def oyemat(n):
        s = n.n('SeparateXYZ', {'Vector': n.uv(1, 1)}); r = n.ma('SUBTRACT', 1.0, s.outputs[1]); g = n.stoy(n.uv(14, 1), 4, 3); i = o.get('iris', '#5b3a1e'); n.p(Base_Color=n.bland(n.ma('LESS_THAN', r, 0.245), '#f6f1ea', n.bland(n.ma('LESS_THAN', r, 0.12), n.bland(n.ramp(r, (0.13, 1.0), (0.24, 0.0)), skift(i, 0.4), n.bland(g, i, skift(i, 1.45))), '#0a0708')), Roughness=0.08, Coat_Weight=1.0, Coat_Roughness=0.02, Subsurface_Weight=0.05)
    om = mat('oye' + G('iris', '#5b3a1e'), oyemat); lokkh = hud(hudf)
    for s in (-1, 1):
        p = paa(s * ex, hz + 0.018) + Vector((0, er * 0.42, 0)); blikk = Vector((bl[0] - s * 0.03, -1, bl[1])).normalized(); Q = blikk.to_track_quat('Z', 'Y').to_matrix(); D.append(kule(p, er, om, 28, 24, rot=Q))
        aa = G('aapen', 0.75); aa = aa[0 if s < 0 else 1] if isinstance(aa, tuple) else aa
        def lokk(vink, opp, tykk):
            v, f = [], []; n, m = 24, 8; R = Matrix.Rotation(vink, 3, 'X') @ (Matrix.Identity(3) if opp else Matrix.Rotation(PI, 3, 'X'))
            R = Matrix.Rotation(s * G('lokkvri', 0.08) * (1 if opp else -0.5), 3, 'Y') @ R
            for j in range(m + 1):
                for i in range(n): a, t = 2 * PI * i / n, PI / 2 * j / m; v.append(p + R @ Vector((math.cos(a) * math.sin(t), math.sin(a) * math.sin(t), math.cos(t))) * er * tykk)
            for j in range(m):
                for i in range(n): f.append((j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n))
            q = nett('lokk', v, f, lokkh); mod(q, 'SOLIDIFY', thickness=0.004, offset=1); bak(q); felt(q, None, [((9, 9, 9), 1, 0)]); return q
        D.append(lokk(-(aa * 0.85 - 0.1), True, 1.07)); D.append(lokk(0.42 + G('smilelokk', 0) * -0.28, False, 1.06))
        vip = [p + Matrix.Rotation(s * G('lokkvri', 0.08), 3, 'Y') @ (Matrix.Rotation(-(aa * 0.85 - 0.1), 3, 'X') @ Vector((math.cos(a), math.sin(a), 0))) * er * 1.13 for a in np.linspace(PI * 1.08, PI * 1.92, 9)]; D.append(ror(vip, [0.0015, 0.004, 0.0045, 0.0045, 0.0045, 0.0045, 0.0045, 0.004, 0.0015], 6, enkel('#1a0f0c', 0.6)))
        # bryn av små hår
        inn, ut_, hoy, tyk = G('bryn', (0.0, 0.0, 0.0, 1.0)); L = []
        for k in range(int(34 * tyk)):
            t = rnd.random(); x = s * (0.03 + t * 0.075); z = hz + 0.083 + hoy + inn * (1 - t) ** 1.5 + ut_ * t ** 1.5 + 0.012 * math.sin(t * PI) + (rnd.random() - 0.5) * 0.014 * tyk; a = paa(x, z, 0.003); L.append(([a, paa(x + s * 0.014, z + 0.005, 0.009 * tyk ** 0.5), paa(x + s * 0.03, z + 0.002 - t * 0.006, 0.006)], 0.0048 * tyk ** 0.4))
        D.append(lokker(L, haarmat(G('brynf', o['haarf'])), 5))
    # munn: strek med lepper, eller åpent smil med tenner og tunge
    mw, mk, mz, aapn = G('munn', (0.05, 0.016, -0.105, 0.0)); rynk = [paa(x, hz + mz + mk * (x / mw) ** 2 + G('skjev', 0) * x, 0.001) for x in np.linspace(-mw, mw, 13)]; lepf = enkel(skift(hudf, 0.62), 0.45, Subsurface_Weight=0.1); mork = enkel('#3a0f12', 0.6)
    if aapn:
        def flate(z0, z1, ut, m, x0=-1, x1=1, nx=17, ny_=5):
            v, f = [], []
            for j in range(ny_):
                for i in range(nx): u = x0 + (x1 - x0) * i / (nx - 1); t = z0 + (z1 - z0) * j / (ny_ - 1); x = u * mw; v.append(paa(x, hz + mz + mk * u * u - aapn * t * math.sqrt(max(0, 1 - u * u)), ut))
            for j in range(ny_ - 1):
                for i in range(nx - 1): f.append((j * nx + i, j * nx + i + 1, (j + 1) * nx + i + 1, (j + 1) * nx + i))
            return nett('munn', v, f, m)
        D.append(flate(0, 1, 0.0015, mork)); tn = enkel('#f4ecdc', 0.25, Coat_Weight=0.5)
        for a, e in G('tenner', [(-0.86, 0.86)]): D.append(flate(0.02, 0.42, 0.0045, tn, a, e))
        D.append(flate(0.68, 0.97, 0.004, enkel('#c45252', 0.4), -0.55, 0.55)); D.append(ror(rynk, [0.003] + [0.0055] * 11 + [0.003], 8, lepf)); D.append(ror([paa(u * mw, hz + mz + mk * u * u - aapn * math.sqrt(max(0, 1 - u * u)), 0.002) for u in np.linspace(-1, 1, 15)], [0.003] + [0.007] * 13 + [0.003], 8, lepf))
    else: D.append(ror(rynk, [0.0015] + [0.0036] * 11 + [0.0015], 7, mork)); D.append(ror([p + Vector((0, 0.0015, -0.0095)) for p in rynk[2:-2]], [0.002] + [0.0075] * 7 + [0.002], 8, lepf))
    for q in G('fregner', []): p = paa(q[0], hz + q[1], 0.0008); D.append(kule(p, (0.0032, 0.0012, 0.0032), enkel(skift(hudf, 0.6), 0.6), 8, 5))
    if G('rynker'):
        for s in (-1, 1): D += [ror([paa(s * 0.055, hz - 0.045, 0.0), paa(s * 0.072, hz - 0.075, 0.0), paa(s * 0.07, hz - 0.105, 0.0)], [0.001, 0.0028, 0.001], 6, enkel(skift(hudf, 0.6), 0.6))] + [ror([paa(s * 0.112, hz + 0.02 + d, 0.0), paa(s * 0.135, hz + 0.022 + d * 2.2, 0.0)], [0.002, 0.0008], 6, enkel(skift(hudf, 0.6), 0.6)) for d in (-0.012, 0, 0.012)]
    # hår
    HM = haarmat(o['haarf']); L = []; kr = Vector((0, 0.03, 0)); kant = G('haarkant', lambda a: 0.52 if math.cos(a) > 0.45 else (-0.05 if math.cos(a) > -0.1 else -0.55))
    def paahode(a, t, ut):
        # a: 0 er rett fram. t: 0 er issen, 1 er haken
        q = Vector((math.sin(a) * math.sin(t), -math.cos(a) * math.sin(t), math.cos(t))); return Vector((q.x * (hx + ut), q.y * (hy + ut) - 0.012 + 0.012, hz + q.z * (hzr + ut)))
    st = G('haar', 'kort')
    if st in ('kort', 'bustete', 'langt', 'bakover'):
        for k in range(G('haarn', 330)):
            a = rnd.random() * 2 * PI; el = kant(a); slutt = math.acos(max(-1, min(1, el))); t0 = slutt * (0.05 + 0.9 * rnd.random() ** 0.7); l = 0.5 + rnd.random() * 0.4; P = []; tyk = 0.011 + rnd.random() * 0.007; vri = (rnd.random() - 0.5) * 0.5; loft = G('loft', 0.02)
            for i in range(6):
                u = i / 5; tt = min(slutt + 0.12, t0 + l * u * (0.9 if st != 'bustete' else 0.55)); P.append(paahode(a + vri * u + G('skill', 0) * u, tt, 0.006 + loft * math.sin(PI * min(1, u * 0.9 + 0.15)) + (u ** 1.6 * (0.05 + rnd.random() * 0.06) if st == 'bustete' else 0) + (1 - t0 / slutt) * loft * 0.6))
            if st == 'langt' and t0 > slutt * 0.55 and math.cos(a) < 0.35:
                e = P[-1]; n = G('langd', 0.25); P += [e + Vector((e.x * 0.1, 0.01, -n * 0.4)), e + Vector((e.x * 0.12, 0.015, -n * 0.8)), e + Vector((e.x * -0.05, 0.0, -n))]
            L.append((P, tyk, 0.1))
    if st == 'krull':
        for k in range(G('haarn', 420)):
            a = rnd.random() * 2 * PI; slutt = math.acos(kant(a)); t = slutt * math.sqrt(rnd.random()); c = paahode(a, t, 0.012 + rnd.random() * G('loft', 0.05)); w = 0.014 + rnd.random() * 0.01; v1 = Vector((rnd.random() - 0.5, rnd.random() - 0.5, rnd.random() - 0.5)).normalized(); v2 = v1.cross(Vector((0.3, 0.5, 0.7))).normalized(); L.append(([c + (v1 * math.cos(q) + v2 * math.sin(q)) * w + v1.cross(v2) * q * 0.005 for q in np.linspace(0, 8, 13)], 0.0085, 0.5))
    if G('knute'):
        c = Vector(o['knute'][:3]); R = o['knute'][3]
        for k in range(46): ph = k * 2.4; z = 1 - 2 * (k + 0.5) / 46; b_ = math.sqrt(1 - z * z); L.append(([c + Vector((math.cos(ph + q) * b_ * math.cos(q * 0.3), math.sin(ph + q) * b_, z + q * 0.12)).normalized() * R for q in np.linspace(0, 1.9, 7)], R * 0.2, 0.4))
    if G('flette'):
        for bane in o['flette']:
            B = [Vector(p) for p in bane]; N = 34
            for s in range(3):
                P = []
                for i in range(N): t = i / (N - 1) * (len(B) - 1); j = min(len(B) - 2, int(t)); p = B[j].lerp(B[j + 1], t - j); f = i * 0.62 + s * 2 * PI / 3; w = 0.024 * (1 - 0.45 * i / N); P.append(p + Vector((math.sin(f) * w, math.sin(2 * f) * w * 0.55 - 0.01, 0)))
                L.append((P, 0.021, 0.5))
            e = B[-1]; D.append(torus(e, 0.017, 0.007, stoff('#b8372f', 'lin'))); L += [([e, e + Vector((math.cos(k) * 0.012, math.sin(k) * 0.012, -0.03)), e + Vector((math.cos(k) * 0.018, math.sin(k) * 0.018, -0.065))], 0.007) for k in range(7)]
    if G('skjegg'):
        n, l, br = o['skjegg']; jaw = lambda a, z: bvh.ray_cast(Vector((math.sin(a) * 0.7, -math.cos(a) * 0.7, hz + z)), Vector((-math.sin(a), math.cos(a), 0)))
        for k in range(n):
            a = (rnd.random() * 2 - 1) * 1.35; t = rnd.random(); z = -0.075 - t * 0.115 + abs(a) ** 2 * 0.065 * (1 - t * 0.4)
            if abs(a) < 0.36 and -0.125 < z < -0.07 + 0.012: z = -0.13 - rnd.random() * 0.05
            q = jaw(a, z)
            if not q[0]: continue
            p, nn = q[0], q[1]; m = l * (0.55 + 0.45 * rnd.random()) * (1 - abs(a) * 0.42); s = math.sin(k * 1.7) * 0.02; L.append(([p - nn * 0.004, p + nn * 0.022 + Vector((0, 0, -m * 0.2)), p + nn * 0.034 + Vector((s * 0.6 - p.x * 0.12 * (1 - br), 0, -m * 0.6)), p + nn * 0.02 + Vector((s - p.x * 0.45 * (1 - br), -0.004, -m))], 0.0105 + rnd.random() * 0.006, 0.12))
        for s in (-1, 1):
            for k in range(24): t = rnd.random(); p = paa(s * (0.006 + t * 0.03), hz - 0.077 + rnd.random() * 0.016, 0.008); L.append(([p, p + Vector((s * 0.02, -0.014, -0.006)), p + Vector((s * 0.046, -0.004, -0.026 + t * 0.006)), p + Vector((s * 0.066, 0.022, -0.026 + rnd.random() * 0.02))], 0.0095, 0.12))
    if L: D.append(lokker(L, HM))
    for f in G('ekstra', []): D += [q for q in f(paa, hz) if q]
    o_ = sammen(o['navn'], D, sam); s = G('hoyde', 1.0); o_.data.transform(Matrix.Scale(s, 4)); 
    return o_


# ------------------------------------------------ plagg og ting
def lue(farge, dusk='#efe6d6', topp=1.0, brett=None):
    def f(paa, hz):
        m = stoff(farge, 'strikk'); b = stoff(brett or skift(farge, 0.8), 'strikk'); L = []; c = Vector((0, 0.035, hz + 0.29 * topp))
        for k in range(150): d = Vector((rnd.gauss(0, 1), rnd.gauss(0, 1), rnd.gauss(0, 1))).normalized(); L.append(([c, c + d * 0.03, c + d * 0.052], 0.007, 0.5))
        return [ringer([(0, 0.01, hz + 0.075, 0.2, 0.205, 0.12), (0, 0.013, hz + 0.13, 0.203, 0.207, 0.12), (0, 0.02, hz + 0.195, 0.175, 0.18, 0.1), (0, 0.028, hz + 0.245, 0.115, 0.12, 0.08), (0, 0.033, hz + 0.27 * topp, 0.03, 0.03)], 40, m, sub=2), ringer([(0, 0.006, hz + 0.062, 0.207, 0.212, 0.12), (0, 0.006, hz + 0.075, 0.218, 0.223, 0.12), (0, 0.01, hz + 0.115, 0.219, 0.223, 0.12), (0, 0.012, hz + 0.13, 0.207, 0.211, 0.12)], 56, b, sub=2, bolge=lambda a, i: 1 + 0.012 * math.cos(a * 28)), lokker(L, stoff(dusk, 'ull'), 5)]
    return f


def hatt(farge, slag='straa', brem=0.36, baand='#b0382e', fjaer=None, ned=0.03):
    def f(paa, hz):
        m = stoff(farge, slag); z = hz + 0.115; B = lambda a, i: 1 + (0.02 * math.sin(a * 2 + 1) + 0.013 * math.sin(a * 5)) * (i < 3); R = [(0, 0.01, z - ned, brem, brem * 0.96, 0.08), (0, 0.01, z - ned + 0.014, brem * 0.985, brem * 0.945, 0.08), (0, 0.01, z + 0.012, 0.21, 0.215, 0.08), (0, 0.012, z + 0.035, 0.198, 0.203, 0.08), (0, 0.02, z + 0.12, 0.178, 0.182, 0.06), (0, 0.022, z + 0.155, 0.14, 0.145), (0, 0.022, z + 0.158, 0.05, 0.05)]
        ut = [ringer(R, 56, m, sub=2, bolge=B)]; q = nett('under', [(math.cos(a) * r, 0.01 + math.sin(a) * r * 0.96 * math.cos(0.08), z - ned * (r / brem) + 0.004 * (r < 0.2) + math.sin(a) * r * 0.08) for r in (0.17, brem * 0.99) for a in np.linspace(0, 2 * PI, 56, False)], [(i, (i + 1) % 56, 56 + (i + 1) % 56, 56 + i) for i in range(56)], m); ut.append(q)
        if baand: ut.append(ringer([(0, 0.012, z + 0.03, 0.204, 0.209, 0.08), (0, 0.015, z + 0.066, 0.197, 0.202, 0.08)], 48, stoff(baand, 'lin'), lukk=(0, 0)))
        if fjaer:
            v, fl = [], []
            for i in range(9): t = i / 8; w = 0.026 * math.sin(PI * min(1, t * 0.86 + 0.1)); c = Vector((0.185 + t * 0.03, -0.02 + t * 0.09, z + 0.04 + t * 0.24)); v += [c + Vector((0, -w, w * 0.4)), c + Vector((0.006, 0, 0)), c + Vector((0, w, -w * 0.4))]
            for i in range(8): fl += [(i * 3, i * 3 + 1, i * 3 + 4, i * 3 + 3), (i * 3 + 1, i * 3 + 2, i * 3 + 5, i * 3 + 4)]
            ut.append(nett('fjaer', v, fl, stoff(fjaer, 'lin')))
        return ut
    return f


def skjerf(farge, to=None, ende=True, slag='stripe'):
    def f(paa, hz):
        m = stoff(farge, slag, to); ut = [ror([(math.cos(a) * (0.115 + 0.006 * math.sin(a * 3)), math.sin(a) * 0.112 - 0.012, 1.262 + 0.018 * math.sin(a * 2 + k) + k * 0.04) for a in np.linspace(0, 2 * PI, 14)], 0.036 - k * 0.004, 14, m, flat=0.85) for k in range(2)]
        if ende: ut += [ror([(0.055, -0.125, 1.26), (0.075, -0.175, 1.19), (0.085, -0.185, 1.06), (0.08, -0.18, 0.93)], [0.032, 0.036, 0.04, 0.04], 12, m, flat=0.36), lokker([([(0.08 + (i - 4) * 0.009, -0.18, 0.94), (0.08 + (i - 4) * 0.0095, -0.182, 0.915), (0.08 + (i - 4) * 0.01, -0.18, 0.885)], 0.005) for i in range(9)], m)]
        return ut
    return f


def baand(farge):
    def f(paa, hz):
        m = stoff(farge, 'flekk'); return [ringer([(0, 0.012, hz + 0.07, 0.196, 0.2, 0.22), (0, 0.012, hz + 0.09, 0.204, 0.208, 0.22), (0, 0.016, hz + 0.13, 0.2, 0.203, 0.22), (0, 0.02, hz + 0.15, 0.186, 0.19, 0.22)], 40, m, lukk=(0, 0), sub=2), kule((-0.17, -0.1, hz + 0.095), (0.03, 0.026, 0.026), m, 14, 10), ror([(-0.175, -0.105, hz + 0.1), (-0.225, -0.12, hz + 0.135), (-0.27, -0.115, hz + 0.16)], [0.014, 0.032, 0.012], 10, m, flat=0.35), ror([(-0.175, -0.105, hz + 0.09), (-0.235, -0.125, hz + 0.075), (-0.275, -0.115, hz + 0.04)], [0.014, 0.03, 0.01], 10, m, flat=0.35)]
    return f


def briller(paa, hz):
    m = metall('#c98a2e', 0.3); g = mat('glass', lambda n: n.p(Base_Color=(1, 1, 1, 1), Roughness=0.0, Transmission_Weight=1.0, IOR=1.05)); R = Matrix.Rotation(PI / 2, 3, 'X'); ut = []
    for s in (-1, 1): c = (s * 0.076, -0.226, hz + 0.012); ut += [torus(c, 0.063, 0.0065, m, R, 40, 10), kule(c, (0.062, 0.006, 0.062), g, 28, 14), ror([(s * 0.139, -0.224, hz + 0.02), (s * 0.182, -0.16, hz + 0.024), (s * 0.2, 0.0, hz + 0.02)], 0.005, 8, m)]
    return ut + [ror([(-0.015, -0.229, hz + 0.02), (0, -0.235, hz + 0.028), (0.015, -0.229, hz + 0.02)], 0.0055, 8, m)]


def fugl(p, s=1.0, f1='#3f79c0', f2='#e9b23c'):
    def f(paa, hz):
        P = Vector(p); q = lambda x, y, z: P + Vector((x, y, z)) * s; a = stoff(f1, 'ull'); b = stoff(f2, 'ull'); ut = [kule(q(0, 0, 0.045), (0.034 * s, 0.05 * s, 0.038 * s), a, 18, 12), kule(q(0, -0.014, 0.036), (0.029 * s, 0.043 * s, 0.03 * s), b, 16, 10), kule(q(0, -0.04, 0.088), 0.03 * s, a, 18, 12), ror([q(0, -0.066, 0.088), q(0, -0.094, 0.083)], [0.009 * s, 0.001], 8, enkel('#e07f22')), ror([q(0, 0.04, 0.045), q(0, 0.085, 0.036), q(0, 0.12, 0.034)], [0.014 * s, 0.02 * s, 0.015 * s], 8, a, flat=0.3)]
        for k in (-1, 1): ut += [kule(q(k * 0.02, -0.058, 0.096), 0.0065 * s, enkel('#0b0809', 0.1), 10, 8), kule(q(k * 0.033, 0.012, 0.05), (0.01 * s, 0.042 * s, 0.024 * s), stoff(skift(f1, 0.6), 'ull'), 12, 8), ror([q(k * 0.012, -0.004, 0.012), q(k * 0.012, -0.01, -0.008)], 0.003 * s, 6, enkel('#e07f22'))]
        return ut
    return f


T = lambda: tre_mat('#9a6b41', 'treting')


def oks(a, b, stor=1.0):
    """Skaft fra a til b, med øksehodet i b"""
    def f(paa, hz):
        A, B = Vector(a), Vector(b); d = (B - A).normalized(); s = d.cross(Vector((0, 1, 0))).normalized(); y = s.cross(d); j = metall('#8d98a3', 0.3); v = []
        for t, h0, h1, w in ((-0.05, -0.036, 0.036, 0.022), (0.035, -0.034, 0.036, 0.02), (0.1, -0.05, 0.05, 0.012), (0.165, -0.09, 0.085, 0.0015)): v += [B + (s * t + d * (h - 0.05) + y * e * w) * stor for h, e in ((h0, -1), (h1, -1), (h1, 1), (h0, 1))]
        fl = [(0, 1, 2, 3)[::-1], (12, 13, 14, 15)] + [(k * 4 + i, k * 4 + (i + 1) % 4, k * 4 + 4 + (i + 1) % 4, k * 4 + 4 + i) for k in range(3) for i in range(4)]; q = nett('oks', v, fl, j, glatt=False); mod(q, 'BEVEL', width=0.004, segments=2)
        return [ror([A, A.lerp(B, 0.5) + s * 0.012, B], [0.019, 0.0155, 0.018], 12, T()), q]
    return f


def kasse(c, s=(0.46, 0.32, 0.24), fyll=None):
    def f(paa, hz):
        C = Vector(c); t = T(); ut = []; b, d, h = s
        for i in range(3):
            z = C.z - h / 2 + (i + 0.5) * h / 3
            for y in (-1, 1): ut.append(eske((C.x, C.y + y * d / 2, z), (b, 0.018, h / 3 - 0.012), t))
            for x in (-1, 1): ut.append(eske((C.x + x * b / 2, C.y, z), (0.018, d, h / 3 - 0.012), t))
        ut.append(eske((C.x, C.y, C.z - h / 2 + 0.01), (b, d, 0.02), t)); ut += [eske((C.x + x * (b / 2 - 0.02), C.y + y * (d / 2 - 0.02), C.z), (0.035, 0.035, h + 0.02), t) for x in (-1, 1) for y in (-1, 1)]
        if fyll:
            for i in range(11): ut += fyll(C + Vector(((i % 4 - 1.5) * b * 0.225, (i // 4 - 1) * d * 0.28, h / 2 - 0.02 + (0.05 if 4 < i < 7 else 0))), 0.062)
        return ut
    return f


def gronnsak(p, r):
    k = rnd.random()
    if k < 0.45: return [kule(p, (r, r, r * 0.8), mat('gresskar', lambda n: (n.p(Base_Color=n.ramp(n.stoy(n.uv(1, 1, True), 12, 4), (0.3, '#c4511a'), (0.7, '#ef8f2e')), Roughness=0.4), n.bump(n.stoy(n.uv(1, 1, True), 60, 3), 0.15))), 32, 12, f=lambda q: 1 - 0.09 * abs(math.cos(math.atan2(q.y, q.x) * 5)) ** 3), ror([p + Vector((0, 0, r * 0.7)), p + Vector((0.004, 0, r * 1.05))], [r * 0.16, r * 0.11], 7, enkel('#5c7034', 0.8))]
    if k < 0.75: return [kule(p, r * 0.8, mat('kaal', lambda n: (n.p(Base_Color=n.ramp(n.stoy(n.uv(9, 2), 2, 4, 0.5, 1.5), (0.35, '#5e2f70'), (0.62, '#a56bb0'), (0.75, '#d9b8dd')), Roughness=0.45), n.bump(n.stoy(n.uv(9, 2), 2, 4, 0.5, 1.5), 0.5))), 18, 12)]
    return [ror([p + Vector((-r * 0.8, 0, 0)), p, p + Vector((r * 0.8, 0.01, 0.02))], [r * 0.12, r * 0.42, r * 0.5], 10, enkel('#d8672a', 0.5)), lokker([([p + Vector((r * 0.8, 0, 0.02)), p + Vector((r * 1.3, (i - 2) * 0.012, 0.03 + (i % 2) * 0.014))], 0.006) for i in range(5)], enkel('#5f8a35', 0.7))]


def lampe(paa, hz):
    m = metall('#d49a35', 0.35); z = hz + 0.07; return [ringer([(0, 0.005, z, 0.215, 0.222, 0.1), (0, 0.005, z + 0.012, 0.236, 0.245, 0.1), (0, 0.005, z + 0.02, 0.212, 0.22, 0.1), (0, 0.012, z + 0.1, 0.196, 0.203, 0.08), (0, 0.02, z + 0.165, 0.135, 0.14), (0, 0.022, z + 0.187, 0.04, 0.04)], 48, m, sub=2), ror([(0, -0.19, z + 0.075), (0, -0.265, z + 0.082)], [0.045, 0.052], 20, metall('#5b626b', 0.4)), kule((0, -0.264, z + 0.082), (0.044, 0.012, 0.044), enkel('#ffe9b0', 0.2, 14.0), 20, 10), ror([(0, 0.02, z + 0.19), (0, 0.1, z + 0.17), (0, 0.19, z + 0.09)], 0.02, 10, m, flat=0.35)]


def fiskestang(a, b, c):
    return lambda paa, hz: [ror([a, Vector(a).lerp(Vector(b), 0.5) + Vector((0, 0, -0.03)), b], [0.013, 0.008, 0.003], 8, T()), ror([b, Vector(b).lerp(Vector(c), 0.5) + Vector((0, 0, -0.12)), c], 0.0014, 4, enkel('#f5f0e6')), kule(c, (0.016, 0.016, 0.022), enkel('#cf3b2c', 0.3), 12, 8), torus(Vector(a).lerp(Vector(b), 0.16) + Vector((0, 0, -0.035)), 0.028, 0.013, metall('#d49a35'), Matrix.Rotation(PI / 2, 3, 'Y'), 20, 8)]


def folk(navn, **extra):
    """Alle innbyggerne. De fire første kom med vogna"""
    L = lambda f, s='lin', t=None: stoff(f, s, t); N = lambda al, hl, ut=None, t=(0, -1, 0.2): (al, hl, ut, t); ned = [N((-0.25, 0.02, 0.94), (-0.25, -0.06, 0.74)), N((0.25, 0.02, 0.94), (0.25, -0.06, 0.74))]; opp = [N((-0.32, 0.0, 1.17), (-0.36, -0.05, 1.42)), N((0.32, 0.0, 1.17), (0.36, -0.05, 1.42))]
    F = {
        # Ida: sterk og stolt, bærer alt på én gang
        'ida': lambda: dict(hud='#8a5434', haarf='#231613', bred=1.06, hoyde=1.06, bukse=L('#3a5a86', 'denim'), stovler=L('#4a2d20', 'laer'), topp=L('#b8392c', 'rute', '#5b1520'), seler='#5b3a26', belte='#4a2c1e', haar='kort', haarkant=lambda a: 0.45 if math.cos(a) > 0.2 else 0.0, loft=0.012, knute=(0, 0.07, 1.72, 0.085), iris='#6b4120', aapen=(0.8, 0.8), smilelokk=1, bryn=(-0.006, 0.006, 0.0, 1.0), munn=(0.066, 0.026, -0.098, 0.036), nese=(0.034, 0.045, -0.038), rodme=0.4, grep=0.25, fot=[(-0.13, -0.12, 0), (0.13, 0.12, 0.015)], armer=[N((-0.31, -0.08, 0.96), (-0.24, -0.33, 0.93), (0.5, -0.25, -0.1), (0, -0.2, 1)), N((0.31, -0.08, 0.96), (0.24, -0.33, 0.93), (-0.5, -0.25, -0.1), (0, -0.2, 1))], ekstra=[baand('#e3a62c'), kasse((0, -0.4, 1.0), (0.5, 0.3, 0.24), gronnsak)]),
        # Bo: diger og mild, med fugl på skulderen
        'bo': lambda: dict(hud='#e2a37f', haarf='#c0521e', bred=1.42, mage=0.075, hoyde=1.12, hodeb=1.06, bukse=L('#6a6257', 'lin'), stovler=L('#5a3824', 'laer'), topp=L('#a82f2a', 'rute', '#2a1318'), seler='#4a2d1d', belte='#3b2318', haar='kort', haarkant=lambda a: 0.3 if math.cos(a) > 0.3 else -0.2, haarn=160, iris='#4f7d4a', aapen=0.62, smilelokk=0.6, lokkvri=0.22, bryn=(0.02, -0.014, 0.004, 1.9), munn=(0.04, 0.012, -0.112, 0.0), nese=(0.05, 0.06, -0.035), rodme=0.8, skjegg=(560, 0.24, 0.55), fot=[(-0.16, 0, 0), (0.16, -0.05, 0)], armer=[N((-0.37, 0.0, 0.94), (-0.36, -0.13, 0.76)), N((0.4, 0.02, 0.97), (0.42, -0.22, 0.98), (0, -0.6, 0.35), (-0.3, 0, 1))], ekstra=[lue('#5c7a3a'), fugl((-0.25, -0.03, 1.235), 1.15), oks((0.43, -0.32, 0.55), (0.43, -0.24, 1.52), 1.25)]),
        # Ned: tynn, nervøs og nysgjerrig
        'ned': lambda: dict(hud='#efc0a0', haarf='#6b4223', bred=0.8, hoyde=0.98, hodeb=0.98, bukse=L('#456a5a', 'denim'), stovler=L('#a8322b', 'laer'), topp=L('#2f6f6a', 'strikk'), haar='bustete', haarkant=lambda a: 0.42 if math.cos(a) > 0.3 else -0.35, loft=0.03, iris='#4a7a94', aapen=1.25, oye=0.041, blikk=(0.12, 0.05), bryn=(0.026, 0.004, 0.016, 0.8), munn=(0.026, 0.0, -0.118, 0.03), tenner=[(-0.7, 0.7)], nese=(0.027, 0.045, -0.03), fregner=[(x * s, z) for s in (-1, 1) for x, z in ((0.06, -0.05), (0.075, -0.035), (0.085, -0.055), (0.05, -0.036), (0.098, -0.04))], skjerf=1, grep=0.35, fot=[(-0.085, 0.02, 0), (0.09, -0.02, 0)], armer=[N((-0.27, -0.06, 1.0), (-0.2, -0.24, 1.17), (0.15, -0.1, 1), (1, 0, 0)), N((0.27, -0.06, 1.0), (0.2, -0.24, 1.17), (-0.15, -0.1, 1), (-1, 0, 0))], ekstra=[briller, skjerf('#e2a92f', '#a35f1a')]),
        # Ada: gammel, gretten og best på fiske
        'ada': lambda: dict(hud='#c68f66', haarf='#d9d6d2', bred=0.95, mage=0.03, hoyde=0.94, bukse=L('#33465f', 'lin'), stovler=L('#31584f', 'laer'), topp=L('#e0a92c', 'laer'), knapper=[0.84, 0.95, 1.06], knappx=0.0, haar='bakover', haarkant=lambda a: 0.4 if math.cos(a) > 0.2 else -0.5, loft=0.012, flette=[[(-0.13, 0.06, 1.33), (-0.19, -0.06, 1.2), (-0.17, -0.15, 1.03), (-0.16, -0.165, 0.86)]], iris='#6d9bb0', aapen=(0.34, 0.55), lokkvri=0.12, blikk=(0.2, -0.05), bryn=(-0.016, 0.006, -0.012, 1.7), munn=(0.046, -0.014, -0.112, 0.0), skjev=0.12, nese=(0.036, 0.068, -0.045), rynker=1, rodme=0.5, armer=[N((-0.27, 0.0, 0.95), (-0.12, -0.24, 0.96), (0.5, -0.4, 0.1), (0, -0.2, 1)), N((0.29, 0.02, 0.95), (0.2, -0.26, 1.03), (0.0, -0.7, 0.3), (-0.3, 0, 1))], ekstra=[hatt('#dca12a', 'laer', 0.33, None, ned=0.055), fiskestang((0.13, -0.2, 0.92), (0.95, -0.95, 2.1), (1.02, -1.05, 0.5))]),
        # Mira: liten, bred og full av sot
        'mira': lambda: dict(hud='#5d3726', haarf='#1c1211', bred=1.22, mage=0.03, hoyde=0.9, hodeb=1.08, bukse=L('#5a5652', 'denim'), stovler=L('#3d2a20', 'laer'), topp=L('#cf6a22', 'lin'), forkle=L('#4b4744', 'laer'), haar='krull', haarkant=lambda a: 0.25 if math.cos(a) > 0.3 else -0.6, loft=0.07, iris='#b8792a', aapen=0.95, smilelokk=1, bryn=(0.004, 0.012, 0.01, 1.3), munn=(0.078, 0.03, -0.092, 0.058), tenner=[(-0.88, 0.1), (0.36, 0.88)], nese=(0.045, 0.045, -0.035), rodme=0.25, armer=[N((-0.36, 0, 0.98), (-0.27, -0.12, 0.82), (0.5, 0, -0.2), (0, -1, 0)), N((0.36, -0.02, 1.12), (0.4, -0.14, 1.36), (0, -0.2, 1), (-1, 0, 0))], ekstra=[lampe, lambda p, h: [kule((0.42, -0.19, 1.52), 0.095, mat('malm', lambda n: (n.p(Base_Color=n.bland(n.ramp(n.stoy(n.uv(1, 1, True), 16, 2), (0.55, 0.0), (0.6, 1.0)), '#5a5f68', '#e8a53c'), Metallic=n.ramp(n.stoy(n.uv(1, 1, True), 16, 2), (0.55, 0.0), (0.6, 1.0)), Roughness=0.35), n.bump(n.stoy(n.uv(1, 1, True), 14, 6), 0.8, 0.02))), 12, 8, f=lambda q: 0.85 + 0.3 * mnoise.noise(q * 2.2))]]),
        'rosa': lambda: dict(hud='#7a4a2f', haarf='#1f1412', bred=1.1, hoyde=0.98, kjole=L('#d79b2b', 'flekk'), bukse=None, stovler=L('#4a2d20', 'laer'), topp=L('#d79b2b', 'flekk'), forkle=L('#ece2cf'), haar='krull', haarkant=lambda a: 0.42 if math.cos(a) > 0.3 else -0.5, loft=0.085, haarn=560, munn=(0.066, 0.026, -0.098, 0.03), smilelokk=1, armer=ned),
        'tor': lambda: dict(hud='#dba685', haarf='#2c2422', bred=1.3, mage=0.05, hoyde=1.05, bukse=L('#3c3a3c', 'lin'), stovler=L('#33241c', 'laer'), topp=L('#8a857c'), forkle=L('#5a3a24', 'laer'), haar='kort', haarkant=lambda a: 0.98 if math.cos(a) > -0.4 else 0.3, haarn=90, skjegg=(420, 0.17, 0.7), bryn=(-0.008, 0, 0, 1.6), aapen=0.55, nese=(0.042, 0.055, -0.035), armer=[ned[0], N((0.36, 0, 0.98), (0.36, -0.24, 1.0), (0, -0.6, 0.4), (-0.3, 0, 1))], ekstra=[oks((0.36, -0.36, 0.8), (0.36, -0.3, 1.4))]),
        'edda': lambda: dict(hud='#cf9c78', haarf='#e4e0dc', bred=0.95, hoyde=0.88, kjole=L('#6d4a86', 'lin'), bukse=None, stovler=L('#4a3226', 'laer'), topp=L('#6d4a86', 'strikk'), skjerf=1, haar='bakover', haarkant=lambda a: 0.42 if math.cos(a) > 0.2 else -0.4, knute=(0, 0.1, 1.66, 0.08), aapen=0.45, smilelokk=1, rynker=1, munn=(0.05, 0.016, -0.108, 0.0), nese=(0.036, 0.055, -0.04), armer=[ned[0], N((0.28, -0.02, 0.95), (0.27, -0.24, 0.88), (0, -0.5, -0.2), (-0.3, 0, 1))], ekstra=[skjerf('#c96d80', '#efd3cf', False), lambda p, h: [ror([(0.27, -0.33, 0), (0.27, -0.33, 0.86), (0.26, -0.29, 0.94), (0.25, -0.23, 0.9)], 0.017, 10, T())]]),
        'finn': lambda: dict(hud='#e0a67e', haarf='#d9ac4e', bred=1.05, hoyde=1.03, bukse=L('#6b4b32', 'lin'), stovler=L('#4a2d20', 'laer'), topp=L('#41699b', 'rute', '#1c2c49'), belte='#3b2318', haar='kort', munn=(0.055, 0.02, -0.1, 0.0), armer=[ned[0], N((0.3, 0, 0.98), (0.33, -0.2, 0.98), (0, -0.6, 0.3), (-0.3, 0, 1))], ekstra=[hatt('#d9b361', 'straa', 0.36, '#3f66a0'), lambda p, h: [ror([(0.33, -0.31, 0.02), (0.33, -0.27, 1.45)], 0.016, 10, T())] + [ror([(0.33, -0.27, 1.43), (0.33 + d, -0.28, 1.5), (0.33 + d, -0.27, 1.72)], [0.008, 0.008, 0.003], 7, metall('#7c868f')) for d in (-0.09, 0, 0.09)]]),
        'liv': lambda: dict(hud='#eab898', haarf='#b5481c', bred=0.95, hoyde=0.98, kjole=L('#2f746b', 'lin'), bukse=None, stovler=L('#4a2d20', 'laer'), topp=L('#2f746b', 'lin'), haar='langt', langd=0.3, haarkant=lambda a: 0.45 if math.cos(a) > 0.25 else -0.4, loft=0.03, aapen=0.6, smilelokk=1, blikk=(0.1, -0.35), munn=(0.05, 0.018, -0.105, 0.0), fregner=[(x * s, -0.045 - (i % 2) * 0.014) for s in (-1, 1) for i, x in enumerate((0.055, 0.07, 0.085, 0.1))], grep=0.4, armer=[N((-0.27, -0.06, 0.96), (-0.1, -0.24, 0.98), (0.6, -0.1, 0), (0, 0, 1)), N((0.28, -0.05, 0.98), (0.2, -0.24, 1.05), (-0.6, -0.1, 0), (0, 0, 1))], ekstra=[lambda p, h: [ringer([(0, -0.22, 0.93, 0.05, 0.05), (0, -0.23, 0.98, 0.17, 0.085), (0, -0.23, 1.06, 0.18, 0.09), (0, -0.22, 1.12, 0.12, 0.06)], 24, L('#efe6d8', 'strikk')), kule((0.12, -0.25, 1.13), (0.075, 0.075, 0.075), hud('#eab898')), kule((0.12, -0.24, 1.16), (0.079, 0.079, 0.06), L('#e8c25a', 'strikk'))] + [kule((0.12 + s * 0.026, -0.322, 1.135), 0.008, enkel('#1a1010', 0.1), 8, 6) for s in (-1, 1)]]),
        'jo': lambda: dict(hud='#c98a63', haarf='#4a2c1b', bred=1.1, hoyde=1.0, bukse=L('#54402f', 'lin'), stovler=L('#3d2a20', 'laer'), topp=L('#5b7a3e', 'lin'), belte='#3b2318', haar='kort', skjegg=(320, 0.08, 1.0), munn=(0.05, 0.016, -0.108, 0.0), armer=[ned[0], N((0.33, 0, 1.0), (0.35, -0.2, 1.1), (0, -0.4, 0.7), (-0.5, 0, 0.6))], ekstra=[lue('#b8392c'), oks((0.35, -0.3, 0.98), (0.35, -0.42, 1.45))]),
        'sam': lambda: dict(hud='#4f2e20', haarf='#17100f', bred=1.0, hoyde=1.04, bukse=L('#3f5f8a', 'denim'), stovler=L('#5a3824', 'laer'), topp=L('#d0702a', 'strikk'), haar='krull', haarkant=lambda a: 0.45 if math.cos(a) > 0.3 else -0.2, loft=0.02, munn=(0.066, 0.026, -0.098, 0.034), smilelokk=0.8, fot=[(-0.12, -0.16, 0), (0.12, 0.14, 0.03)], armer=[N((-0.31, -0.02, 1.15), (-0.34, -0.12, 1.4), (0, -0.1, 1), (1, 0, 0)), N((0.27, -0.05, 1.05), (0.2, -0.16, 1.2), (0, 0.3, 1), (-1, 0, 0))], ekstra=[lambda p, h: [kule((0.12, 0.27, 1.2), (0.24, 0.17, 0.28), L('#bfa27a', 'lin'), 24, 16, f=lambda q: 1 + 0.05 * mnoise.noise(q * 3)), torus((0.16, 0.12, 1.42), 0.05, 0.018, L('#8a3b2c'))]]),
        'wren': lambda: dict(hud='#d09a70', haarf='#a8501f', bred=0.95, hoyde=1.0, bukse=L('#6d675c', 'lin'), stovler=L('#5a3824', 'laer'), topp=L('#2c6660', 'lin'), belte='#4a2c1e', knapper=[0.86, 0.97, 1.08], skjerf=1, haar='langt', langd=0.12, munn=(0.05, 0.018, -0.105, 0.0), smilelokk=0.6, armer=ned, ekstra=[hatt('#d9b361', 'straa', 0.4, '#b0382e', '#3f6fae'), skjerf('#c23f30', '#e8b04a', True, 'strikk')]),
        # barna: arver hår og hud fra to voksne
        'pip': lambda: dict(barn=1, hud='#a86a45', haarf='#a3441b', bred=0.95, hoyde=0.62, bukse=L('#3f5f8a', 'denim'), stovler=L('#5a3824', 'laer'), topp=L('#c23f30', 'strikk'), haar='krull', haarkant=lambda a: 0.42 if math.cos(a) > 0.3 else -0.45, loft=0.08, haarn=520, aapen=0.95, smilelokk=1, munn=(0.066, 0.028, -0.095, 0.045), fot=[(-0.13, -0.22, 0.0), (0.13, 0.2, 0.09)], armer=opp),
        'tilde': lambda: dict(barn=1, hud='#d9a47c', haarf='#d3a03e', bred=0.92, hoyde=0.66, bukse=L('#6d4a86', 'lin'), stovler=L('#4a2d20', 'laer'), topp=L('#2f6f6a', 'stripe', '#efe6d0'), haar='bakover', haarkant=lambda a: 0.45 if math.cos(a) > 0.2 else -0.5, flette=[[(s * 0.17, 0.02, 1.42), (s * 0.23, 0.0, 1.32), (s * 0.22, -0.03, 1.18)] for s in (-1, 1)], aapen=0.9, smilelokk=1, munn=(0.062, 0.026, -0.098, 0.036), fot=[(-0.12, 0.16, 0.06), (0.12, -0.18, 0)], armer=[opp[0], ned[1]]),
        'odd': lambda: dict(barn=1, hud='#e6b492', haarf='#5b3a22', bred=0.98, hoyde=0.56, bukse=L('#6b4b32', 'lin'), stovler=L('#4a2d20', 'laer'), topp=L('#dba53a', 'stripe', '#a35f1a'), haar='kort', aapen=1.0, munn=(0.045, 0.014, -0.105, 0.0), rodme=0.9, armer=ned, ekstra=[lue('#3f6fae')]),
        'nia': lambda: dict(barn=1, hud='#5d3726', haarf='#1c1211', bred=0.95, hoyde=0.6, bukse=L('#3f5f8a', 'denim'), stovler=L('#a8322b', 'laer'), topp=L('#c96d80', 'strikk'), haar='krull', haarkant=lambda a: 0.45 if math.cos(a) > 0.3 else -0.3, loft=0.03, knute=(-0.12, 0.05, 1.68, 0.075), aapen=1.0, smilelokk=1, munn=(0.066, 0.028, -0.095, 0.045), armer=opp),
    }
    o = F[navn](); o['navn'] = navn; o.update(extra)
    if o.get('barn'): o.setdefault('hodeb', 1.08); o['oye'] = 0.045
    return o
