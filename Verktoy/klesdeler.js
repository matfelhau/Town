// Flere frisyrer, skjegg, hatter, plagg og småting. deler.js gjør dem om til lag, og folk.txt sier hvem som bruker dem.
// Lerretet er som i figurer.js: midten på x 30, hodet fra y 3 til 30, overkroppen fra 33 til 52. Ingenting bør gå utenfor x 5 til 55
'use strict';
const { E, P, K, S, F, INK, W, form } = require('./kunst.js'), f = require('./figurer.js'), { T, BAK, FORAN, lokk, krus, tvinn, FOLD } = f;
const speilet = q => q.map(([x, y, ...r]) => [60 - x, y, ...r]), begge = (q, tegn) => [q, speilet(q)].forEach(tegn), stripe = x => x % 2 ? -0.12 : 0, bark = (x, y) => Math.sin(x * 1.4 + Math.sin(y * 0.3) * 2) > 0.4 ? -0.18 : 0;
const blomst = (u, x, y, r) => { [[0, -1], [1, 0], [0, 1], [-1, 0]].forEach(([a, b]) => u.p(x + a, y + b, r[5])); u.p(x, y, F.gul[5]); u.p(x + 1, y + 1, r[3]); };
const blad = (u, x, y, h) => { u.p(x, y, F.gronn[5]); u.p(x + h, y, F.gronn[4]); u.p(x + h, y - 1, F.gronn[6]); u.p(x, y + 1, F.gronn[2]); };

// ---------------------------------------------------------------- hår bak kroppen
const BAK2 = {
  langkrull: (u, r) => form(u, [E(30, 14, 14, 11), E(17.6, 22, 5, 7), E(42.4, 22, 5, 7), E(18, 32, 5, 6), E(42, 32, 5, 6), E(20.5, 40, 4.4, 4.6), E(39.5, 40, 4.4, 4.6)], r, { rund: 5, tekst: krus, lys: -0.05 }),
  halvt: (u, r) => { BAK.langt(u, r); form(u, E(30, 4.8, 4.8, 3.8), r, { rund: 4, tekst: lokk, lys: 0.05 }); },
  langflette: (u, r) => { form(u, S([[34, 24, 3], [40.5, 32, 3], [42.5, 41, 2.7], [42, 50, 1.6]]), r, { rund: 3, tekst: tvinn }); u.flate(40, 47, 4, 2, M_(u, 'PYNT', 4)); },
  smaafletter: (u, r) => { form(u, K([[19, 12], [30, 5], [41, 12], [42, 26], [30, 30], [18, 26]]), r, { rund: 5, lys: -0.15 }); [18, 21.5, 25, 35, 38.5, 42].forEach((x, i) => form(u, S([[30 + (x - 30) * 0.9, 16, 1.6], [x, 30, 1.6], [x + (x < 30 ? -0.4 : 0.4), 41 - Math.abs(i - 2.5) * 0.6, 1.2]]), r, { rund: 2, tekst: tvinn })); },
  lavknute: (u, r) => form(u, [E(20.4, 28, 4.6, 4)], r, { rund: 4, tekst: (x, y) => Math.sin(Math.hypot(x - 19, y - 27) * 2) > 0.4 ? -0.16 : 0.05 }),
  fontene: (u, r) => { form(u, [S([[24, 8, 2.6], [18, 3.4, 2.6], [12.6, 6, 1.2]]), S([[36, 8, 2.6], [42, 3.4, 2.6], [47.4, 6, 1.2]])], r, { rund: 3, tekst: lokk }); },
  piskehale: (u, r) => form(u, S([[30, 24, 3], [38, 29, 2.6], [41.4, 36, 2.2], [40.6, 42, 1]]), r, { rund: 3, tekst: lokk }),
};
// ---------------------------------------------------------------- hår foran ansiktet
const FORAN2 = {
  sidehale: (u, r) => { FORAN.sving(u, r); form(u, S([[20.4, 20, 2.4], [18.6, 27, 3.2], [20.6, 34, 3.4], [22.4, 41, 2.6], [22, 46, 1]]), r, { rund: 4, tekst: lokk }); u.flate(17, 26, 5, 2, M_(u, 'PYNT', 4)); u.p(18, 26, M_(u, 'PYNT', 6)); },
  hanekam: (u, r) => { FORAN.snau(u, r); form(u, K([[27, 12], [25.6, 5], [27, 1.8], [30, 3.4], [33, 1.4], [34.4, 5], [33, 12], [30, 13.6]]), r, { rund: 4, lys: 0.08, tekst: x => x % 2 ? -0.14 : 0.06 }); },
  underklipp: (u, r) => { FORAN.snau(u, r); form(u, K([[21, 12], [20.6, 6], [26, 2], [35, 1.8], [40.4, 6], [41.6, 14], [37.4, 13], [33, 10], [26, 10.4]]), r, { rund: 5, tekst: (x, y) => Math.sin(x * 0.7 + y * 1.1) > 0.5 ? 0.14 : 0 }); },
  gardin: (u, r) => { [[[30.4, 3], [22, 5.4], [18.4, 12], [19.6, 21], [22, 18.6], [25, 13.4], [30.4, 9]], [[29.6, 3], [38, 5.4], [41.6, 12], [40.4, 21], [38, 18.6], [35, 13.4], [29.6, 9]]].forEach(q => form(u, K(q), r, { rund: 4, tekst: lokk })); },
  tynt: (u, r) => { [E(20.2, 17, 2, 4.4), E(39.8, 17, 2, 4.4)].forEach(q => form(u, q, r, { rund: 2, tekst: lokk })); u.strek([[24, 8], [30, 5.6], [36, 7.4]], r[4]); u.strek([[25, 9.4], [30, 7.4], [35, 9]], r[3]); },
  virvel: (u, r) => { form(u, K([[21, 15], [20, 10], [24, 5.6], [30, 4], [36, 5.6], [40, 10], [39, 15], [36, 11], [30, 9.4], [24, 11]]), r, { rund: 4, tekst: lokk }); form(u, S([[29, 5, 1.8], [31.4, 1.6, 1.6], [34.4, 2.2, 0.8]]), r, { rund: 2 }); },
  luggfletter: (u, r) => { FORAN.pannelugg(u, r); begge([[19.4, 20, 2.4], [17.6, 27, 2.6], [18.8, 34, 2.4], [19, 40, 1.6]], p => { form(u, S(p), r, { rund: 3, tekst: tvinn }); const x = p[3][0]; u.flate(Math.round(x) - 2, 38, 4, 2, M_(u, 'PYNT', 4)); }); },
};
// ---------------------------------------------------------------- skjegg
const SKJEGG2 = {
  kinnskjegg: (u, r) => begge([[21.4, 18, 1.8], [22, 24, 2.6], [25, 28, 1.8]], p => form(u, S(p), r, { rund: 3, tekst: lokk })),
  langt: (u, r) => { form(u, K([[21.4, 21], [24.4, 24.6], [30, 25], [35.6, 24.6], [38.6, 21], [38.4, 28], [35, 37], [31, 46], [28.4, 46], [25, 37], [21.6, 28]]), r, { rund: 5, tekst: lokk }); form(u, S([[25, 24, 1.4], [30, 23, 1.6], [35, 24, 1.4]]), r, { rund: 2, lys: 0.1 }); },
  hestesko: (u, r) => form(u, S([[25.4, 30.6, 1.1], [25.2, 25.4, 1.4], [30, 23, 1.5], [34.8, 25.4, 1.4], [34.6, 30.6, 1.1]]), r, { rund: 2, tekst: lokk }),
  to_fletter: (u, r) => { form(u, K([[21.4, 21], [24.4, 24.6], [30, 25], [35.6, 24.6], [38.6, 21], [37.6, 29], [30, 33.6], [22.4, 29]]), r, { rund: 4, tekst: lokk }); begge([[26, 31, 2], [25.4, 37, 1.9], [26, 42, 1.2]], p => { form(u, S(p), r, { rund: 2, tekst: tvinn }); u.flate(Math.round(p[2][0]) - 1, 39, 3, 1, F.messing[5]); }); form(u, S([[25, 24, 1.4], [30, 23, 1.6], [35, 24, 1.4]]), r, { rund: 2, lys: 0.1 }); },
};
// ---------------------------------------------------------------- hatter. f er hattens farge og g er pyntefargen
const kalott = (u, r, o = {}) => form(u, K([[18.8, 12], [20.2, 5], [26, 1.6], [34, 1.6], [39.8, 5], [41.2, 12], [30, 10]]), r, { rund: 6, ...o });
const kant = (u, r, o = {}) => form(u, K([[18, 13.6], [18.6, 9.8], [30, 7.8], [41.4, 9.8], [42, 13.6], [30, 11.8]]), r, { rund: 3, ...o });
const HATT2 = {
  sikspens: (u, h) => { form(u, K([[17.4, 11], [18.4, 5.4], [25, 2.2], [35, 2.2], [41.6, 5.4], [42.6, 11], [30, 9.4]]), h, { rund: 5, tekst: (x, y) => x % 4 === 0 || y % 4 === 0 ? -0.12 : 0 }); form(u, K([[21, 12.4], [24, 9.6], [30, 8.8], [36, 9.6], [39, 12.4], [30, 13.4]]), h, { rund: 3, lys: -0.12 }); u.flate(29, 1, 3, 2, h[5]); },
  turban: (u, h, g) => { form(u, K([[18, 13], [17, 7], [22, 2], [30, 0.8], [38, 2], [43, 7], [42, 13], [30, 10.4]]), h, { rund: 6, tekst: (x, y) => (x * (x < 30 ? 1 : -1) + y * 2 + 60) % 6 < 2 ? -0.26 : 0 }); form(u, E(30, 7.4, 2, 2.4), g, { rund: 2 }); u.p(29, 6, W); },
  sivhatt: (u) => form(u, K([[9, 14.4], [16, 10], [24, 4], [30, 0.6], [36, 4], [44, 10], [51, 14.4], [40, 15], [30, 13], [20, 15]]), T.sennep, { rund: 5, tekst: (x, y) => (y + Math.abs(x - 30) * 0.35 | 0) % 3 === 0 ? -0.2 : (x + y) % 4 === 0 ? 0.1 : 0 }),
  orelue: (u, h, g) => { form(u, K([[18.5, 12], [20, 5.4], [26, 2], [34, 2], [40, 5.4], [41.5, 12], [30, 10]]), h, { rund: 6, tekst: (x, y) => y === 6 ? (x % 2 ? 0.3 : -0.2) : 0 }); for (let x = 20; x < 41; x++) if ((x + 1) % 3) u.p(x, 8 - (x > 23 && x < 37 ? 1 : 0), g[4]); kant(u, h, { lys: 0.05, tekst: stripe }); begge([[19.4, 13, 2.6], [18.8, 19, 2.6], [19.6, 24, 1.2]], p => form(u, S(p), h, { rund: 3 })); begge([[19.4, 25], [19, 31]], p => { u.strek(p, g[4]); u.flate(Math.round(p[1][0]) - 1, 31, 2, 2, g[5]); }); form(u, E(30, 2, 2.4, 1.8), g, { rund: 2, tekst: krus }); },
  hette: (u, h) => form(u, K([[20.4, 21], [21, 13], [25, 9.4], [30, 8.4], [35, 9.4], [39, 13], [39.6, 21], [37.6, 27], [40, 33], [43, 28], [43.6, 15], [39, 4.6], [30, 0.8], [21, 4.6], [16.4, 15], [17, 28], [20, 33], [22.4, 27]]), h, { rund: 5, tekst: FOLD }),
  blomsterkrans: (u, h, g) => { [[19, 12], [21, 9.6], [24, 8], [27, 7], [33, 7], [36, 8], [39, 9.6], [41, 12]].forEach(([x, y], i) => blad(u, x, y + 1, i % 2 ? 1 : -1)); [[20, 11, h], [25, 8, g], [30, 7, h], [35, 8, g], [40, 11, h]].forEach(([x, y, r]) => blomst(u, x, y, r)); },
  bladkrans: (u) => [[18, 14], [19, 11], [22, 9], [25, 8], [28, 7], [32, 7], [35, 8], [38, 9], [41, 11], [42, 14]].forEach(([x, y], i) => { blad(u, x, y, i < 5 ? -1 : 1); blad(u, x, y - 2, i < 5 ? 1 : -1); }),
  bjornelue: (u, h, g) => { [20.6, 39.4].forEach(x => { form(u, E(x, 3.8, 3.4, 3.2), h, { rund: 3, tekst: krus }); u.flate(Math.round(x) - 1, 3, 2, 2, g[4]); }); kalott(u, h, { tekst: krus }); kant(u, h, { lys: 0.1, tekst: krus }); },
  papirhatt: (u) => { form(u, P([[17, 11.6], [30, 0.4], [43, 11.6], [30, 9.6]]), F.hvit, { rund: 3 }); form(u, K([[16.6, 13.4], [18, 9.8], [30, 8.4], [42, 9.8], [43.4, 13.4], [30, 11.6]]), F.hvit, { rund: 2, lys: -0.1 }); u.strek([[30, 2], [30, 8]], F.hvit[2]); },
  laerlue: (u, h) => { kalott(u, h); u.strek([[30, 2], [30, 9]], h[1]); kant(u, h, { lys: -0.08 }); begge([[19.4, 12, 2.2], [19.2, 19, 2.2], [20.4, 24, 1.2]], p => form(u, S(p), h, { rund: 2 })); [21, 25, 35, 39].forEach(x => u.p(x, x < 24 || x > 36 ? 11 : 9, F.messing[5])); },
  nesehjelm: (u, h) => { kalott(u, F.jern, { prikk: 0.1 }); u.strek([[30, 1.6], [30, 9]], F.jern[6]); u.strek([[31, 2], [31, 9]], F.jern[2]); kant(u, h, { lys: 0.04 }); u.flate(29, 11, 3, 8, F.jern[4]); u.flate(29, 11, 1, 8, F.jern[6]); u.p(29, 19, F.jern[2]); u.p(30, 19, F.jern[2]); u.p(31, 19, F.jern[1]); [20, 24, 36, 40].forEach(x => u.p(x, x < 22 || x > 38 ? 12 : 10, F.messing[6])); },
  brynjehette: (u) => form(u, K([[20.6, 21], [21.4, 13], [25, 10], [30, 9.2], [35, 10], [38.6, 13], [39.4, 21], [36.8, 28], [30, 31], [38, 36], [42, 30], [42.4, 15], [38.6, 5], [30, 1.8], [21.4, 5], [17.6, 15], [18, 30], [22, 36], [30, 31], [23.2, 28]]), F.jern, { rund: 5, tekst: (x, y) => (x + (y & 1)) % 2 ? -0.18 : 0.08 }),
  vingehjelm: (u, h) => { begge([[19, 8, 2.4], [15, 4, 2.2], [13.6, 0.8, 0.9]], p => form(u, S(p), F.hvit, { rund: 2, tekst: (x, y) => (x + y) % 3 === 0 ? -0.2 : 0 })); kalott(u, F.messing, { prikk: 0.1 }); kant(u, h); u.flate(29, 3, 3, 3, h[5]); u.p(29, 3, W); },
  pannering: (u, h) => { for (let x = 19; x < 42; x++) { const y = Math.round(9.4 + ((x - 30) / 11) ** 2 * 2.6); u.p(x, y, F.messing[5]); u.p(x, y + 1, F.messing[2]); } form(u, E(30, 9.4, 2, 1.8), h, { rund: 2 }); u.p(29, 8, W); },
  lerretslue: (u, h) => { kalott(u, h, { tekst: FOLD }); kant(u, h, { lys: 0.12 }); },
  kronehatt: (u, h, g) => { form(u, K([[15, 13], [20, 10.4], [30, 9.4], [40, 10.4], [45, 13], [40, 14.4], [30, 13.4], [20, 14.4]]), h, { rund: 3 }); form(u, P([[21, 11], [20.6, 1.4], [39.4, 1.4], [39, 11]]), h, { rund: 6 }); u.flate(21, 8, 19, 2, g[4]); u.flate(21, 8, 19, 1, g[5]); },
};
// ---------------------------------------------------------------- plagg på overkroppen. m er kroppen, c er barn, L er stoffet og B er pyntefargen
const LIV2 = {
  strikkejakke: (u, m, c, L, B) => { const y = c ? 46 : 53; [[[14, 30], [27, 30], [28.6, 38], [28.6, y], [14, y]], [[46, 30], [33, 30], [31.4, 38], [31.4, y], [46, y]]].forEach(q => form(u, P(q), L, { bare: m, rund: 4, tekst: (x, j) => (x + (j & 1)) % 3 === 0 ? -0.2 : 0 })); (c ? [38, 42] : [40, 44, 48]).forEach(j => { u.p(32, j, B[5]); u.p(32, j + 1, B[2]); }); },
  broderi: (u, m, c, L, B) => { const y = c ? 34 : 36; for (let x = 20; x < 41; x++) { const d = Math.round(Math.abs(x - 30) * -0.35); [[y + 1 + d, 4], [y + 3 + d, x % 3 ? 0 : 5]].forEach(([j, t]) => { if (t && m[j * 76 + x]) u.p(x, j, B[t]); }); } for (let j = y + 2; j < (c ? 45 : 50); j++) { u.p(30, j, j % 3 ? B[4] : B[6]); if (j % 3 === 1) { u.p(28, j, B[4]); u.p(32, j, B[4]); } } },
  sjerp: (u, m, c, L, B) => { const y = c ? 42 : 46; for (let x = 14; x < 47; x++) for (let j = 0; j < 4; j++) if (m[(y + j) * 76 + x]) u.p(x, y + j, B[[5, 4, 3, 1][j] - ((x + j) % 5 === 0 ? 1 : 0)]); form(u, S([[25, y + 3, 1.8], [24, y + (c ? 6 : 10), 1.4]]), B, { rund: 2 }); },
  snoring: (u, m, c, L, B) => { const y = c ? 35 : 38; form(u, P([[14, y - 1], [46, y - 1], [46, c ? 46 : 50], [14, c ? 46 : 50]]), L, { bare: m, rund: 5 }); for (let i = 0; i < (c ? 3 : 4); i++) { const j = y + i * 3; u.strek([[28, j], [32, j + 2]], B[5]); u.strek([[32, j], [28, j + 2]], B[4]); } },
  lapper: (u, m, c) => [[c ? 25 : 24, c ? 38 : 40, T.sennep, 4], [c ? 32 : 33, c ? 41 : 45, F.bla, 4]].forEach(([x, y, r, b]) => { u.flate(x, y, b, 4, r[4]); u.flate(x, y, b, 1, r[5]); [[x, y], [x + b - 1, y], [x, y + 3], [x + b - 1, y + 3]].forEach(([a, j]) => u.p(a, j, r[1])); u.p(x + 1, y + 2, r[2]); }),
  laerbrynje: (u, m, c, L) => { form(u, P([[14, 31], [46, 31], [46, 54], [14, 54]]), L, { bare: m, rund: 6, tekst: (x, y) => y % 5 === 0 ? -0.24 : 0 }); for (let y = 37; y < 52; y += 5) for (let x = 20; x < 42; x += 4) if (m[y * 76 + x]) u.p(x + (y % 2), y, F.messing[5]); u.strek([[24, 33], [27, 37]], L[6], m); u.strek([[36, 33], [33, 37]], L[6], m); },
  ringbrynje: (u, m) => { form(u, P([[14, 31], [46, 31], [46, 54], [14, 54]]), F.jern, { bare: m, rund: 6, tekst: (x, y) => (x + (y & 1)) % 2 ? -0.2 : 0.08 }); for (let x = 14; x < 47; x++) if (m[50 * 76 + x]) { u.p(x, 49, T.laer[4]); u.p(x, 50, T.laer[1]); } u.flate(29, 49, 3, 2, F.messing[5]); },
  vaapenkjole: (u, m, c, L, B) => { form(u, P([[23, 31], [37, 31], [38, 54], [22, 54]]), L, { bare: m, rund: 5, tekst: FOLD }); form(u, P([[30, 37], [34, 41], [30, 46], [26, 41]]), B, { rund: 3 }); },
  laeger: (u, m, c, L) => { form(u, P([[14, 31], [46, 31], [46, 54], [14, 54]]), L, { bare: m, rund: 6, tekst: FOLD }); u.flate(32, 39, 5, 1, F.gront[4]); u.flate(34, 37, 1, 5, F.gront[4]); u.strek([[29, 34], [29, 53]], L[2], m); },
  barkvest: (u, m, c) => { const y = c ? 46 : 52; [[[14, 30], [27, 30], [28, 40], [27, y], [14, y]], [[46, 30], [33, 30], [32, 40], [33, y], [46, y]]].forEach(q => form(u, P(q), F.bark, { bare: m, rund: 4, tekst: bark })); [[24, 36], [35, 39], [25, 44]].forEach(([x, j]) => blad(u, x, c ? j - 2 : j, 1)); },
};
// ---------------------------------------------------------------- over skuldrene, også over armene. r er skjerffargen, B er pyntefargen og Y flytter punktene for barn
const HALS2 = {
  poncho: (u, r, B, Y) => { const s = Y([[17.6, 39], [23, 33], [30, 35], [37, 33], [42.4, 39], [43, 45], [30, 52], [17, 45]]); form(u, K(s), r, { rund: 6, tekst: (x, y) => { const d = Math.round(y - Math.abs(x - 30) * -0.45); return d % 9 < 2 ? -0.3 : d % 9 === 4 ? 0.2 : 0; } }); const [a, , , , b, c, d, e] = s; [[a, e], [e, d], [d, c], [c, b]].forEach(([p, q], i) => { if (i === 1 || i === 2) u.strek([[p[0], p[1] - 1], [q[0], q[1] - 1]], B[5]); }); },
  reinpels: (u, r, B, Y) => { form(u, K(Y([[17, 40], [20.6, 34], [26, 31.4], [30, 34], [34, 31.4], [39.4, 34], [43, 40], [38, 43.6], [30, 45], [22, 43.6]])), T.laer, { rund: 5, tekst: (x, y) => (x * 5 + y * 3) % 11 === 0 ? 0.35 : 0 }); form(u, K(Y([[21, 34], [25.4, 31], [30, 33.6], [34.6, 31], [39, 34], [35, 36.6], [30, 37], [25, 36.6]])), T.lin, { rund: 3, tekst: krus }); },
  perler: (u, r, B, Y) => Y([[24, 33], [25, 35], [27, 37], [30, 38], [33, 37], [35, 35], [36, 33]]).forEach(([x, y], i) => { const q = [Math.round(x), Math.round(y)]; const t = i === 3 ? F.gul : i % 2 ? B : r; u.p(q[0], q[1], t[5]); u.p(q[0], q[1] + 1, t[2]); }),
  krystall: (u, r, B, Y) => { const [[a, b], [c, d], [e, g]] = Y([[25, 33], [30, 38], [35, 33]]); u.strek([[a, b], [c, d]], F.messing[4]); u.strek([[c, d], [e, g]], F.messing[4]); const x = Math.round(c), y = Math.round(d); u.flate(x - 1, y, 3, 3, F.vann[5]); u.p(x, y + 3, F.vann[3]); u.p(x - 1, y, W); },
  slips: (u, r, B, Y) => { const [[x, y]] = Y([[30, 34.6]]); form(u, [P([[x, y], [x - 5, y - 2.6], [x - 5, y + 2.6]]), P([[x, y], [x + 5, y - 2.6], [x + 5, y + 2.6]])], r, { rund: 2 }); u.flate(Math.round(x) - 1, Math.round(y) - 1, 2, 2, r[5]); },
  maaleband: (u, r, B, Y) => { const s = Y([[24, 32.6], [23.4, 38], [24, 45]]), t = speilet(s); [s, t].forEach(q => { for (const d of [0, 1]) u.strek(q.map(([x, y]) => [x + d, y]), d ? F.gul[3] : F.gul[5]); }); [36, 39, 42].forEach(y => { u.p(24, y, INK); u.p(36, y, INK); }); },
  sorgeslor: (u, r, B, Y) => form(u, K(Y([[18, 40], [21, 34], [30, 35], [39, 34], [42, 40], [37, 46], [30, 48], [23, 46]])), F.svart, { rund: 5, tekst: tvinn }),
};
// ---------------------------------------------------------------- på ryggen, bak alt annet. L er plaggfargen, B er pyntefargen og H er fargen på hatten, som skjoldet følger
const RYGG = {
  skjold: (u, L, B, H) => { form(u, E(42, 41, 13, 14), F.jern, { rund: 3 }); form(u, E(42, 41, 11.4, 12.4), H, { rund: 6, tekst: x => x % 5 === 0 ? -0.24 : 0 }); [[42, 28], [53, 36], [53, 46], [47, 53]].forEach(([x, y]) => u.p(x, y, F.jern[6])); },
  kogger: (u) => { [[38, 26], [41, 24.6], [44, 26.4]].forEach(([x, y]) => { u.strek([[x, y], [x - 2, 36]], F.tre[4]); form(u, S([[x + 0.3, y - 1, 1.5], [x - 0.4, y + 3, 1.2]]), F.hvit, { rund: 2 }); }); form(u, S([[41, 34, 3.6], [36, 50, 3]]), T.laer, { rund: 3 }); },
  sekk: (u, L) => { form(u, K([[17, 40], [20, 33], [30, 31], [40, 33], [43, 40], [43.6, 50], [40, 55], [20, 55], [16.4, 50]]), L, { rund: 6, tekst: FOLD }); form(u, S([[17, 32, 3], [30, 30.6, 3.2], [43, 32, 3]]), T.graatre, { rund: 3, tekst: tvinn }); },
  staver: (u) => { form(u, S([[40, 28, 2.6], [22, 58, 2.6]]), T.graatre, { rund: 3 }); form(u, S([[44, 30, 2.4], [26, 60, 2.4]]), F.bark, { rund: 3, tekst: bark }); },
};
// ---------------------------------------------------------------- helt ytterst. B er pyntefargen, R er en ekstra farge og H er hendene
const PYNT2 = {
  oyelapp: (u) => { u.strek([[21, 12], [39, 22]], INK); u.mal(E(25, 19, 3.4, 3), INK); u.p(24, 18, F.svart[5]); },
  krigsmaling: (u, B) => [[23, 22], [35, 22]].forEach(([x, y]) => { u.flate(x, y, 4, 1, B[4]); u.flate(x, y + 2, 4, 1, B[4]); }),
  dukke: (u, B, H) => { form(u, P([[35, 45], [41, 45], [42.6, 52], [33.4, 52]]), B, { rund: 3 }); form(u, E(38, 42, 3, 2.8), F.tre, { rund: 2, lys: 0.2 }); form(u, S([[35.4, 40.4, 1.4], [38, 39, 1.6], [40.6, 40.4, 1.4]]), T.sennep, { rund: 2 }); u.p(37, 42, INK); u.p(39, 42, INK); form(u, E(36.4, 46.6, 2, 1.8), H, { rund: 3 }); },
  bamse: (u, B, H) => { form(u, E(38, 48.4, 3.8, 4), T.laer, { rund: 3 }); form(u, [E(35.6, 40.4, 1.6, 1.5), E(40.4, 40.4, 1.6, 1.5), E(38, 43, 3.4, 3)], T.laer, { rund: 3, lys: 0.06 }); u.p(37, 42, INK); u.p(39, 42, INK); u.p(38, 44, INK); u.flate(36, 46, 5, 1, B[5]); form(u, E(35.4, 47.4, 2, 1.8), H, { rund: 3 }); },
  tresverd: (u, B, H) => { form(u, S([[41, 45, 1.3], [45.6, 30, 1.2]]), F.tre, { rund: 2, lys: 0.1 }); form(u, S([[37.6, 43.8, 1.1], [44, 45.8, 1.1]]), F.tre, { rund: 2 }); form(u, E(40, 47, 2.1), H, { rund: 3 }); },
  vindmolle: (u, B, H) => { u.strek([[41, 47], [44, 33]], F.tre[4]); [[0, -3, F.rod], [3, 0, F.gul], [0, 3, F.bla], [-3, 0, F.gront]].forEach(([a, b, r]) => form(u, P([[44, 32], [44 + a - b * 0.5, 32 + b - a * 0.5], [44 + a + b * 0.5, 32 + b + a * 0.5]]), r, { rund: 2 })); u.p(44, 32, W); form(u, E(40.4, 47, 2.1), H, { rund: 3 }); },
  sverdslire: (u) => { form(u, S([[38, 49, 1.8], [44.4, 63, 1.4]]), T.laer, { rund: 2 }); u.strek([[35.6, 45], [38, 49]], F.messing[4]); form(u, S([[35.6, 50, 1], [40.4, 47.6, 1]]), F.messing, { rund: 2 }); u.flate(44, 62, 2, 2, F.jern[5]); },
  saks: (u) => { u.strek([[37, 48], [39, 55]], F.jern[6]); u.strek([[40, 48], [38, 55]], F.jern[4]); [[36, 46], [40, 46]].forEach(([x, y]) => { u.p(x, y, F.rod[4]); u.p(x + 1, y + 1, F.rod[4]); u.p(x - 0, y + 1, F.rod[3]); }); },
  bok: (u, B, H) => { form(u, P([[33, 41], [42, 41], [42, 52], [33, 52]]), F.vin || T.vin, { rund: 2 }); u.flate(41, 42, 2, 10, W); u.flate(35, 44, 4, 1, F.messing[5]); u.flate(35, 46, 4, 1, F.messing[5]); form(u, E(37, 51.4, 2.3), H, { rund: 3 }); },
  arr: (u) => { u.strek([[34, 15], [37, 25]], '#d8605c'); u.p(35, 21, '#d8605c'); },
};
let M = null; const M_ = (u, n, t) => (M ? M[n] : F.rod)[t];
module.exports = { BAK2, FORAN2, SKJEGG2, HATT2, LIV2, HALS2, RYGG, PYNT2, merkefarger: m => { M = m; } };
