// Graver, smie og gruveinngang, med snøutgaver. Mål er fra fotpunktet, i bildepiksler.
// smie står på 4 x 3 ruter som huset, og varene ligger på bordet midt på -46, 12 over. gruveinngang står på 3 x 2 som hyttene, og varene ligger på vogna midt på 35, 12 over, 30 bred
// smie_ild0 og smie_ild1 har smias fotpunkt og legges oppå, vekselvis, når noen arbeider. Uten dem er det bare glør
'use strict';
const { E, P, K, S, F, INK, W, rampe, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, istapp, topp, hauger, kopi } = require('./vinter.js'), { tak } = require('./husdeler.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), FJELL = rampe('#12142c', '#2c3558', '#5a6888', '#a4b2bc'), SKIFER = rampe('#141a3a', '#2f4272', '#5876a8', '#a8c4dc'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), LILLA = rampe('#1c1444', '#54308a', '#b04cae', '#f58cb4', '#ffe2dc'), KANT = '#0a0a1e';
const mur = (u, q, fro, lys = 0) => form(u, P(q), STEIN, { rund: 5, lys, tekst: (x, y) => { const r = Math.floor(y / 8), X = x + (r % 2) * 7, k = Math.floor(X / 14); return (y % 8 === 0 || X % 14 === 0 ? -0.34 : y % 8 === 1 ? 0.1 : 0) + (stoy(k, r, fro) - 0.5) * 0.2; } });
const fot = (u, x, n, G) => { for (let i = 0; i < n; i++) form(u, E(x + i * 9.7, G - 2 + (i % 2) * 2, 6, 4.8), STEIN, { rund: 4, lys: (stoy(i, 4) - 0.5) * 0.2 }); };

// gravene: jord foran, og blomster eller gress ved foten
const jord = u => form(u, E(17, 34, 14, 4.4), F.jord, { rund: 4, lys: 0.06, tekst: (x, y) => (stoy(x, y, 3) - 0.5) * 0.3 });
const GRAV = {
  grav0: u => { jord(u); form(u, K([[6, 33], [6, 14], [10, 6], [17, 3], [24, 6], [28, 14], [28, 33]]), STEIN, { rund: 7, lys: 0.06, tekst: (x, y) => (mykstoy(x / 4, y / 4, 2) - 0.5) * 0.24 }); [[16, 10, 3, 12], [12, 13, 11, 3]].forEach(q => u.flate(...q, STEIN[1])); u.flate(19, 11, 1, 2, STEIN[6]); lov(u, [[8, 33, 6, 3], [26, 33, 6, 3]], EIK, 4, { prikk: [10, LILLA] }); },
  grav1: u => { jord(u); planke(u, 14, 5, 6, 29, F.tre, 4, { lys: 0.04 }); planke(u, 6, 12, 22, 6, F.tre, 7, { lys: 0.1 }); u.strek([[13, 11], [20, 18]], F.puss[4]); u.strek([[20, 11], [13, 18]], F.puss[2]); lov(u, [[9, 33, 6, 3], [25, 34, 5, 3]], EIK, 9, { prikk: [8, F.gul] }); },
  grav2: u => { jord(u); form(u, P([[3, 33], [4, 17], [9, 13], [25, 13], [30, 17], [31, 33]]), STEIN, { rund: 5, lys: 0.02, tekst: (x, y) => (mykstoy(x / 4, y / 4, 7) - 0.5) * 0.3 + (Math.abs(x - 24 + (y - 14) * 0.5) < 0.6 && y < 24 ? -0.35 : 0) }); [[9, 19, 13], [11, 23, 11], [13, 27, 7]].forEach(([x, y, b]) => { u.flate(x, y, b, 1, STEIN[1]); u.flate(x, y + 1, b, 1, STEIN[5]); }); lov(u, [[10, 14, 6, 2.6], [5, 32, 5, 3], [28, 34, 6, 3]], EIK, 6, { prikk: [6, F.rosa] }); },
};
const krans = u => { form(u, E(9, 7, 7.4, 5.4), EIK, { rund: 3 }); lov(u, [[4, 7, 3, 3], [14, 7, 3, 3], [9, 3, 4, 2], [9, 11, 4, 2]], EIK, 5, { prikk: [9, F.rosa] }); u.mal(E(9, 7, 2.6, 1.8), F.jord[2]); };

const IX = 107, bue = [E(IX, 110, 19, 16), P([[IX - 19, 110], [IX + 19, 110], [IX + 19, 127], [IX - 19, 127]])];
const smie = u => { const G = 144; mur(u, [[116, 5], [142, 5], [144, G - 20], [114, G - 20]], 3); planke(u, 111, 2, 36, 6, STEIN, 2, { lys: 0.1 }); u.flate(120, 3, 18, 2, INK);
  u.flate(14, 66, 132, G - 66, '#150d1c'); mur(u, [[15, 70], [145, 70], [145, G - 4], [15, G - 4]], 5, -0.22);
  mur(u, [[80, 86], [134, 86], [138, G], [76, G]], 7, 0.04); u.mal(bue, '#1c0c16'); // ildstedet, med glør som ligger igjen
  for (let y = 119; y < 127; y++) for (let x = IX - 18; x < IX + 18; x++) { const h = 125 - y - Math.sin((x - IX + 18) / 36 * Math.PI) * 6; if (h < 0) { const t = stoy(x >> 1, y >> 1, 5); u.p(x, y, t > 0.86 ? '#ffb03c' : t > 0.66 ? '#d8481e' : t > 0.4 ? '#6a1c22' : '#2e1420'); } } planke(u, 73, 127, 68, 6, STEIN, 4, { lys: 0.12 });
  planke(u, 22, 82, 48, 4, F.tre, 3); [28, 39, 50, 61].forEach((x, i) => { planke(u, x, 86, 3, 18, F.tre, i, { lys: 0.1 }); form(u, [P([[x - 4, 99], [x + 7, 99], [x + 7, 106], [x - 4, 106]]), K([[x - 5, 101], [x + 3, 98], [x + 6, 105], [x - 3, 109]]), K([[x - 5, 105], [x, 99], [x + 5, 99], [x + 8, 105], [x + 2, 102]]), P([[x, 99], [x + 4, 99], [x + 3, 110], [x + 1, 110]])][i], F.jern, { rund: 3, lys: 0.04 }); });
  [[11, 0], [140, 3]].forEach(([x, f]) => planke(u, x, 62, 9, G - 62, F.tre, f + 2, { lys: 0.04 })); fot(u, 14, 14, G);
  // bordet varene ligger på
  [18, 45].forEach(x => planke(u, x, G - 10, 5, 11, BARK, x, { lys: 0.1 })); planke(u, 15, G - 14, 39, 6, F.tre, 5, { lys: 0.14, spiker: 1 }); u.flate(15, G - 8, 39, 1, INK);
  { u.mal(P([[22, 27], [110, 27], [158, 72], [2, 72]]), INK); tak(u, u.maske(P([[23, 28], [109, 28], [154, 70], [5, 70]])), SKIFER, 3); planke(u, 20, 24, 94, 6, F.tre, 2, { lys: 0.1 }); u.flate(4, 70, 152, 1, BARK[4]); u.flate(4, 71, 152, 1, BARK[1]); }
  lov(u, [[28, 67, 12, 4], [84, 32, 8, 4]], EIK, 5); u.kontur(KANT); };
// flammene: bare det som ligger inni ildstedet, i to utgaver
const ILD = { b: 42, h: 36, x: IX - 21, y: 92 }, ild = i => ny(ILD.b, ILD.h, u => { const m = u.maske(bue.map(f => (x, y) => f(x + ILD.x, y + ILD.y))); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const X = x - 21, d = Math.hypot(X / 18, (y - 34) / (28 + Math.sin(X * 0.55 + i * 2.4) * 5)) + Math.sin(x * 0.9 + i * 3) * 0.08; u.p(x, y, d < 0.36 ? '#fff0a0' : d < 0.58 ? '#ffc23c' : d < 0.8 ? '#ff7a26' : d < 1 ? '#c8321e' : d < 1.16 ? '#6a1c22' : '#2a0d14'); } });
const ambolt = varm => u => { form(u, K([[10, 16], [30, 16], [32, 31], [8, 31]]), BARK, { rund: 5, tekst: x => x % 4 === 0 ? -0.15 : 0 }); u.flate(9, 24, 23, 2, F.jern[3]); form(u, P([[2, 6], [34, 5], [38, 8], [28, 13], [25, 18], [13, 18], [11, 13], [4, 11]]), F.jern, { rund: 4, lys: 0.05 }); if (varm) { u.flate(12, 2, 16, 4, '#d8481e'); u.flate(13, 2, 14, 3, '#ff9a3c'); u.flate(15, 2, 10, 1, '#fff0a0'); } };

// gruveinngangen: en bergknaus med stokker rundt hullet, stigen som går ned, og en lav vogn på skinner
const GX = 42, gruve = u => { const G = 108, berg = (q, fro, lys) => form(u, P(q), FJELL, { rund: 11, lys, tekst: (x, y) => (mykstoy(x / 7, y / 5, fro) - 0.5) * 0.42 + (Math.abs((x * 0.6 + y + fro * 9) % 23 - 11) < 0.8 ? -0.22 : 0) });
  berg([[10, 50], [16, 30], [28, 21], [36, 9], [52, 7], [62, 17], [72, 24], [80, 46], [74, 80], [14, 80]], 3, 0.02); berg([[56, 104], [60, 58], [72, 42], [83, 52], [88, 76], [86, 104]], 5, -0.02); berg([[3, 105], [3, 70], [10, 46], [21, 38], [29, 56], [30, 105]], 8, 0.05);
  for (const [x, y, f] of [[14, 62, F.kobber], [73, 58, F.kobber], [55, 20, F.kobber], [78, 74, F.jern], [26, 28, F.jern]]) [[0, 0], [5, 3], [-2, 5]].forEach(([a, b], i) => form(u, E(x + a, y + b, 2.6 - i * 0.4, 2), f, { rund: 2, lys: 0.12 })); // malmen skinner i berget
  u.flate(24, 48, 37, G - 48, '#07071a'); for (let y = 50; y < G; y++) for (let x = 26; x < 59; x++) if (stoy(x >> 1, y >> 1, 4) > 0.8 + (y - 50) / 300) u.p(x, y, '#15183a'); // hullet
  for (let i = 0; i < 6; i++) { planke(u, GX - 7, 66 + i * 7, 15, 3, F.tre, i, { lys: 0.12 - (5 - i) * 0.02 }); } for (const x of [GX - 10, GX + 7]) planke(u, x, 60, 4, G - 60, F.tre, x, { lys: 0.02 });
  form(u, P([[25, G - 9], [60, G - 9], [64, G], [21, G]]), F.jord, { rund: 3, lys: -0.06, tekst: (x, y) => (stoy(x, y, 3) - 0.5) * 0.3 }); u.mal(E(GX, G - 8, 13, 3.4), '#07071a'); for (const x of [GX - 10, GX + 7]) planke(u, x, 88, 4, 13, F.tre, x, { lys: 0.02 }); planke(u, GX - 7, 94, 15, 3, F.tre, 5, { lys: 0.12 });
  for (const x of [20, 57]) planke(u, x, 44, 8, G - 43, F.tre, x, { lys: 0.04 }); planke(u, 14, 38, 57, 9, F.tre, 4, { lys: 0.12, spiker: 1 }); [[[29, 58], [38, 48]], [[56, 58], [47, 48]]].forEach(q => form(u, S(q.map(p => [...p, 2])), BARK, { rund: 2, lys: 0.12 }));
  u.strek([[51, 47], [51, 53]], F.jern[2]); form(u, P([[48, 53], [55, 53], [55, 62], [48, 62]]), F.jern, { rund: 2 }); u.flate(49, 55, 5, 6, F.gul[4]); u.flate(50, 56, 3, 4, '#fff0a0'); // lykta
  for (let i = 0; i < 8; i++) planke(u, 70 + i * 5.4, G - 2, 3, 5, BARK, i, { lys: 0.06 }); u.flate(68, G - 1, 45, 1, F.jern[5]); u.flate(68, G + 2, 45, 1, F.jern[4]);
  for (const x of [80, 104]) { form(u, E(x, G - 4, 4.4), F.jern, { rund: 3 }); u.flate(x - 1, G - 5, 2, 2, INK); } planke(u, 73, G - 14, 38, 7, F.tre, 6, { lys: 0.1, spiker: 1 }); [73, 108].forEach(x => planke(u, x, G - 24, 4, 17, BARK, x, { lys: 0.1 }));
  lov(u, [[14, 44, 9, 4], [40, 11, 10, 4], [73, 44, 8, 4], [6, G - 4, 6, 4], [66, G - 5, 5, 4]], EIK, 7, { prikk: [5, F.gul] }); u.kontur(KANT); };

const SNOE = {
  // skifertaket er varmt rundt pipa, så snøen har smeltet der
  smie: u => { const v = kopi(u), bunn = x => 58 + mykstoy(x / 9, 1, 5) * 11; sno(v, (x, y) => y >= 20 && y < bunn(x) && P([[21, 21], [111, 21], [156, 72], [4, 72]])(x, y) && Math.hypot(x - 122, (y - 46) * 1.1) > 23 + mykstoy(x / 4, y / 4, 6) * 7, { ut: 1, fro: 3, tekst: (x, y) => (mykstoy(x / 16, y / 9, 8) - 0.5) * 0.34 + (y > 25 && y % 6 === 5 && mykstoy(x / 7, y, 2) > 0.4 ? -0.18 : 0) }); hauger(v, [[25, 66, 15, 7]], { fro: 2 }); hauger(v, [[114, 3, 5, 3], [144, 3, 5, 3]], { ut: 1 }); hauger(v, [[13, 144, 9, 5], [62, 146, 12, 4], [80, 146, 10, 4], [146, 144, 10, 5]], { ut: 1, fro: 6 }); [10, 19, 37, 58, 66, 74, 92].forEach((x, i) => istapp(v, x, 72, 3 + Math.round(stoy(i, 3) * 6))); return v; },
  gruveinngang: u => { const v = kopi(u); topp(v, 13, 4, 47); sno(v, (x, y) => y < 41 + mykstoy(x / 5, 2, 3) * 3 && y >= 35 && x > 12 && x < 72, { ut: 1, fro: 2 }); hauger(v, [[6, 106, 8, 6], [15, 108, 10, 5], [68, 107, 6, 4], [111, 109, 5, 3]], { ut: 1, fro: 5 }); [18, 31, 45, 63, 68].forEach((x, i) => istapp(v, x, 47, 3 + i % 3 * 2)); return v; },
  ...Object.fromEntries(['grav0', 'grav1', 'grav2'].map((n, i) => [n, u => hauger(topp(kopi(u), 5, i + 3, 24), [[7, 34, 8, 5], [18, 35, 9, 4], [28, 34, 6, 5]], { ut: 1, fro: i + 2 })])),
};
const ferdig = (b, h, f) => ny(b, h, u => { f(u); u.kontur(KANT); });
// legger bildene på arket, også snøutgavene
function bygninger(legg) {
  const ta = (n, u, fx, fy) => { legg(n, u, fx, fy); if (SNOE[n]) legg(n + '_v', SNOE[n](u), fx, fy); };
  for (const [n, f] of Object.entries(GRAV)) ta(n, ferdig(36, 42, f), 17, 36);
  ta('gravkrans', ferdig(18, 14, krans), 9, 7); ta('smie', ny(160, 152, smie), 80, 144); for (const i of [0, 1]) ta('smie_ild' + i, ild(i), 80 - ILD.x, 144 - ILD.y);
  ta('ambolt', ferdig(40, 34, ambolt(0)), 20, 31); ta('ambolt_l', ferdig(40, 34, ambolt(1)), 20, 31); ta('gruveinngang', ny(116, 114, gruve), 57, 108);
}
module.exports = { bygninger };
if (require.main === module) { // prøveark: node Verktoy/bygninger.js <fil>
  const { Bilde } = require('./kunst.js'), b = {}, c = new Bilde(470, 380); bygninger((n, u, fx, fy) => { b[n] = { u, fx, fy }; });
  [0, 1].forEach(v => { const G = 165 + v * 188, s = (n, x, y) => { const q = (v && b[n + '_v']) || b[n]; c.legg(q.u, x - q.fx, y - q.fy); }; c.flate(0, v * 190, 470, 190, v ? '#cfdef5' : '#2f7d4c');
    s('smie', 88, G); if (v) s('smie_ild1', 88, G); s(v ? 'ambolt_l' : 'ambolt', 116, G + 16); s('gruveinngang', 230, G); ['grav0', 'grav1', 'grav2', 'grav0'].forEach((n, i) => { s(n, 325 + i * 38, G - 50); s(n, 325 + i * 38, G); }); s('gravkrans', 325, G - 1); s('gravkrans', 401, G - 1); if (!v) { s('smie_ild0', 330, 100); s('smie_ild1', 380, 100); } });
  require('fs').writeFileSync(process.argv[2], c.skala(3).png()); }
