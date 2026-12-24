// Graver, smie, gruveinngang, vakttårn, fakkel, legehytte og ulv, med snøutgaver, og varer og verktøy fra gruven og smia. Mål er fra fotpunktet, i bildepiksler.
// smie står på 4 x 3 ruter som huset, og varene ligger på bordet midt på -46, 12 over. gruveinngang står på 3 x 2 som hyttene, og varene ligger på vogna midt på 35, 12 over, 30 bred
// smie_ild0 og smie_ild1 har smias fotpunkt og legges oppå, vekselvis, når noen arbeider. Uten dem er det bare glør
'use strict';
const { E, P, K, S, F, INK, W, rampe, glass, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, istapp, topp, hauger, kopi } = require('./vinter.js'), { tak } = require('./husdeler.js');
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

// vakttårnet på 2 x 2 ruter, i to deler: taarn tegnes først, så vakten i 0, -72, og så taarn_foran med rekkverk og tak. Begge har samme lerret og fotpunkt
const TB = 100, TH = 176, TG = 168, taarn = u => { const T = F.tre;
  [[24, 74], [76, 26]].forEach(([a, b]) => { form(u, S([[a, TG - 6, 2], [b, 128, 2]]), BARK, { rund: 2, lys: -0.1 }); form(u, S([[a, 126, 2], [b, 90, 2]]), BARK, { rund: 2, lys: -0.1 }); });
  u.flate(20, 30, 60, 64, '#150d1c'); for (let i = 0; i < 6; i++) planke(u, 21 + i * 10, 32, 10, 60, BARK, i + 4, { lys: -0.16 }); u.flate(24, 34, 52, 26, '#0c1430'); // utsikt gjennom tårnet
  planke(u, 16, 80, 7, TG - 80, T, 2); planke(u, 77, 80, 7, TG - 80, T, 5); planke(u, 19, 126, 62, 5, T, 3, { lys: -0.1 }); [19, 80].forEach((x, i) => form(u, E(x, TG - 1, 7, 4.4), STEIN, { rund: 4, lys: i * -0.06 }));
  for (let i = 0; i < 10; i++) planke(u, 44, 86 + i * 8, 13, 3, T, i, { lys: 0.1 }); planke(u, 41, 80, 4, TG - 79, T, 7); planke(u, 56, 80, 4, TG - 79, T, 8); };
const taarnforan = u => { const T = F.tre; u.flate(13, 62, 74, 32, KANT); for (let i = 0; i < 7; i++) planke(u, 15 + i * 10, 64, 10, 29, BARK, i + 3, { lys: 0.08 }); planke(u, 10, 59, 80, 5, T, 4, { lys: 0.14, spiker: 1 }); planke(u, 10, 92, 80, 7, T, 6, { lys: 0.05 }); planke(u, 16, 28, 5, 32, T, 2); planke(u, 79, 28, 5, 32, T, 9);
  u.mal(P([[50, 4], [98, 33], [2, 33]]), INK); tak(u, u.maske(P([[50, 6], [94, 32], [6, 32]])), F.tak, 4); u.flate(5, 32, 90, 1, BARK[4]); u.flate(5, 33, 90, 1, BARK[1]); form(u, E(50, 5, 3.4, 3.4), F.messing, { rund: 3 });
  form(u, K([[41, 69], [59, 69], [58, 80], [50, 87], [42, 80]]), F.jern, { rund: 3 }); form(u, K([[43, 71], [57, 71], [56, 79], [50, 84], [44, 79]]), F.bla, { rund: 3 }); lov(u, [[20, 31, 8, 3], [84, 98, 8, 4]], EIK, 4); };
// fakkelen er slukket. Flammen er et eget bilde i to utgaver, med foten der fakkelen brenner: 0, -38
const fakkel = u => { form(u, E(9, 49, 6, 2.4), F.jord, { rund: 2, lys: 0.08 }); form(u, S([[9, 48, 2.2], [9, 17, 2]]), F.tre, { rund: 2 }); form(u, P([[4, 9], [14, 9], [12, 19], [6, 19]]), F.jern, { rund: 3 }); u.flate(5, 13, 8, 1, F.jern[1]); form(u, E(9, 9, 4.6, 2.6), BARK, { rund: 2, lys: -0.1 }); };
const flamme = i => u => { const v = i ? 1 : -1; [['#c8321e', 1, 0], ['#ff7a26', 0.76, 3], ['#ffc23c', 0.5, 6], ['#fff0a0', 0.24, 10]].forEach(([f, k, n]) => u.mal(K([[9 - 6 * k, 23], [9 - 7 * k, 17], [9 - 4 * k, 12 + n * 0.4], [9 + v * 2 * k, 2 + n + i], [9 + 4 * k, 11 + n * 0.5], [9 + 7 * k, 17], [9 + 6 * k, 23]]), f)); u.flate(9 - v * 5, 6 + i * 2, 1, 2, '#ff7a26'); };

// legehytta: hvitkalket med stråtak, urter til tørk, et skilt med blad og kors, og benken der urtene ligger
const legehytte = u => { const G = 108; form(u, P([[17, 14], [27, 14], [27, 44], [17, 44]]), STEIN, { rund: 4, tekst: (x, y) => (y % 6 === 0 || (x + (Math.floor(y / 6) % 2) * 4) % 8 === 0 ? -0.3 : 0) }); planke(u, 14, 11, 16, 4, STEIN, 2);
  u.flate(10, 60, 62, G - 60, INK); form(u, P([[11, 60], [71, 60], [71, G - 2], [11, G - 2]]), F.puss, { rund: 3, lys: 0.12, tekst: (x, y) => (mykstoy(x / 7, y / 6, 3) - 0.5) * 0.16 }); [9, 67].forEach(x => planke(u, x, 60, 6, G - 60, BARK, x, { lys: 0.08 })); form(u, S([[14, 100, 1.6], [26, 66, 1.6]]), BARK, { rund: 2, lys: 0.1 }); for (let i = 0; i < 7; i++) form(u, E(12 + i * 9.6, G - 2, 5.6, 3.8), STEIN, { rund: 4, lys: (stoy(i, 6) - 0.5) * 0.2 });
  planke(u, 28, 69, 25, 4, F.tre, 4); planke(u, 28, 72, 4, G - 73, F.tre, 5); planke(u, 49, 72, 4, G - 73, F.tre, 6); u.flate(32, 73, 17, G - 73, INK); for (let i = 0; i < 3; i++) planke(u, 32 + i * 5.7, 74, 5.6, G - 75, F.kal, i + 2); u.flate(38, 80, 5, 13, W); u.flate(34, 84, 13, 5, W); u.flate(46, 94, 2, 3, F.messing[5]);
  u.flate(54, 75, 12, 15, INK); glass(u, 55, 76, 10, 12); u.flate(59, 76, 1, 12, BARK[2]); u.flate(55, 81, 10, 1, BARK[2]); planke(u, 53, 88, 14, 3, F.tre, 5); lov(u, [[57, 88, 4, 3], [63, 88, 4, 3]], EIK, 3, { prikk: [5, F.rosa] });
  { const STRAA = rampe('#5a3a18', '#a87830', '#dcb04c', '#fdeaa4'), m = u.maske(P([[24, 24], [57, 24], [80, 66], [1, 66]])), n = u.maske(P([[25, 25], [56, 25], [78, 64.5], [3, 64.5]])); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) { const k = y * u.b + x; if (m[k]) u.p(x, y, INK); if (n[k]) { const i = (y + Math.round(stoy(x >> 1, 3) * 3)) % 10, L = 0.58 - (x - 40) * 0.003 + (i === 9 ? -0.4 : i === 0 ? 0.16 : i * -0.012) + (stoy(x, y >> 2, 5) - 0.5) * 0.3; u.p(x, y, STRAA[Math.max(0, Math.min(6, Math.round(L * 6)))]); } } planke(u, 21, 20, 39, 6, F.tre, 2, { lys: 0.12 }); [30, 40, 50].forEach(x => u.strek([[x - 2, 19], [x + 2, 27]], F.puss[4])); }
  lov(u, [[13, 62, 9, 4], [49, 24, 9, 4], [66, 58, 8, 4]], EIK, 5, { prikk: [7, F.gul] });
  { const x = 73; u.flate(x + 2, G - 38, 32, 34, INK); for (let i = 0; i < 4; i++) planke(u, x + 3 + i * 7.5, G - 38, 8, 30, BARK, i + 4, { lys: -0.08 }); planke(u, x, G - 9, 37, 6, F.tre, 7, { lys: 0.1, spiker: 1 }); u.flate(x + 3, G - 3, 31, 2, INK); [x, x + 32].forEach((a, i) => planke(u, a, G - 42, 5, 43, F.tre, a + i, { lys: 0.04 })); form(u, P([[x - 4, G - 40], [x + 1, G - 48], [x + 36, G - 48], [x + 39, G - 40]]), F.kal, { rund: 3, lys: 0.08, tekst: a => Math.floor(a / 6) % 2 ? 0.26 : -0.1 }); [[9, EIK], [18, LILLA], [27, EIK]].forEach(([d, f]) => { u.strek([[x + d, G - 38], [x + d, G - 34]], F.puss[3]); form(u, K([[x + d, G - 35], [x + d + 3, G - 29], [x + d, G - 26], [x + d - 3, G - 29]]), f, { rund: 3, lys: 0.06 }); }); }
  planke(u, 7, G - 22, 3, 24, BARK, 2, { lys: 0.1 }); form(u, P([[2, G - 34], [16, G - 34], [16, G - 20], [2, G - 20]]), F.puss, { rund: 3, lys: 0.1 }); u.flate(8, G - 32, 3, 10, F.kal[3]); u.flate(5, G - 28, 9, 3, F.kal[3]); };

// ulven, sett fra siden mot høyre: går (_1, _2), lusker lavt med tennene framme (_l) og uler (_u). Hver stilling er [bein, senket kropp, hode x, hode y]
const ULV = rampe('#10122a', '#2c3560', '#5a688e', '#a4b0c8', '#e2e8ec'), LYSULV = rampe('#3a4468', '#7c88a8', '#c0c8d4', '#f6f6f0');
const ulv = (g, lav, hx, hy, uler) => u => { const D = 6 + lav, pels = (x, y) => (Math.sin(x * 0.9 + y * 0.7 + Math.sin(y * 0.6) * 1.6) > 0.62 ? -0.16 : stoy(x >> 1, y, 3) > 0.84 ? 0.12 : 0), bein = (x, k, lys, bak) => form(u, bak ? S([[x, 32 + lav, 5], [x - 3 + k * 0.4, 41 + lav * 0.6, 3], [x + k, 51, 2], [x + k + 3, 53, 2]]) : S([[x, 32 + lav, 4], [x + k * 0.5, 42 + lav * 0.5, 2.6], [x + k, 51, 2], [x + k + 3, 53, 2]]), ULV, { rund: 3, lys });
  bein(27, -g, -0.2, 1); bein(55, g, -0.2); form(u, S(uler ? [[18, 27, 4], [11, 34, 4.8], [8, 42, 3.4], [6, 47, 1.4]] : [[18, 25 + lav, 4], [10, 28 + D, 4.6], [5, 35 + D, 2]]), ULV, { rund: 4, tekst: pels });
  form(u, K([[14, 25 + lav], [22, 20 + lav], [36, 21 + lav], [50, 16 + lav], [61, 20 + lav], [62, 31 + lav], [54, 37 + lav], [40, 34 + lav], [27, 36 + lav], [15, 33 + lav]]), ULV, { rund: 9, tekst: pels }); form(u, K([[50, 32 + lav], [62, 24 + lav], [63, 33 + lav], [55, 39 + lav]]), LYSULV, { rund: 4, lys: -0.12, kant: null, tekst: pels }); // brystet er lysere
  bein(21, g, 0, 1); bein(59, -g, 0);
  if (uler) { form(u, K([[52, 28], [54, 16], [62, 9], [68, 14], [66, 28]]), ULV, { rund: 6, tekst: pels }); form(u, P([[56, 17], [49, 11], [59, 11]]), ULV, { rund: 2, lys: -0.05 }); form(u, K([[56, 18], [58, 11], [66, 8], [74, 3], [77, 5], [71, 13], [66, 19], [59, 22]]), ULV, { rund: 5 }); u.strek([[72, 10], [76, 7]], '#120c22'); form(u, S([[67, 17, 1.6], [74, 11, 1.2]]), LYSULV, { rund: 2 }); u.flate(75, 3, 3, 3, INK); u.strek([[63, 12], [66, 11]], INK); return; }
  const x = hx, y = hy; form(u, K([[x - 14, y + 4], [x - 6, y - 5], [x + 2, y + 6], [x - 6, y + 14], [x - 16, y + 12]]), ULV, { rund: 6, tekst: pels }); form(u, P([[x - 7, y - 2], [x - 5, y - 13], [x, y - 3]]), ULV, { rund: 2, lys: -0.14 });
  form(u, K([[x - 9, y - 1], [x - 2, y - 5], [x + 5, y - 2], [x + 15, y + 3], [x + 16, y + 7], [x + 8, y + 9], [x - 3, y + 11], [x - 9, y + 6]]), ULV, { rund: 6, lys: 0.03 }); form(u, K([[x - 5, y + 7], [x + 4, y + 5], [x + 14, y + 6], [x + 8, y + 9], [x - 2, y + 11]]), LYSULV, { rund: 3, lys: -0.05, kant: null }); form(u, P([[x - 4, y - 3], [x + 1, y - 14], [x + 4, y - 2]]), ULV, { rund: 2, lys: 0.06 }); u.strek([[x, y - 4], [x + 1, y - 9]], F.rosa[1]);
  u.flate(x + 14, y + 2, 3, 3, INK); u.flate(x + 4, y + 1, 3, 2, '#ffd23c'); u.p(x + 5, y + 1, '#fff6b0'); u.p(x + 3, y, INK); u.p(x + 4, y, INK); u.p(x + 5, y, INK); u.p(x + 6, y + 1, INK);
  if (lav > 3) { u.strek([[x + 5, y + 8], [x + 15, y + 7]], '#120c22'); u.strek([[x + 6, y + 9], [x + 14, y + 9]], '#3a1022'); [7, 10, 13].forEach(a => { u.flate(x + a, y + 8, 1, 2, W); }); for (let i = 0; i < 8; i++) u.strek([[25 + i * 4, 21 + lav - i * 0.4], [22 + i * 4, 16 + lav - i * 0.4]], ULV[i % 2 ? 3 : 1]); } else u.strek([[x + 7, y + 7], [x + 15, y + 6]], '#120c22'); };

// verktøyet i tre trinn: r_oks_stein, r_oks_jern og r_oks_gull, og det samme for hakke og hammer. Samme lerret og fotpunkt som r_oks. Bedre verktøy har penere skaft og blinker i eggen
const KRYSTALL = rampe('#123a5c', '#1f8fa8', '#6fe8dc', '#f0fffb'), TRINN = { stein: F.stein, jern: F.jern, gull: F.messing };
const skaft = (u, q, n) => { form(u, S(q), n === 'stein' ? BARK : F.tre, { rund: 2, lys: 0.06 }); const [[x, y], [X, Y]] = q; if (n !== 'stein') for (const t of [0.12, 0.2, 0.28]) u.strek([[x + (X - x) * t - 1, y + (Y - y) * t], [x + (X - x) * t + 2, y + (Y - y) * t]], n === 'gull' ? F.rod[4] : BARK[2]); };
const hode = (u, f, n, glans) => { form(u, f, TRINN[n], { rund: 4, lys: n === 'stein' ? -0.02 : 0.08, tekst: n === 'stein' ? (x, y) => (mykstoy(x / 3, y / 3, 4) - 0.5) * 0.5 : undefined }); if (n === 'stein') return; u.strek(glans, n === 'gull' ? '#fffbe0' : W); if (n === 'gull') { const [x, y] = glans[0]; [[0, -2], [0, 2], [-2, 0], [2, 0], [0, 0]].forEach(([a, b]) => u.p(x + a, y + b, W)); } };
const VERKTOY = {
  oks: (u, n) => { skaft(u, [[4, 34, 1.7], [16, 8, 1.7]], n); hode(u, K([[11, 4], [19, 5], [28, 1], [30, 10], [26, 18], [17, 13], [11, 11]]), n, [[27, 5], [27, 13]]); if (n === 'stein') [[12, 6], [12, 10]].forEach(([x, y]) => u.strek([[x, y], [x + 6, y + 3]], F.puss[3])); },
  hakke: (u, n) => { skaft(u, [[6, 36, 1.8], [17, 8, 1.8]], n); hode(u, K([[2, 15], [11, 4], [22, 4], [32, 16], [21, 10], [12, 10]]), n, [[26, 9], [29, 12]]); if (n === 'stein') u.strek([[13, 11], [21, 5]], F.puss[3]); },
  hammer: (u, n) => { skaft(u, [[8, 35, 1.8], [16, 12, 1.8]], n); hode(u, P([[7, 3], [25, 7], [23, 16], [5, 12]]), n, [[10, 6], [20, 8]]); if (n === 'stein') u.strek([[13, 14], [18, 5]], F.puss[3]); },
};
// varene fra gruven, som i_0 til i_4
const KULL = rampe('#08080f', '#1a1c2e', '#34394f', '#7f8cac');
const VARE = {
  i_jern: u => { form(u, P([[2, 15], [5, 8], [17, 8], [20, 15]]), F.jern, { rund: 4, lys: 0.06 }); u.flate(6, 8, 10, 2, F.jern[6]); form(u, P([[5, 8], [7, 3], [15, 3], [17, 8]]), F.jern, { rund: 3, lys: 0.12 }); u.flate(8, 3, 6, 1, W); },
  i_kull: u => { for (const [q, l] of [[[[8, 9], [9, 3], [14, 1], [17, 5], [15, 10]], 0.02], [[[1, 15], [3, 8], [8, 6], [12, 10], [11, 16], [4, 17]], 0.06], [[[10, 16], [11, 10], [16, 7], [21, 11], [20, 16]], 0.0]]) form(u, P(q), KULL, { rund: 4, lys: l, tekst: (x, y) => (x * 2 + y) % 9 === 0 ? 0.16 : 0 }); [[4, 10], [5, 9], [12, 4], [15, 10]].forEach(([x, y]) => u.p(x, y, '#c4d2f4')); },
  i_krystall: u => { for (const q of [[[2, 16], [3, 9], [6, 6], [8, 10], [8, 16]], [[14, 16], [14, 9], [17, 5], [20, 9], [19, 16]], [[7, 16], [7, 6], [11, 1], [15, 6], [15, 16]]]) form(u, P(q), KRYSTALL, { rund: 3, lys: 0.04, tekst: x => x % 5 === 0 ? 0.2 : 0 }); u.strek([[9, 6], [9, 12]], W); },
};

const SNOE = {
  taarn: u => hauger(kopi(u), [[19, 164, 9, 4], [80, 164, 9, 4]], { ut: 1, fro: 4 }),
  taarn_foran: u => { const v = kopi(u); sno(v, (x, y) => y > 1 && y < 24 + mykstoy(x / 6, 1, 5) * 8 && P([[50, 2], [97, 33], [3, 33]])(x, y), { ut: 1, fro: 3, tekst: (x, y) => (mykstoy(x / 14, y / 8, 8) - 0.5) * 0.3 }); sno(v, (x, y) => y >= 57 && y < 60 + mykstoy(x / 5, 4, 3) * 3 && x > 9 && x < 91, { ut: 1, fro: 2 }); [9, 24, 41, 66, 88].forEach((x, i) => istapp(v, x, 34, 3 + i % 3 * 2)); return v; },
  fakkel: u => hauger(kopi(u), [[9, 49, 8, 4]], { ut: 1, fro: 2 }),
  legehytte: u => { const v = kopi(u); sno(v, (x, y) => y >= 17 && y < 52 + mykstoy(x / 8, 1, 5) * 11 && P([[21, 18], [60, 18], [81, 66], [0, 66]])(x, y), { ut: 1, fro: 3, tekst: (x, y) => (mykstoy(x / 14, y / 8, 8) - 0.5) * 0.34 }); sno(v, (x, y) => x > 68 && y >= 57 && y < 62 + mykstoy(x / 5, 2, 3) * 3, { ut: 1, fro: 2 }); hauger(v, [[22, 10, 9, 4], [9, 108 - 35, 8, 3], [6, 108, 8, 4], [18, 108, 10, 4], [64, 108, 9, 4], [104, 108, 7, 4]], { ut: 1, fro: 6 }); hauger(v, [[57, 87, 5, 3], [63, 87, 5, 3]], { fro: 3 }); [6, 14, 27, 46, 61, 74].forEach((x, i) => istapp(v, x, 66, 3 + i % 3 * 2)); return v; },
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
  ta('taarn', ferdig(TB, TH, taarn), 50, TG); ta('taarn_foran', ferdig(TB, 106, taarnforan), 50, TG); ta('fakkel', ferdig(18, 53, fakkel), 9, 49); for (const i of [0, 1]) ta('fakkel_ild' + i, ny(18, 25, flamme(i)), 9, 23); ta('legehytte', ferdig(116, 112, legehytte), 57, 108);
  for (const [n, f] of Object.entries(VARE)) ta(n, ferdig(22, 18, f), 11, 16); for (const [n, f] of Object.entries(VERKTOY)) for (const t of Object.keys(TRINN)) ta('r_' + n + '_' + t, ferdig(34, 40, u => f(u, t)), 6, 34);
  for (const [n, a] of [['ulv', [1, 0, 65, 15]], ['ulv_1', [6, 0, 65, 16]], ['ulv_2', [-5, 1, 65, 17]], ['ulv_l', [4, 6, 65, 27]], ['ulv_u', [2, 0, 0, 0, 1]]]) ta(n, ferdig(84, 58, ulv(...a)), 40, 53);
}
module.exports = { bygninger };
if (require.main === module) { // prøveark: node Verktoy/bygninger.js <fil>
  const { Bilde } = require('./kunst.js'), b = {}, c = new Bilde(470, 760); bygninger((n, u, fx, fy) => { b[n] = { u, fx, fy }; });
  [0, 1].forEach(v => { const G = 165 + v * 188, s = (n, x, y) => { const q = (v && b[n + '_v']) || b[n]; c.legg(q.u, x - q.fx, y - q.fy); }; c.flate(0, v * 190, 470, 190, v ? '#cfdef5' : '#2f7d4c');
    s('smie', 88, G); if (v) s('smie_ild1', 88, G); s(v ? 'ambolt_l' : 'ambolt', 116, G + 16); s('gruveinngang', 230, G); ['grav0', 'grav1', 'grav2', 'grav0'].forEach((n, i) => { s(n, 325 + i * 38, G - 50); s(n, 325 + i * 38, G); }); s('gravkrans', 325, G - 1); s('gravkrans', 401, G - 1); if (!v) { s('smie_ild0', 330, 100); s('smie_ild1', 380, 100); } });
  [0, 1].forEach(v => { const G = 380 + 178 + v * 190, s = (n, x, y) => { const q = (v && b[n + '_v']) || b[n]; c.legg(q.u, x - q.fx, y - q.fy); }; c.flate(0, 380 + v * 190, 470, 190, v ? '#cfdef5' : '#2f7d4c');
    s('taarn', 55, G); s('taarn_foran', 55, G); s('fakkel', 122, G); s('fakkel', 146, G); s('fakkel_ild' + v, 146, G - 38); s('legehytte', 220, G); ['ulv', 'ulv_1', 'ulv_2', 'ulv_l', 'ulv_u'].forEach((n, i) => s(n, i > 2 ? 235 + (i - 3) * 90  : 325 + (i % 2) * 90, i > 2 ? G - 118 : G - (i >> 1) * 62)); });
  Object.keys(VERKTOY).forEach((n, i) => Object.keys(TRINN).forEach((t, j) => c.legg(b['r_' + n + '_' + t].u, 370 + j * 33, 384 + i * 39))); Object.keys(VARE).forEach((n, i) => c.legg(b[n].u, 232 + i * 26, 446));
  require('fs').writeFileSync(process.argv[2], c.skala(3).png()); }
