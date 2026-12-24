// Tegn fra byens ånd: fuglen, drømmen og varselet i bålet. Ingen av dem har vinterbilder
// tegnfugl_hvit og tegnfugl_svart: sitter, _ser (ser på deg), _nikk, og _f0 til _f3 (vingeslag). Foten er der den sitter, også mens den flyr
// varsel_ulv, varsel_sverd og varsel_tre: tre bilder hver, 0 til 2, som flammene ellers. Foten er midt i bålet, og de tegnes oppå 'baal'
// drom_sky er boblen med en rolig himmel inni (midten er fotpunktet), drom_kant den hvite kanten, som legges oppå motivet, og drom_b0 til b2 er boblene ned til den som sover
'use strict';
const { E, P, K, S, INK, W, rampe, tone, stoy, mykstoy, ny, form, bland } = require('./kunst.js');
const KANT = '#0a0a1e', HVIT = rampe('#6c7cae', '#aebbe0', '#e8eefc', '#ffffff'), SVART = rampe('#07070f', '#1a1c34', '#343a62', '#7a86ba'), NEBB = rampe('#6b2a1c', '#c8641e', '#f4a834', '#ffe48a'), GRAA = rampe('#15151f', '#33343f', '#5c5e6c', '#a0a4b0');

// ---------------------------------------------------------------- fuglen, sett fra siden mot høyre. Den er større enn duene, så man ser at det er noe med den
const fugl = (svart, stil) => ny(62, 62, u => { const V = svart ? SVART : HVIT, N = svart ? GRAA : NEBB, G = 54, flyr = stil[0] === 'f', y = 4 + (flyr ? -4 : 0), nikk = stil === 'nikk' ? 5 : 0, fjaer = (a, b) => Math.sin(a * 0.9 + b * 0.55) > 0.6 ? -0.14 : 0;
  if (!flyr) for (const x of [26, 31]) { u.strek([[x, G - 8], [x + 1, G - 1]], N[2]); u.strek([[x - 2, G], [x + 4, G]], N[3]); } else u.strek([[17, G - 12], [12, G - 10]], N[2]);
  const vinge = (q, l) => form(u, K(q), V, { rund: 4, lys: l, tekst: (a, b) => Math.floor((a * 0.5 + b) / 3) % 2 ? -0.1 : 0.03 });
  if (flyr) [[[25, 27], [20, 12], [13, 3], [27, 6], [35, 26]], [[25, 27], [13, 20], [3, 18], [15, 29], [34, 31]], [[26, 30], [17, 38], [9, 49], [23, 45], [34, 32]], [[25, 28], [13, 27], [2, 30], [14, 35], [34, 33]]].slice(+stil[1], +stil[1] + 1).forEach(q => vinge(q.map(([a, b]) => [a + 3, b + y - 1]), -0.2));
  form(u, P([[19, 34 + y], [2, 38 + y - (flyr ? 4 : -4)], [1, 43 + y - (flyr ? 4 : -4)], [8, 45 + y - (flyr ? 4 : -3)], [22, 40 + y]]), V, { rund: 3, lys: -0.08, tekst: (a, b) => (b + (a >> 2)) % 3 === 0 ? -0.16 : 0 });
  form(u, K([[15, 36 + y], [22, 28 + y], [32, 26 + y], [39, 30 + y], [37, 39 + y], [28, 43 + y], [18, 41 + y]]), V, { rund: 8, lys: 0.06, tekst: fjaer });
  const hx = 40 + nikk * 0.8, hy = 22 + y + nikk * 1.6; form(u, S([[35, 31 + y, 6], [hx - 1, hy + 2, 5]]), V, { rund: 6, lys: 0.08 }); form(u, E(hx, hy, 6.4, 6), V, { rund: 5, lys: 0.12 });
  if (stil === 'ser') { u.flate(hx - 4, hy - 1, 2, 3, INK); u.flate(hx + 2, hy - 1, 2, 3, INK); u.p(hx - 4, hy - 1, svart ? '#ffd86a' : W); u.p(hx + 2, hy - 1, svart ? '#ffd86a' : W); form(u, P([[hx - 2, hy + 2], [hx + 2, hy + 2], [hx, hy + 6]]), N, { rund: 2 }); }
  else { form(u, svart ? K([[hx + 4, hy - 3], [hx + 11, hy], [hx + 14, hy + 4], [hx + 9, hy + 3.6], [hx + 4, hy + 3]]) : P([[hx + 5, hy - 2], [hx + 12, hy + 2], [hx + 5, hy + 3]]), N, { rund: 2, lys: 0.06 }); u.flate(hx + 1, hy - 2, 2, 3, INK); u.p(hx + 1, hy - 2, svart ? '#ffd86a' : W); }
  if (flyr) [[[21, 30], [14, 10], [18, 0], [30, 9], [36, 30]], [[21, 30], [7, 18], [1, 13], [22, 22], [36, 31]], [[22, 32], [12, 42], [10, 56], [26, 49], [35, 34]], [[21, 31], [6, 31], [0, 36], [16, 39], [35, 34]]].slice(+stil[1], +stil[1] + 1).forEach(q => vinge(q.map(([a, b]) => [a, b + y]), 0.1));
  else vinge([[33, 34], [24, 33], [15, 39], [6, 47], [17, 47], [28, 44], [34, 39]], -0.02);
  u.kontur(KANT); });

// ---------------------------------------------------------------- varselet: en skikkelse av flammer. Varmest inni, og flammetunger løfter seg fra alt som vender opp
const FLAMME = ['#64182a', '#b42a20', '#ee5a22', '#ff8a28', '#ffb63a', '#ffd95a', '#fff3ac'];
const skikkelse = (form_, hull, i, B = 112, H = 132) => ny(B, H, u => {
  const bolge = (x, y) => [x + Math.sin(y * 0.17 + i * 2.1) * 2.2 * (1 - y / H) + Math.sin(y * 0.41 - i * 2.1) * 0.8, y], m0 = u.maske((x, y) => form_(...bolge(x, y))), m = new Uint8Array(m0), er = (a, x, y) => x >= 0 && y >= 0 && x < B && y < H && a[y * B + x];
  // tungene: en spiss for hver sjette til tiende piksel på oversiden, og de flytter seg fra bilde til bilde
  for (let x = 1; x < B - 1; x++) for (let y = 1; y < H; y++) if (er(m0, x, y) && !er(m0, x, y - 1)) { const p = x / 9 + i * 0.34 + stoy(y >> 4, 3) * 2, k = Math.floor(p), t = 1 - Math.abs(p - k - 0.5) * 2.3, h = Math.max(0, t) * (4 + 11 * stoy(k, i, y >> 5)); for (let j = 1; j <= h && y - j > 0; j++) m[(y - j) * B + x] = 1; }
  const D = new Float32Array(B * H); for (let y = 0; y < H; y++) for (let x = 0; x < B; x++) if (m[y * B + x]) { let d = 13; for (let r = 1; r < 13 && d === 13; r++) for (const [a, b] of [[r, 0], [-r, 0], [0, -r], [r * 0.7, -r * 0.7], [-r * 0.7, -r * 0.7], [r * 0.7, r * 0.7], [-r * 0.7, r * 0.7]]) if (!er(m, Math.round(x + a), Math.round(y + b)) && y + b < H - 3) { d = r; break; } D[y * B + x] = d; }
  for (let y = 0; y < H; y++) for (let x = 0; x < B; x++) if (m[y * B + x]) { const v = D[y * B + x] / 13 * 0.74 + (mykstoy(x / 7, (y + i * 9) / 11, 3) - 0.5) * 0.42 + (y / H - 0.5) * 0.2; u.p(x, y, FLAMME[Math.max(0, Math.min(6, Math.round(v * 6 + 0.5 + (((x + y) & 1) ? 0.16 : -0.16))))]); }
  if (hull) hull(u, (x, y) => { const [a] = bolge(x, y); return Math.round(2 * x - a); }, i);
  for (let k = 0; k < 9; k++) { const x = Math.round(12 + stoy(k, i, 3) * (B - 24)), y = Math.round(3 + stoy(k, i, 5) * H * 0.5); if (!u.a(x, y)) { u.flate(x, y, 2, 2, FLAMME[2 + k % 3]); u.p(x, y + 2, FLAMME[1]); } } });
const alle = (...f) => { const g = f.map(q => typeof q === 'function' ? q : (x, y) => q.some(r => r(x, y))); return (x, y) => g.some(q => q(x, y)); };
const rot = K([[30, 131], [27, 118], [38, 108], [56, 104], [74, 108], [85, 118], [82, 131]]); // bålet under
const VARSEL = {
  // hodet rett forfra: ører, kinnpels, smalt kjeveparti
  ulv: [alle(rot, P([[22, 6], [18, 34], [24, 44], [44, 28], [38, 20]]), P([[90, 6], [94, 34], [88, 44], [68, 28], [74, 20]]), K([[30, 34], [44, 25], [68, 25], [82, 34], [89, 50], [80, 62], [70, 72], [66, 90], [56, 95], [46, 90], [42, 72], [32, 62], [23, 50]]), P([[25, 46], [9, 58], [22, 60], [14, 72], [29, 69], [27, 82], [44, 78]]), P([[87, 46], [103, 58], [90, 60], [98, 72], [83, 69], [85, 82], [68, 78]]), K([[36, 76], [56, 72], [76, 76], [73, 92], [64, 101], [48, 101], [39, 92]]), P([[36, 88], [76, 88], [82, 114], [30, 114]])), (u, X, i) => {
    const pol = (q, f) => u.mal(P(q.map(([x, y]) => [X(x, y), y])), f); for (const s of [0, 1]) { const x = a => s ? 112 - a : a; pol([[x(26), 15], [x(24), 33], [x(35), 27]], FLAMME[1]); pol([[x(33), 44], [x(38), 45], [x(51), 56], [x(42), 57], [x(35), 52]], '#2a0a18'); pol([[x(36), 47], [x(39), 47.5], [x(48), 54.6], [x(42), 55], [x(38), 51.5]], '#fffbe0'); u.flate(X(x(42), 51) - (s ? 1 : 0), 50, 2, 4, '#7a1420'); u.strek([[X(x(32), 41), 41], [X(x(50), 52), 52]], FLAMME[1]); }
    pol([[46, 73], [66, 73], [64, 80], [57, 85], [55, 85], [48, 80]], '#2a0a18'); u.flate(X(51, 75), 75, 4, 1, FLAMME[2]); pol([[56, 85], [57, 85], [57, 90], [56, 90]], '#5a1420'); pol([[40, 87], [56, 91], [72, 87], [67, 98], [45, 98]], '#3c0c1a'); for (const x of [44, 64]) pol([[x, 89], [x + 4, 90], [x + 2, 96]], '#fffbe0'); if (i === 1) u.flate(X(56, 95), 94, 1, 2, FLAMME[2]); }],
  // sverdet står på odden i glørne
  sverd: [alle(rot, P([[46, 46], [66, 46], [65, 108], [56, 126], [47, 108]]), S([[30, 45, 5], [56, 42, 5], [82, 45, 5]]), S([[56, 40, 4.6], [56, 18, 4.6]]), E(56, 12, 7.4)), (u, X) => { for (let y = 50; y < 104; y++) { u.flate(X(55, y), y, 2, 1, '#fffbe0'); u.p(X(49, y), y, FLAMME[2]); u.flate(X(62, y), y, 2, 1, FLAMME[1]); } for (let y = 20; y < 38; y += 5) u.strek([[X(52, y), y + 2], [X(60, y), y]], FLAMME[1]); u.mal(E(X(56, 12), 12, 3), '#fffbe0'); for (const x of [34, 78]) u.mal(E(X(x, 45), 45, 2), FLAMME[1]); }],
  // treet i full krone
  tre: [alle(rot, S([[56, 124, 10], [55, 96, 6.5], [56, 70, 6]]), S([[56, 90, 4], [36, 68, 4]]), S([[56, 86, 4], [78, 64, 4]]), E(30, 58, 17, 14), E(82, 56, 17, 14), E(56, 60, 19, 14), E(42, 36, 18, 15), E(71, 35, 17, 15), E(56, 24, 16, 13)), (u, X) => { for (const [x, y, X2, Y2] of [[56, 118, 55, 74], [55, 92, 38, 70], [56, 88, 76, 66], [55, 74, 46, 48], [55, 74, 66, 46]]) { u.strek([[X(x, y), y], [X(X2, Y2), Y2]], '#7a1420'); u.strek([[X(x, y) + 1, y], [X(X2, Y2) + 1, Y2]], '#b42a20'); } for (let k = 0; k < 26; k++) { const x = 18 + Math.round(stoy(k, 1) * 76), y = 14 + Math.round(stoy(k, 2) * 52); if (u.a(X(x, y), y)) { u.flate(X(x, y), y, 3, 2, '#fffbe0'); u.flate(X(x, y) - 1, y + 2, 3, 1, FLAMME[2]); } } }],
};

// ---------------------------------------------------------------- drømmen
const BOBLE = [[24, 52, 18, 17], [48, 34, 24, 20], [84, 26, 28, 21], [124, 24, 30, 20], [164, 30, 27, 21], [194, 48, 21, 19], [176, 68, 26, 18], [136, 76, 32, 18], [92, 77, 32, 18], [52, 70, 27, 18], [110, 50, 70, 30]], DB = 220, DH = 104, HIMMEL = rampe('#241a50', '#4a2f80', '#8a58b0', '#d98ab0', '#f8c0a0');
const DYP = (() => { const er = (x, y) => BOBLE.some(([a, b, c, d]) => ((x - a) / c) ** 2 + ((y - b) / d) ** 2 < 1), D = new Float32Array(DB * DH); for (let y = 0; y < DH; y++) for (let x = 0; x < DB; x++) { let d = 12; for (let j = -12; j <= 12; j++) for (let i = -12; i <= 12; i++) { const l = Math.hypot(i, j); if (l < d && !er(x + i, y + j)) d = l; } D[y * DB + x] = d; } return D; })(); // hvor langt det er til kanten
const inni = (x, y, v) => DYP[y * DB + x] > v;
const sky = u => { for (let y = 0; y < DH; y++) for (let x = 0; x < DB; x++) if (inni(x, y, 1)) u.p(x, y, y > 72 + Math.sin(x * 0.05) * 2 ? tone(rampe('#1c1a48', '#3a3478', '#7a68b8'), 0.7 - (y - 72) / 44 + (mykstoy(x / 9, y / 3, 5) - 0.5) * 0.4, x, y, 0.8) : tone(HIMMEL, 0.02 + y / 76 * 0.9 + (mykstoy(x / 26, y / 6, 4) - 0.5) * 0.24, x, y, 0.9)); u.mal(E(150, 38, 9), '#ffe0c0'); u.mal(E(153, 36, 7.4), '#a868b4'); for (let i = 0; i < 26; i++) { const x = 20 + Math.round(stoy(i, 1) * 180), y = 8 + Math.round(stoy(i, 2) * 34); if (inni(x, y, 6)) u.p(x, y, i % 4 ? '#c8b8f0' : W); } };
const kant = u => { for (let y = 0; y < DH; y++) for (let x = 0; x < DB; x++) { const d = DYP[y * DB + x]; if (d > 0 && d <= 2.3) u.p(x, y, W); else if (d > 0 && d <= 3.3) u.p(x, y, '#cdb8f4'); else if (d > 0 && d <= 6 && (x + y) % 2) u.p(x, y, '#cdb8f4', 170); else if (d > 0 && d <= 9 && x % 2 && y % 2) u.p(x, y, '#cdb8f4', 130); } u.kontur('#3a2a6a'); };
const boble = r => u => { const c = r + 2; u.mal(E(c, c * 0.9, r, r * 0.8), W); u.mal(E(c, c * 0.9, r - 1.6, r * 0.8 - 1.6), '#b79be8'); u.mal(E(c + 1, c * 0.9 + 1, Math.max(0.5, r - 3), Math.max(0.5, r * 0.8 - 3)), '#8a68c8'); u.kontur('#3a2a6a'); };

function aand(legg) {
  for (const [i, n] of ['hvit', 'svart'].entries()) for (const s of ['', 'ser', 'nikk', 'f0', 'f1', 'f2', 'f3']) legg('tegnfugl_' + n + (s ? '_' + s : ''), fugl(i, s), 28, 54);
  for (const [n, [f, h]] of Object.entries(VARSEL)) for (const i of [0, 1, 2]) legg('varsel_' + n + i, skikkelse(f, h, i), 56, 124);
  legg('drom_sky', ny(DB, DH, sky), 110, 52); legg('drom_kant', ny(DB, DH, kant), 110, 52); [9, 6, 4].forEach((r, i) => legg('drom_b' + i, ny(r * 2 + 5, r * 2 + 4, boble(r)), r + 2, r + 1));
}
module.exports = { aand };
if (require.main === module) { // prøveark: node Verktoy/aand.js <fil>
  const b = {}, { Bilde } = require('./kunst.js'), { ark } = require('./arkles.js'), c = new Bilde(960, 560), s = (n, x, y, o) => { const q = b[n] || ark(n); if (!q) throw Error(n); c.legg(q.u, Math.round(x - q.fx), Math.round(y - q.fy), o); }; aand((n, u, fx, fy) => { b[n] = { u, fx, fy }; }); c.flate(0, 0, 960, 560, '#2f7d4c'); c.flate(0, 130, 960, 430, '#1d3f4c');
  ['hvit', 'svart'].forEach((n, i) => ['', '_ser', '_nikk', '_f0', '_f1', '_f2', '_f3'].forEach((e, j) => s('tegnfugl_' + n + e, 34 + (i * 7 + j) * 62, 70))); s('due', 910, 70);
  Object.keys(VARSEL).forEach((n, i) => [0, 1, 2].slice(0, i ? 2 : 3).forEach(j => { const x = 70 + (i ? i * 2 + 1 + j : j) * 125; s('baal', x, 290); s('varsel_' + n + j, x, 286); })); s('f_ida', 930, 300);
  s('drom_sky', 140, 420); s('drom_kant', 140, 420); s('drom_sky', 400, 420); s('hus', 350, 480, {}); s('drom_kant', 400, 420); [0, 1, 2].forEach(i => s('drom_b' + i, 560 + i * 30, 420));
  require('fs').writeFileSync(process.argv[2] || '/tmp/aand.png', c.skala(2).png());
}
