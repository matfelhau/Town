// Sankerhytta og skogvokterhytta på nivå 2 og 3. Nivå 1 er bildene i hytter.js. Alle står på 3 x 2 ruter med samme fotpunkt, så ingenting må flyttes når de bygges ut.
// Varebenken er til høyre, som på nivå 1: midt på 37 (35 på nivå 1) og 12 over fotpunktet. Den er 36 bred på begge, og på nivå 3 er det en hylle til, 36 over fotpunktet
'use strict';
const { Bilde, E, P, K, S, F, INK, W, rampe, tone, glass, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, istapp, hauger, kopi } = require('./vinter.js'), { tak } = require('./husdeler.js');
const HALM = rampe('#3e2418', '#8a5a2a', '#d0983e', '#f8dc88'), BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), MOSE = rampe('#10302a', '#2c6236', '#5a9a40', '#c0dc62'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), KANT = '#0a0a1e';
const B = 124, M = 57, V = 72; // lerretet, fotpunktet og venstre stolpe på varebenken
const baer = (u, x, y, r, f) => { form(u, E(x, y, r), f, { rund: r, lys: 0.06 }); u.p(x - 1, y - 1, W); };
const ut = q => { const y0 = Math.min(...q.map(p => p[1])), m = q.reduce((s, p) => s + p[0], 0) / q.length; return q.map(([x, y]) => [x + (Math.abs(x - m) < 1 ? 0 : x < m ? -2 : 2), y + (y === y0 ? -2 : 2)]); };
const torv = (u, q, fro) => form(u, P(q), MOSE, { rund: 7, tekst: (x, y) => (stoy(x + Math.round((x - 41) * y / 160), y >> 3, fro) - 0.5) * 0.34 + (y % 2 && stoy(x, y, fro) > 0.8 ? -0.2 : 0) });
const spon = (u, q, fro) => { u.mal(P(ut(q)), INK); tak(u, u.maske(P(q)), HALM, fro); };
const mur = (u, x, y, b, h, fro) => form(u, P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]), STEIN, { rund: 4, tekst: (a, c) => { const r = Math.floor(c / 7), X = a + (r % 2) * 5, k = Math.floor(X / 11); return (c % 7 === 0 || X % 11 === 0 ? -0.3 : 0) + (stoy(k, r, fro) - 0.5) * 0.18; } });
const flettet = (u, x0, y0, b, h) => { for (let y = y0; y < y0 + h; y++) for (let x = x0; x < x0 + b; x++) { const s = Math.floor(x / 6), o = ((y >> 2) + s) % 2; u.p(x, y, tone(F.puss, 0.44 - (x - x0 - b / 2) * 0.004 + (o ? 0.12 : -0.14) + (y % 4 === 3 ? -0.2 : 0) + (x % 6 === 0 ? -0.14 : 0), x, y)); } };
const laft = (u, x, y, b, n, fro) => { u.flate(x - 1, y - 1, b + 2, n * 8 + 1, INK); for (let i = 0; i < n; i++) planke(u, x, y + i * 8, b, 8, BARK, i + fro, { lys: 0.05 }); for (const a of [x, x + b]) for (let i = 0; i < n; i++) form(u, E(a, y + 4 + i * 8, 4.4, 4), F.tre, { rund: 3, lys: 0.1, tekst: (c, d) => Math.floor(Math.hypot(c - a, d - y - 4 - i * 8)) % 2 ? -0.2 : 0 }); };
const steiner = (u, fra, til, G, fro) => { for (let x = fra, i = 0; x <= til; x += 9.4, i++) form(u, E(x, G - 2, 5.6, 3.8), STEIN, { rund: 4, lys: (stoy(i, fro) - 0.5) * 0.2 }); };
const rute = (u, x, y, b, h) => { u.flate(x - 3, y - 3, b + 6, h + 6, INK); planke(u, x - 2, y - 2, b + 4, h + 4, F.tre, 3); glass(u, x, y, b, h); u.flate(x + (b >> 1), y, 1, h, BARK[2]); u.flate(x, y + (h >> 1), b, 1, BARK[2]); planke(u, x - 4, y + h, b + 8, 4, F.tre, 5); };
const dor = (u, x, G, f, fro) => { u.flate(x - 2, G - 38, 22, 38, INK); for (let i = 0; i < 3; i++) planke(u, x + i * 6, G - 35, 6, 34, f, i + fro); [29, 13].forEach(d => { u.flate(x, G - d, 13, 2, F.jern[3]); u.p(x + 1, G - d, F.jern[6]); }); u.flate(x + 14, G - 20, 3, 3, F.messing[5]); planke(u, x - 4, G - 40, 26, 4, F.tre, 4); planke(u, x - 4, G - 37, 4, 36, F.tre, 5); planke(u, x + 18, G - 37, 4, 36, F.tre, 6); };
const bunt = (u, x, y, f) => { u.strek([[x, y - 4], [x, y]], F.puss[3]); form(u, K([[x, y - 1], [x + 3, y + 5], [x, y + 8], [x - 3, y + 5]]), f, { rund: 3, lys: 0.05 }); }; // urter eller sopp til tørk
// varebenken: bakvegg, to stolper, og en eller to hyller å stable på
function benk(u, G, hyller) {
  const h = hyller > 1 ? 66 : 46; u.flate(V + 2, G - h + 4, 40, h - 6, INK); for (let i = 0; i < 5; i++) planke(u, V + 3 + i * 7.6, G - h + 4, 8, h - 8, BARK, i + 4, { lys: -0.08 });
  for (let i = 0; i < hyller; i++) planke(u, V, G - 9 - i * 24, 44, 6, F.tre, 7 + i, { lys: 0.1, spiker: 1 }); u.flate(V + 3, G - 3, 38, 2, INK); [V, V + 39].forEach((a, i) => planke(u, a, G - h, 5, h + 1, F.tre, a + i, { lys: 0.04 })); return G - h;
}
const tonne = (u, x, G) => { form(u, K([[x - 6, G - 17], [x + 6, G - 17], [x + 7, G - 8], [x + 6, G], [x - 6, G], [x - 7, G - 8]]), F.tre, { rund: 5, lys: 0.06, tekst: a => a % 4 === 0 ? -0.18 : 0 }); u.flate(x - 6, G - 13, 13, 2, F.jern[3]); u.flate(x - 6, G - 5, 13, 2, F.jern[3]); };
const kurv = (u, x, G) => { form(u, K([[x - 8, G - 10], [x + 8, G - 10], [x + 6, G], [x, G + 1], [x - 6, G]]), F.tre, { rund: 4, tekst: (a, c) => (a + (c >> 1) * 2) % 4 < 1 ? -0.26 : c % 3 === 0 ? -0.12 : 0 }); [[-5, 0], [0, -2], [5, 0], [-2, 2], [3, 2]].forEach(([a, c], i) => baer(u, x + a, G - 11 + c, 2.8, i % 3 === 1 ? F.bla : F.rod)); };
const gran = (u, x, G, h) => { u.strek([[x, G - 8], [x, G - 12]], BARK[4]); form(u, P([[x, G - h], [x + 5, G - 11], [x - 5, G - 11]]), EIK, { rund: 3, lys: 0.05, tekst: (a, b) => b % 4 === 0 ? -0.2 : 0 }); form(u, P([[x - 4, G - 8], [x + 4, G - 8], [x + 3, G], [x - 3, G]]), F.tak, { rund: 3 }); }; // et lite tre i potte
const oks = (u, G) => { form(u, K([[1, G - 11], [15, G - 11], [16, G - 1], [8, G + 1], [0, G - 1]]), BARK, { rund: 5, lys: 0.06, tekst: x => Math.sin(x * 1.9) > 0.4 ? -0.18 : 0 }); form(u, E(8, G - 11, 7.4, 3.4), F.tre, { rund: 3, lys: 0.16 }); form(u, S([[10, G - 13, 1.3], [19, G - 25, 1.3]]), F.tre, { rund: 2 }); form(u, K([[4, G - 18], [10, G - 17], [13, G - 12], [8, G - 10], [5, G - 13]]), F.jern, { rund: 3 }); };

const G2 = 132, G3 = 160;
const TORV2 = [[[2, 82], [13, 60], [68, 60], [79, 82], [75, 88], [6, 88]], [[12, 63], [22, 40], [59, 40], [69, 63], [66, 69], [15, 69]], [[21, 44], [34, 14], [47, 14], [60, 44], [57, 50], [24, 50]]];
const TORV3 = [[[3, 74], [13, 52], [68, 52], [78, 74], [74, 80], [7, 80]], [[12, 55], [22, 32], [59, 32], [69, 55], [66, 61], [15, 61]], [[21, 36], [34, 8], [47, 8], [60, 36], [57, 42], [24, 42]]];
const SPON2 = [[14, 32], [64, 32], [79, 82], [0, 82]], SPON3 = [[24, 46], [70, 46], [82, 90], [12, 90]], TAARN = [[14, 4], [34, 25], [-1, 25]];
const TRINN = {
  // et høyere torvtak med rundt vindu i gavlen, bærranker under raftet og urter til tørk over en bredere benk
  sankerhytte_2: [G2 + 4, G2, u => { const G = G2; u.flate(10, 78, 62, G - 78, INK); flettet(u, 11, 78, 60, G - 79); [9, 67].forEach(x => planke(u, x, 78, 6, G - 78, BARK, x, { lys: 0.1 })); steiner(u, 14, 70, G, 4);
    const y = benk(u, G, 1); torv(u, [[V - 4, y + 5], [V + 2, y - 6], [V + 42, y - 6], [V + 48, y + 5]], 9); [[7, EIK], [15, F.lilla], [23, EIK], [31, F.oransje], [37, F.rod]].forEach(([d, f]) => bunt(u, V + d, y + 9, f));
    TORV2.forEach((q, i) => torv(u, q, 3 + i * 2)); form(u, S([[34, 14, 3.2], [41, 10, 4], [48, 14, 3.2]]), F.tre, { rund: 3, lys: 0.1 }); form(u, E(41, 60, 8), F.tre, { rund: 3, lys: 0.1 }); u.mal(E(41, 60, 5.6), F.vann[1]); u.strek([[38, 59], [40, 57]], F.vann[3]); u.strek([[42, 63], [44, 61]], F.vann[2]); u.flate(41, 55, 1, 11, BARK[2]); u.flate(36, 60, 11, 1, BARK[2]);
    dor(u, 31, G, F.rod, 2); rute(u, 57, 98, 8, 11); lov(u, [[13, 80, 9, 4], [60, 62, 8, 4], [27, 41, 7, 3]], EIK, 7, { prikk: [9, F.rod] }); [14, 20, 58, 64, 70].forEach((x, i) => baer(u, x, 90 + i % 2 * 3, 2.4, i % 2 ? F.bla : F.rod)); kurv(u, 15, G); u.kontur(KANT); }],
  // to etasjer: steinmur nede, flettverk og en tørkesval oppe, og benken i to høyder
  sankerhytte_3: [G3 + 4, G3, u => { const G = G3; mur(u, 8, 112, 64, G - 112, 4); steiner(u, 11, 71, G, 6); u.flate(9, 72, 62, 41, INK); flettet(u, 10, 73, 60, 39); [8, 68].forEach(x => planke(u, x, 72, 6, 42, BARK, x, { lys: 0.1 }));
    const y = benk(u, G, 2); torv(u, [[V - 4, y + 5], [V + 2, y - 8], [V + 42, y - 8], [V + 48, y + 5]], 9); [[8, EIK], [17, F.lilla], [26, F.gul], [35, F.rod]].forEach(([d, f]) => bunt(u, V + d, y + 8, f));
    TORV3.forEach((q, i) => torv(u, q, 3 + i * 2)); form(u, S([[34, 8, 3.2], [41, 4.5, 4], [48, 8, 3.2]]), F.tre, { rund: 3, lys: 0.1 }); form(u, E(41, 53, 8), F.tre, { rund: 3, lys: 0.1 }); u.mal(E(41, 53, 5.6), F.vann[1]); u.strek([[38, 52], [40, 50]], F.vann[3]); u.strek([[42, 56], [44, 54]], F.vann[2]); u.flate(41, 48, 1, 11, BARK[2]); u.flate(36, 53, 11, 1, BARK[2]);
    rute(u, 22, 87, 10, 11); rute(u, 50, 87, 10, 11); planke(u, 4, 108, 73, 6, F.tre, 6, { lys: 0.12, spiker: 1 }); [38, 41, 44].forEach((x, i) => bunt(u, x, 87 + i % 2 * 3, [F.lilla, EIK, F.oransje][i])); for (const x of [23, 51]) lov(u, [[x + 4, 103, 9, 3.4]], EIK, x, { prikk: [4, x < 40 ? F.rosa : F.gul] }); // blomsterkasser
    dor(u, 31, G, F.rod, 2); lov(u, [[13, 72, 9, 4], [61, 54, 8, 4], [27, 33, 7, 3], [70, 114, 5, 8], [69, 126, 4, 6]], EIK, 7, { prikk: [12, F.rod] }); kurv(u, 14, G); tonne(u, 63, G); u.kontur(KANT); }],
  // høyere tømmerhus med kvist, vedstabel under raftet og sag på benkeveggen
  skogvokterhytte_2: [G2 + 4, G2, u => { const G = G2; mur(u, 52, 16, 12, 40, 2); planke(u, 50, 13, 16, 4, STEIN, 2); laft(u, 11, 76, 58, 7, 3); steiner(u, 12, 70, G, 6);
    const y = benk(u, G, 1); spon(u, [[V + 2, y - 8], [V + 42, y - 8], [V + 47, y + 3], [V - 3, y + 3]], 3); for (let i = 0; i < 26; i++) { u.p(V + 9 + i, y + 11 + (i % 2), F.jern[4]); u.p(V + 9 + i, y + 10, F.jern[6]); if (i % 3 === 0) u.p(V + 9 + i, y + 13, F.jern[3]); } u.flate(V + 7, y + 8, 2, 6, F.rod[4]); u.flate(V + 35, y + 8, 2, 6, F.rod[4]);
    spon(u, SPON2, 5); planke(u, 12, 28, 54, 6, F.tre, 2, { lys: 0.12 }); u.flate(0, 81, 80, 1, BARK[4]); u.flate(0, 82, 80, 1, BARK[1]);
    form(u, P([[29, 54], [49, 54], [49, 76], [29, 76]]), F.tre, { rund: 3, tekst: x => x % 5 === 0 ? -0.26 : 0 }); rute(u, 35, 59, 8, 10); spon(u, [[39, 38], [54, 56], [24, 56]], 8);
    dor(u, 27, G, F.gront, 2); rute(u, 55, 96, 8, 11); for (let r = 0; r < 3; r++) for (let i = 0; i < 3 - (r > 1); i++) form(u, E(54 + i * 7 + (r > 1 ? 3 : 0), G - 4 - r * 6, 3.6, 3.4), F.tre, { rund: 2, lys: 0.14 }); // kubber
    lov(u, [[14, 77, 9, 4], [62, 44, 8, 4]], EIK, 5); oks(u, G); u.kontur(KANT); }],
  // steinmur, lafta overetasje, og et utkikkstårn med spontak og flagg der skogvokteren ser etter røyk
  skogvokterhytte_3: [G3 + 4, G3, u => { const G = G3; laft(u, 5, 38, 24, 9, 5); mur(u, 58, 30, 12, 40, 2); planke(u, 56, 27, 16, 4, STEIN, 2); mur(u, 3, 110, 69, G - 110, 5); steiner(u, 6, 71, G, 6); laft(u, 19, 84, 50, 4, 3);
    const y = benk(u, G, 2); spon(u, [[V + 2, y - 10], [V + 42, y - 10], [V + 47, y + 3], [V - 3, y + 3]], 3);
    spon(u, SPON3, 5); planke(u, 22, 42, 50, 6, F.tre, 2, { lys: 0.12 }); u.flate(12, 89, 71, 1, BARK[4]); u.flate(12, 90, 71, 1, BARK[1]);
    // tårnet: et åpent rom øverst med rekkverk
    laft(u, 5, 58, 21, 6, 8); u.flate(2, 26, 28, 28, INK); u.flate(4, 26, 24, 26, '#24141c'); for (let i = 0; i < 11; i++) u.flate(4 + i * 2, 27, 2, 2, F.gul[3]); form(u, E(16, 33, 3, 3.6), F.gul, { rund: 2, lys: 0.2 }); [1, 27].forEach(x => planke(u, x, 24, 4, 32, F.tre, x, { lys: 0.1 })); [6, 11, 16, 21].forEach(x => planke(u, x + 1, 45, 3, 10, F.tre, x)); planke(u, -1, 43, 34, 4, F.tre, 4, { lys: 0.14 }); planke(u, -1, 54, 34, 5, F.tre, 5, { lys: 0.1 });
    spon(u, TAARN.map(([x, yy]) => [Math.max(1, x) + (x > 30 ? 0 : 1), yy + 1]), 9); rute(u, 11, 72, 8, 11);
    form(u, P([[40, 62], [58, 62], [58, 84], [40, 84]]), F.tre, { rund: 3, tekst: x => x % 5 === 0 ? -0.26 : 0 }); rute(u, 45, 67, 8, 10); spon(u, [[49, 47], [63, 64], [35, 64]], 8);
    rute(u, 33, 95, 8, 9); rute(u, 54, 95, 8, 9); planke(u, 14, 108, 61, 5, F.tre, 6, { lys: 0.12, spiker: 1 }); dor(u, 31, G, F.gront, 2); // over døra henger skiltet fra nivå 1
    u.strek([[37, 112], [37, 116]], F.jern[2]); u.strek([[45, 112], [45, 116]], F.jern[2]); form(u, P([[33, 116], [49, 116], [49, 126], [33, 126]]), F.tre, { rund: 3, lys: 0.12 }); form(u, P([[41, 116], [46, 123], [36, 123]]), EIK, { rund: 2, lys: 0.1 });
    gran(u, 59, G, 26); gran(u, 68, G, 21); lov(u, [[25, 90, 8, 4], [66, 58, 7, 4], [6, 114, 5, 7]], EIK, 5); oks(u, G); u.kontur(KANT); }],
};
const flekk = (q, d, fro) => (x, y) => { const m = P(q), y0 = Math.min(...q.map(p => p[1])); return y >= y0 - 4 && y < d + mykstoy(x / 7, y0, fro) * 9 && m(x, Math.max(y, y0 + 1)); };
const SNO = {
  sankerhytte_2: u => { sno(u, (x, y) => TORV2.some((q, i) => flekk(q, [70, 49, 28][i], 5)(x, y)) && Math.hypot(x - 41, y - 60) > 10 || flekk([[V - 4, G2 - 41], [V + 2, G2 - 52], [V + 42, G2 - 52], [V + 48, G2 - 41]], G2 - 49, 3)(x, y), { ut: 1, fro: 2 }); hauger(u, [[13, G2 + 1, 10, 4], [108, G2 + 1, 9, 4]], { ut: 1, fro: 3 }); [10, 24, 56, 72].forEach((x, i) => istapp(u, x, 88, 3 + i % 3)); },
  sankerhytte_3: u => { sno(u, (x, y) => TORV3.some((q, i) => flekk(q, [62, 41, 22][i], 5)(x, y)) && Math.hypot(x - 41, y - 53) > 10 || flekk([[V - 4, G3 - 61], [V + 2, G3 - 74], [V + 42, G3 - 74], [V + 48, G3 - 61]], G3 - 70, 3)(x, y), { ut: 1, fro: 2 }); hauger(u, [[13, G3 + 1, 10, 4], [108, G3 + 1, 9, 4]], { ut: 1, fro: 3 }); [10, 24, 56, 72].forEach((x, i) => istapp(u, x, 80, 3 + i % 3)); },
  skogvokterhytte_2: u => { sno(u, (x, y) => (flekk([[12, 28], [66, 28], [79, 82], [0, 82]], 54, 4)(x, y) && !P([[39, 33], [59, 59], [59, 82], [19, 82], [19, 59]])(x, y)) || flekk([[39, 36], [55, 57], [23, 57]], 44, 6)(x, y) || flekk([[V + 2, G2 - 54], [V + 42, G2 - 54], [V + 47, G2 - 43], [V - 3, G2 - 43]], G2 - 51, 3)(x, y), { ut: 1, fro: 3 }); hauger(u, [[9, G2 + 1, 10, 4], [108, G2 + 1, 9, 4]], { ut: 1, fro: 3 }); [8, 20, 60, 72].forEach((x, i) => istapp(u, x, 83, 3 + i % 3)); },
  skogvokterhytte_3: u => { sno(u, (x, y) => (flekk([[22, 42], [72, 42], [82, 90], [30, 90]], 62, 4)(x, y) && x > 31 && !P([[49, 42], [68, 66], [68, 90], [30, 90], [30, 66]])(x, y)) || flekk([[49, 45], [64, 65], [34, 65]], 53, 6)(x, y) || flekk([[15, 3], [35, 27], [0, 27]], 14, 7)(x, y) || flekk([[V + 2, G3 - 76], [V + 42, G3 - 76], [V + 47, G3 - 63], [V - 3, G3 - 63]], G3 - 72, 3)(x, y), { ut: 1, fro: 3 }); hauger(u, [[9, G3 + 1, 10, 4], [108, G3 + 1, 9, 4]], { ut: 1, fro: 3 }); [38, 50, 64, 76].forEach((x, i) => istapp(u, x, 91, 3 + i % 3)); },
};
// veggene går helt ut til venstre kant, så lerretet får litt luft der, og streken rundt fullføres
const LUFT = 3, luft = u => { const v = new Bilde(u.b + LUFT, u.h); v.legg(u, LUFT, 0); for (let y = 0; y < u.h; y++) if (u.a(0, y)) v.p(LUFT - 1, y, KANT); return v; };
const hyttetrinn = legg => { for (const [n, [h, fot, f]] of Object.entries(TRINN)) { const u = ny(B, h, f), v = kopi(u); SNO[n](v); legg(n, luft(u), M + LUFT, fot); legg(n + '_v', luft(v), M + LUFT, fot); } };
module.exports = { hyttetrinn };

if (require.main === module) { // prøveark: node Verktoy/hyttetrinn.js <fil>
  const c = new Bilde(4 * 140 + 10, 370), q = []; c.flate(0, 0, c.b, 185, '#2f7d4c'); c.flate(0, 185, c.b, 185, '#c8d4ea'); hyttetrinn((n, u, fx, fy) => q.push([u, fx, fy]));
  q.forEach(([u, fx, fy], i) => c.legg(u, 10 + (i >> 1) * 140, (i % 2) * 185 + 175 - fy)); require('fs').writeFileSync(process.argv[2], c.skala(3).png()); }
