// Vinteren: snø på det som står ute, nakne trekroner og årstidsikoner. Hvert bilde har samme mål og fotpunkt som originalen, og heter det samme med _v til slutt
'use strict';
const { Bilde, E, P, K, S, F, PI, INK, W, bland, rampe, tone, stoy, mykstoy, ny, form, tilfeldig } = require('./kunst.js');
const SNO = rampe('#5870b4', '#93abdc', '#cfdef5', '#ffffff'), IS = rampe('#2c5c9c', '#5f9fd0', '#a9d8ee', '#f2fdff'), KVIST = rampe('#1a1228', '#3c2434', '#6c4640', '#a87c5c'), LYSKVIST = rampe('#3a3350', '#7a7290', '#b9b2b8', '#f4eee4'), STRAA = rampe('#4a3a3c', '#8a7050', '#c4a870', '#f0e2b4'), KANT = '#0a0a1e', SNOKANT = '#2c3a70';
const kopi = u => { const v = new Bilde(u.b, u.h); v.d.set(u.d); return v; };
const hent = (u, x, y) => { const k = (y * u.b + x) * 4; return '#' + [0, 1, 2].map(e => u.d[k + e].toString(16).padStart(2, '0')).join(''); };
const inni = (u, x, y) => u.a(x, y) && u.a(x - 1, y) && u.a(x + 1, y) && u.a(x, y - 1) && u.a(x, y + 1); // innenfor omrisset
const farg = (u, f) => { for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y)) u.p(x, y, f(hent(u, x, y), x, y), u.a(x, y)); return u; };

// mosen på stammer og stubber blir til snø
const utenMose = u => farg(u, (f, x, y) => { const [r, g, b] = [1, 3, 5].map(k => parseInt(f.slice(k, k + 2), 16)); return g > r + 12 && g > b + 12 ? SNO[4 + (x + y) % 3] : f; });

// Legger snø der f(x, y) er sann: hvit på toppen, blå i underkant og skygge på det som ligger under. ut: snøen kan bule utenfor omrisset
function sno(u, f, o = {}) {
  const { b, h } = u, m = new Uint8Array(b * h), er = (x, y) => x >= 0 && y >= 0 && x < b && y < h && m[y * b + x], fro = o.fro || 1;
  for (let y = 1; y < h - 1; y++) for (let x = 1; x < b - 1; x++) if ((o.ut || inni(u, x, y)) && f(x, y)) m[y * b + x] = 1;
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (er(x, y)) { let n = 0; while (n < 5 && er(x, y + n + 1)) n++; let t = 0; while (t < 4 && er(x, y - t - 1)) t++; let L = n === 0 ? 0.42 : n === 1 ? 0.66 : n === 2 ? 0.84 : 0.95; if (t === 0) L += 0.14; if (!er(x + 1, y)) L -= 0.16; if (o.tekst) L += o.tekst(x, y); u.p(x, y, SNO[Math.max(1, Math.min(6, Math.round((L + (stoy(x >> 1, y >> 1, fro) - 0.5) * 0.12) * 6)))]); }
    else if (er(x, y - 1) && inni(u, x, y)) u.p(x, y, bland(hent(u, x, y), '#141c48', 0.45));
  if (o.ut) { const q = []; for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (!u.a(x, y) && (er(x - 1, y) || er(x + 1, y) || er(x, y - 1) || er(x, y + 1))) q.push([x, y]); q.forEach(([x, y]) => u.p(x, y, SNOKANT)); }
  return u;
}
// snø på alt som vender opp: d er hvor dypt den ligger, og nedkanten går i bølger
const topp = (u, d, fro = 1, til = 1e9) => { const Y = Array.from({ length: u.b }, (_, x) => { let y = 0; while (y < u.h && !u.a(x, y)) y++; return y; }); return sno(u, (x, y) => y - Y[x] <= d * (0.55 + mykstoy(x / 4.5, fro, 7) * 0.9) && y < til, { fro }); };
// snøen dekker taket fra y0 og ned til y1, med bølget nedkant
const taksno = (u, y0, y1, fro = 1, x1 = 1e9) => sno(u, (x, y) => y >= y0 && x < x1 && y < y1 + mykstoy(x / 5, fro, 11) * 9, { fro });
const hauger = (u, q, o) => sno(u, (x, y) => q.some(([a, b, rx, ry]) => ((x - a) / rx) ** 2 + ((y - b) / (y > b ? ry * 0.55 : ry)) ** 2 <= 1), o);
const istapp = (u, x, y, l) => { for (let j = 0; j < l; j++) { u.p(x, y + j, IS[j > l - 3 ? 6 : 5]); if (j < l * 0.55) u.p(x + 1, y + j, IS[3]); } };

// gran: baret bærer snøen i trapper, tykkest ytterst på greinene
const gran = (u, i) => { const c = u.b / 2, h = u.h - 8; return sno(u, (x, y) => { const t = (y - 2) / h, q = (x - c) / Math.max(1, t * (u.b - 8) / 2), n = mykstoy(x / 3.2, y / 2.6, i + 3), r = t * (3.4 - i * 0.35) - Math.abs(q) * 0.42 + mykstoy(x / 5, i, 9) * 0.5, f = ((r % 1) + 1) % 1; return t < 0.2 || f < 0.44 + (n - 0.5) * 0.5; }, { fro: i + 2, tekst: x => (x - c) / u.b * -0.3 }); };
// naken krone: greiner i vifte fra bunnen av klasen, med snø på oversiden
const krone = (u, r, fro, o = {}) => ny(u.b, u.h, c => { const rnd = tilfeldig(fro * 37 + 5), cx = u.b / 2, cy = u.h / 2, rx = cx - 3, ry = cy - 4, ut = [];
  const gren = (x, y, a, l, t) => { const n = Math.ceil(l); for (let i = 0; i < n; i++) { x += Math.cos(a); y += Math.sin(a); a += (rnd() - 0.5) * 0.16; if (((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 > 1) return; for (let k = 0; k < t; k++) c.p(x + k, y, r[Math.max(1, Math.min(6, 4 - k * 2 + (rnd() < 0.3 ? 1 : 0)))]); if (t > 1) c.p(x, y + 1, r[1]); if (i > 3 && rnd() < 0.1) gren(x, y, a + (rnd() < 0.5 ? -1 : 1) * (0.5 + rnd() * 0.4), l * 0.5, 1); } if (l > 5) { gren(x, y, a - 0.4 - rnd() * 0.25, l * 0.62, Math.max(1, t - 1)); gren(x, y, a + 0.35 + rnd() * 0.25, l * 0.62, Math.max(1, t - 1)); } ut.push([x, y]); };
  [-2.7, -2.1, -1.57, -1.0, -0.42].forEach(a => gren(cx, u.h - 7, a + (rnd() - 0.5) * 0.2, u.b * 0.27, 3));
  if (o.blad) ut.forEach(([x, y]) => { if (rnd() < 0.6) { c.flate(x - 1, y, 3, 2, o.blad[3]); c.p(x, y, o.blad[5]); c.p(x + 1, y + 1, o.blad[1]); } });
  // snøen legger seg der greinen har luft over seg
  const q = []; for (let y = 2; y < u.h - 6; y++) for (let x = 1; x < u.b - 1; x++) if (c.a(x, y) && !c.a(x, y - 1) && (c.a(x - 1, y) || c.a(x + 1, y) || c.a(x - 1, y + 1) || c.a(x + 1, y + 1)) && mykstoy(x / 3, y / 3, fro) > 0.2) q.push([x, y]);
  q.forEach(([x, y]) => { c.p(x, y - 1, W); if (stoy(x, y, fro) > 0.35) c.p(x, y, SNO[4]); if (mykstoy(x / 5, y / 4, fro + 5) + (cy - y) / u.h * 0.6 > 0.5) { c.flate(x - 1, y - 2, 3, 2, W); c.p(x + 1, y - 1, SNO[4]); c.p(x, y, SNO[3]); } }); c.kontur(o.kant || '#1c1a3c'); });
// visne vekster: farget mot halm og rim, med en liten fonn ved foten
const vissen = (u, k, o = {}) => { const v = farg(kopi(u), (f, x, y) => { const q = parseInt(f.slice(1, 3), 16) * 0.3 + parseInt(f.slice(3, 5), 16) * 0.59 + parseInt(f.slice(5, 7), 16) * 0.11, c = STRAA[Math.min(6, Math.round(1 + q / 255 * 5.4))]; return stoy(x, y, 4) > 0.8 ? SNO[5] : bland(f, c, k); }); if (o.fonn) hauger(v, o.fonn, { ut: 1, fro: 3 }); return v; };

const HUSFOT = [[18, 142, 10, 6], [34, 144, 12, 6], [50, 144, 9, 5], [108, 144, 10, 5], [122, 143, 12, 7], [138, 143, 7, 6]];
const VINTER = {
  ...Object.fromEntries([0, 1, 2, 3].map(i => ['gran' + i, u => gran(kopi(u), i)])),
  ...Object.fromEntries([0, 1, 2].flatMap(i => [['eik' + i, u => krone(u, KVIST, 3 + i)], ['gull' + i, u => krone(u, LYSKVIST, 13 + i, { blad: F.gul, kant: '#2a2450' })], ['lilla' + i, u => krone(u, KVIST, 23 + i, { blad: F.rosa })]])),
  ...Object.fromEntries(['stamme', 'bjork'].map(n => [n, u => { const v = utenMose(kopi(u)), s = n === 'bjork' ? 5 : 6; sno(v, (x, y) => (x < 19 && y > 20 && y < 54 && mykstoy(x / 2, y / 6, 3) > 0.52 && !inni(v, x - 3, y)) || (x > 23 && y < 26 && !inni(v, x, y - 3))); return hauger(v, [[13, 62, 8, s], [21, 63, 10, s + 1], [29, 63, 7, s - 1]], { ut: 1, fro: 2 }); }])),
  stubbe: u => hauger(hauger(utenMose(kopi(u)), [[14, 7.5, 10, 6], [19, 8, 7, 5]], { ut: 1 }), [[6, 23, 6, 4], [24, 23, 6, 4]], { ut: 1, fro: 4 }),
  ...Object.fromEntries([0, 1, 2].map(i => ['berg' + i, u => hauger(topp(kopi(u), 13, i + 2), [[13, 32, 8, 3.4], [36, 26 + i, 7, 3], [9, 46, 8, 4], [38, 46, 9, 4]], { fro: i + 1 })])),
  // hus: tykt teppe på taket som slipper stein og tegl fram nederst, snø på pipe og karmer, og istapper under raftet
  hus: u => { const v = kopi(u), bunn = x => 73 + mykstoy(x / 9, 1, 5) * 13;
    sno(v, (x, y) => y >= 14 && y < bunn(x) && P([[25, 15], [131, 15], [153, 88], [3, 88]])(x, y) && !(y < 50 && y > 13 && x > 102 && x < 124 && y < 19), { ut: 1, fro: 3, tekst: (x, y) => (x - 78) / 156 * -0.3 + (y === 24 ? -0.2 : 0) + (y > 25 && y % 6 === 5 && mykstoy(x / 7, y, 2) > 0.4 ? -0.18 : 0) + (mykstoy(x / 16, y / 9, 8) - 0.5) * 0.34 });
    hauger(v, [[113, 6.5, 12, 5]], { ut: 1 }); hauger(v, [[27, 81, 17, 9], [45, 83, 13, 7]], { fro: 2 });
    [[27, 98], [106, 98]].forEach(([x, y]) => { hauger(v, [[x + 3, y + 23, 8, 7], [x + 11, y + 23, 9, 8], [x + 20, y + 23, 8, 7]], { fro: x }); for (let j = 0; j < 2; j++) v.flate(x + 2, y + 2 + j, 20 - j * 12, 1, '#fff2bc'); });
    hauger(v, [[79, 91, 17, 3.4]], { fro: 5 }); hauger(v, HUSFOT, { ut: 1, fro: 6 }); [9, 17, 22, 57, 63, 88, 97, 104, 134, 141, 146].forEach((x, i) => istapp(v, x, 88, 3 + Math.round(stoy(i, 3) * 6))); return v; },
  lager: u => { const v = kopi(u); sno(v, (x, y) => (y < 7 + mykstoy(x / 6, 2, 3) * 5 && y >= 1 && x > 1 && x < 110), { ut: 1, fro: 2 }); hauger(v, [[10, 79, 9, 6], [28, 80, 12, 4], [92, 80, 14, 4], [103, 79, 7, 6]], { ut: 1, fro: 4 }); [14, 25, 47, 71, 88].forEach((x, i) => istapp(v, x, 12, 3 + i % 3 * 2)); return v; },
  // hyttene: snø på hvert taklag så kantene stikker fram, på spontaket og over varebenken
  sankerhytte: u => { const v = kopi(u), b = (x, y, d) => y + mykstoy(x / 7, y, 5) * d; sno(v, (x, y) => [[[4, 64], [15, 46], [67, 46], [78, 64], [76, 67], [6, 67]], [[14, 48], [25, 29], [57, 29], [68, 48], [66, 51], [16, 51]], [[24, 32], [34, 9], [48, 9], [58, 32], [56, 35], [26, 35]]].some((q, i) => P(q)(x, y) && y < b(x, [56, 40, 24][i], 8)) || (x > 77 && y > 57 && y < b(x, 61, 5)), { fro: 4, tekst: (x, y) => (x - 41) / 80 * -0.24 + (mykstoy(x / 12, y / 8, 8) - 0.5) * 0.3 });
    hauger(v, [[41, 7, 9, 4]], { ut: 1 }); hauger(v, [[17, 97, 8, 4], [41, 70, 9, 2.6], [90, 100, 14, 2.6]], { fro: 3 }); hauger(v, [[13, 108, 10, 5], [30, 109, 9, 4], [60, 108, 11, 5], [77, 109, 6, 4], [106, 109, 6, 4]], { ut: 1, fro: 6 }); [10, 21, 58, 72].forEach((x, i) => istapp(v, x, 70, 3 + i % 3 * 2)); return v; },
  skogvokterhytte: u => { const v = kopi(u); sno(v, (x, y) => y >= 20 && y < 50 + mykstoy(x / 8, 2, 5) * 12 && !(x > 26 && x < 46 && y > 52) && P([[13, 20], [65, 20], [78, 66], [0, 66]])(x, y), { ut: 1, fro: 3, tekst: (x, y) => (x - 39) / 80 * -0.24 + (y > 25 && y % 6 === 5 && mykstoy(x / 6, y, 2) > 0.45 ? -0.18 : 0) + (mykstoy(x / 13, y / 8, 8) - 0.5) * 0.3 }); sno(v, (x, y) => x > 69 && y > 56 && y < 60 + mykstoy(x / 6, 3, 3) * 5, { ut: 1, fro: 2 });
    hauger(v, [[59, 11, 9, 4]], { ut: 1 }); hauger(v, [[36, 55, 7, 2.6], [10, 97, 8, 3], [59, 88, 9, 3], [54, 86, 3, 3], [64, 89, 3, 3], [90, 100, 14, 2.6]], { fro: 4 }); hauger(v, [[8, 108, 9, 4], [24, 109, 8, 4], [48, 109, 9, 4], [66, 109, 8, 4], [77, 109, 6, 4], [106, 109, 6, 4]], { ut: 1, fro: 5 }); [6, 21, 49, 69, 74].forEach((x, i) => istapp(v, x, 66, 3 + i % 3 * 2)); return v; },
  plante0: u => hauger(topp(vissen(u, 0.55), 2.6, 2, 20), [[13, 26, 9, 4]], { ut: 1 }), plante1: u => hauger(topp(kopi(u), 7, 3, 24), [[21, 46, 11, 4], [13, 22, 6, 2.6], [29, 21, 6, 2.6]], { ut: 1, fro: 3 }),
  baal: u => hauger(kopi(u), [[6, 15, 5, 4], [12, 11, 5, 3], [36, 11, 5, 3], [42, 15, 5, 4], [9, 21, 5, 2.6], [39, 21, 5, 2.6]], { fro: 2 }),
  busk: u => hauger(topp(kopi(u), 9, 3), [[12, 23, 6, 3], [31, 22, 7, 3], [22, 17, 6, 2.6]], { fro: 5 }),
  ...Object.fromEntries([0, 1, 2, 3].map(i => ['gress' + i, u => vissen(u, 0.85, { fonn: [[15, 22, 9 + i, 5]] })])),
  ...Object.fromEntries([0, 1].map(i => ['bregne' + i, u => vissen(u, 0.7, { fonn: [[21, 28, 13, 6]] })])),
  ...Object.fromEntries([0, 1, 2].map(i => ['blom' + i, u => vissen(u, 1, { fonn: [[12, 18, 9, 4]] })])),
  ...Object.fromEntries([[[10, 8, 6, 4], [20, 13, 5, 3]], [[7, 15, 4, 3], [21, 13, 4, 3], [14, 7, 6, 3]], [[13, 9, 7, 4], [23, 17, 4, 2.6]], [[8, 11, 3.4, 2.4], [17, 8, 3.6, 2.4], [22, 14, 3, 2.4]], [[13, 8, 7, 4], [23, 16, 4, 3]]].map((q, i) => ['sopp' + i, u => hauger(kopi(u), [...q, [15, 23, 12, 4]], { ut: 1 })])),
  siv: u => hauger(topp(vissen(u, 0.75), 2.4, 4, 30), [[17, 42, 14, 5]], { ut: 1 }),
  v_kal: u => hauger(topp(kopi(u), 5, 2), [[8, 35, 5, 2.4], [30, 35, 5, 2.4]], { fro: 2 }), v_spire: u => vissen(u, 1, { fonn: [[19, 43, 9, 4]] }),
};

// ikoner på 24 x 24 med midten som fotpunkt
const IKON = {
  t_vaar: u => { form(u, [K([[12, 14], [18, 15], [22, 20], [15, 20]])], F.gronn, { rund: 3, lys: 0.12 }); for (let i = 0; i < 5; i++) { const a = -PI / 2 + i * 2 * PI / 5; form(u, E(12 + Math.cos(a) * 5.4, 11 + Math.sin(a) * 5.4, 4.3, 3.7, a), F.rosa, { rund: 4, lys: 0.14 }); } form(u, E(12, 11, 2.8), F.gul, { rund: 3, lys: 0.1 }); },
  t_sommer: u => { for (let i = 0; i < 8; i++) { const a = i * PI / 4, c = Math.cos(a), s = Math.sin(a); u.mal(P([[12 + c * 10.6, 12 + s * 10.6], [12 + c * 6 - s * 2.6, 12 + s * 6 + c * 2.6], [12 + c * 6 + s * 2.6, 12 + s * 6 - c * 2.6]]), F.oransje[i % 2 ? 4 : 5]); } form(u, E(12, 12, 6), F.gul, { rund: 6, lys: 0.12, kant: F.oransje[3] }); },
  t_host: u => { form(u, K([[12, 1.5], [15, 6], [20, 5], [18.5, 10], [21, 14], [15, 15.5], [12, 18], [9, 15.5], [3, 14], [5.5, 10], [4, 5], [9, 6]]), F.oransje, { rund: 6 }); u.strek([[12, 5], [12, 21]], F.rod[2]); u.strek([[12, 13], [7, 9]], F.rod[2]); u.strek([[12, 13], [17, 9]], F.rod[2]); u.strek([[12, 21], [13, 22]], F.bark[2]); },
  t_vinter: u => { const s = (q, f) => q.forEach(([a, b]) => u.p(a, b, f)); for (let i = 0; i < 6; i++) { const a = PI / 2 + i * PI / 3, l = 9.5, c = Math.cos(a), d = Math.sin(a); u.strek([[12, 12], [12 + c * l, 12 + d * l]], IS[5]); [-1, 1].forEach(k => { const v = a + k * 0.85; u.strek([[12 + c * 5.4, 12 + d * 5.4], [12 + c * 5.4 + Math.cos(v) * 3.6, 12 + d * 5.4 + Math.sin(v) * 3.6]], IS[4]); }); } s([[12, 12], [11, 12], [13, 12], [12, 11], [12, 13]], W); },
  t_kald: u => { form(u, [S([[9, 5, 3.4], [9, 15, 3.4]]), E(9, 17, 5)], F.hvit, { rund: 4, lys: 0.12 }); u.mal(E(9, 17, 3.2), F.vann[4]); u.flate(8, 12, 3, 4, F.vann[4]); u.p(8, 16, IS[6]); u.p(8, 15, IS[6]); [5, 8, 11].forEach(y => u.flate(10, y, 2, 1, F.hvit[1])); [[18, 3], [18, 7], [16, 5], [20, 5], [18, 5], [17, 4], [19, 6], [17, 6], [19, 4]].forEach(([x, y]) => u.p(x, y, IS[6])); [[18, 12], [18, 14], [17, 13], [19, 13]].forEach(([x, y]) => u.p(x, y, IS[5])); },
};
const ikon = f => ny(24, 24, u => { f(u); u.kontur(KANT); });
const fnugg = ny(7, 7, u => { [[3, 0], [3, 6], [0, 3], [6, 3], [1, 1], [5, 1], [1, 5], [5, 5]].forEach(([x, y]) => u.p(x, y, W, 150)); u.flate(2, 1, 3, 5, W); u.flate(1, 2, 5, 3, W); });

// legger vinterbildene på arket. ark er listen over bilder, legg er funksjonen som legger til
function vinter(ark, legg) {
  for (const [n, f] of Object.entries(VINTER)) { const s = ark.find(a => a.navn === n); if (!s) throw Error('vinter.js finner ikke ' + n); const u = f(s.u); if (u.b !== s.u.b || u.h !== s.u.h) throw Error(n + '_v har feil mål'); legg(n + '_v', u, s.fx, s.fy); }
  for (const [n, f] of Object.entries(IKON)) legg(n, ikon(f), 12, 12); legg('snofnugg', fnugg, 3.5, 3.5);
}
module.exports = { vinter, VINTER, IKON, sno, istapp, topp, hauger, krone, vissen, kopi, taksno };
