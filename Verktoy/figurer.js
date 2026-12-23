// Folkene i spillet: 24 voksne og 8 barn, i alle stillinger. innbyggere.js og FOLK i kunst.js brukes bare av konseptbildene. Hver figur er en linje med trekk nederst i filen.
// Lerretet er 60 x 76 (barn 60 x 60) med midten på x 30. Overkropp og bein tegnes hver for seg, så folk kan gå og sitte
'use strict';
const { Bilde, E, P, K, S, F, INK, W, bland, rampe, ny, form } = require('./kunst.js');
const HAAR = { svart: rampe('#0f0d1a', '#23223a', '#3d3f5e', '#8590b4'), brun: rampe('#24120f', '#55301f', '#8a5532', '#d09a60'), kastanje: rampe('#2a0f14', '#6b2a20', '#a84e2c', '#eb9a5c'), rod: rampe('#4a1a18', '#a03c1c', '#e0742c', '#ffc070'), blond: rampe('#6e421f', '#bd8432', '#efc65e', '#fff4bc'), lys: rampe('#7a6450', '#b8a07c', '#e8d8ac', '#fffbe6'), hvit: rampe('#5f5a78', '#a09cb4', '#dcdae2', '#ffffff') };
const T = { ...F, vin: rampe('#2b0d1e', '#6a1c34', '#a83a4c', '#ec8c84'), korall: rampe('#5e1c2c', '#b8443e', '#f07e5e', '#ffcfa4'), sennep: rampe('#4e2a14', '#a0661c', '#d99c34', '#ffe08c'), marine: rampe('#10142e', '#22305c', '#3c5690', '#8fb0dc'), laer: rampe('#2a1518', '#653624', '#9c5e36', '#dba468'), lin: rampe('#75605a', '#b8a088', '#e8dabc', '#fffaea') };
const bein = u => ny(u.b, u.h, () => 0), over = (til, fra, dx = 0, dy = 0) => { for (let y = 0; y < fra.h; y++) for (let x = 0; x < fra.b; x++) { const k = (y * fra.b + x) * 4, X = x + dx, Y = y + dy; if (fra.d[k + 3] && til.inne(X, Y)) til.d.set(fra.d.subarray(k, k + 4), (Y * til.b + X) * 4); } };
// ytterste piksel rundt hele figuren blir blekk, så omrisset er tynt og likt overalt
const omriss = u => { const q = []; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y) && (!u.a(x - 1, y) || !u.a(x + 1, y) || !u.a(x, y - 1) || !u.a(x, y + 1))) q.push([x, y]); q.forEach(([x, y]) => u.p(x, y, INK)); };
const speilet = q => q.map(([x, y, ...r]) => [60 - x, y, ...r]), hud = (u, f, h, o = {}) => form(u, f, h, { rund: 4, prikk: 0.12, lys: 0.08, ...o });

// ---------------------------------------------------------------- hår. bak ligger bak kroppen, foran ligger over ansiktet
const glans = (x, y) => { const d = y - 9 - (x - 30) ** 2 * 0.035; return (Math.abs(d) < 1.3 ? 0.2 : 0) + (Math.sin(x * 1.25 + y * 0.35) > 0.6 ? -0.12 : 0); }, lokk = (x, y) => Math.sin(x * 1.1 + Math.sin(y * 0.45) * 1.8) > 0.5 ? -0.15 : Math.sin(x * 1.1 + Math.sin(y * 0.45) * 1.8) < -0.75 ? 0.13 : 0, krus = (x, y) => Math.sin(x * 1.3 + y * 0.3) * Math.sin(y * 1.2) > 0.3 ? 0.17 : -0.04, tvinn = (x, y) => (x + y * 2) % 7 < 2 ? -0.24 : 0;
const perle = (x, y) => y % 4 === 0 ? -0.24 : y % 4 === 1 ? 0.1 : 0, rad = (x, y) => (Math.round(x + (y - 6) * (x < 30 ? 0.35 : -0.35)) % 4 === 0 ? -0.34 : 0.05);
const kappe = (u, r, linje, o = {}) => form(u, K([[19.5, 21], [18, 13], [22, 6], [30, 3], [38, 6], [42, 13], [40.5, 21], ...linje]), r, { rund: 5, tekst: glans, ...o });
const LINJE = { side: [[39, 15], [35, 12], [29, 9], [25, 13], [21.5, 17]], midt: [[39, 17], [35, 12], [30.5, 8], [26, 12], [21, 17]], lugg: [[39.5, 16], [36, 14.5], [32, 15], [28, 14.5], [24, 15], [20.5, 16]], hoy: [[39.5, 15], [37, 11], [30, 9.5], [23.5, 11], [20.5, 15]] };
const rosett = (u, x, y, f) => { [[0, -2], [2, 0], [0, 2], [-2, 0]].forEach(([a, b]) => u.flate(x + a - 1, y + b - 1, 2, 2, f[5])); [[1, 2], [2, 1], [-1, 2]].forEach(([a, b]) => u.p(x + a, y + b, f[3])); u.flate(x - 1, y - 1, 2, 2, F.gul[5]); };
const flette = (u, q, r, baand) => { form(u, S(q), r, { rund: 3, tekst: tvinn }); const [x, y] = q[q.length - 1]; u.flate(Math.round(x) - 2, Math.round(y) - 3, 4, 2, baand[4]); u.p(Math.round(x) - 2, Math.round(y) - 3, baand[6]); };
const BAK = {
  langt: (u, r) => form(u, K([[19, 12], [30, 5], [41, 12], [43, 25], [42, 36], [43.5, 43], [37, 45], [30, 42], [23, 45], [16.5, 43], [18, 36], [17, 25]]), r, { rund: 6, tekst: lokk, lys: -0.1 }),
  bolger: (u, r) => form(u, [K([[18, 12], [30, 5], [42, 12], [44, 24], [45, 34], [41, 40], [30, 38], [19, 40], [15, 34], [16, 24]]), E(18, 36, 4, 5), E(42, 36, 4, 5)], r, { rund: 5, tekst: lokk, lys: -0.06 }),
  bob: (u, r) => form(u, K([[19, 12], [30, 5], [41, 12], [43, 24], [41, 30.5], [30, 30], [19, 30.5], [17, 24]]), r, { rund: 5, tekst: lokk, lys: -0.08 }),
  halvlang: (u, r) => form(u, K([[20, 12], [40, 12], [42, 24], [41, 33], [30, 32], [19, 33], [18, 24]]), r, { rund: 5, tekst: lokk, lys: -0.12 }),
  krull: (u, r) => form(u, [E(30, 14, 14, 12), E(17.5, 20, 5.5, 7), E(42.5, 20, 5.5, 7), E(19, 28, 5, 5), E(41, 28, 5, 5)], r, { rund: 5, tekst: krus }),
  hale: (u, r) => form(u, S([[36, 7, 3.4], [44, 9, 4], [47, 18, 4], [45, 28, 3], [47, 35, 1.4]]), r, { rund: 4, tekst: lokk }),
  afro: (u, r) => form(u, [E(30, 12, 16.5, 12.5), E(17, 18, 5.5, 7), E(43, 18, 5.5, 7)], r, { rund: 7, tekst: krus }),
  locs: (u, r) => { form(u, K([[19, 12], [30, 5], [41, 12], [42.5, 24], [40, 32], [30, 33], [20, 32], [17.5, 24]]), r, { rund: 5, lys: -0.14 }); [[18, 30], [21.5, 36], [26, 34], [34, 34], [38.5, 36], [42, 30]].forEach(([x, y]) => form(u, S([[30 + (x - 30) * 0.92, 14, 2], [x, 24, 2.1], [x + (x < 30 ? -0.6 : 0.6), y, 1.7]]), r, { rund: 3, tekst: perle })); },
  hoyhale: (u, r) => form(u, S([[31, 4.5, 3.6], [37, 2.6, 3.8], [43.5, 7, 4], [46, 16, 4], [44.5, 25, 3], [46.5, 31, 1.4]]), r, { rund: 4, tekst: lokk }),
  tobuns: (u, r) => form(u, [E(20.5, 5.2, 4.8, 4.4), E(39.5, 5.2, 4.8, 4.4)], r, { rund: 4, tekst: (x, y) => Math.sin(Math.hypot((x < 30 ? x - 19 : x - 38), y - 4) * 2) > 0.4 ? -0.16 : 0.05 }),
  bolle: (u, r) => form(u, E(31, 3.4, 4.2, 3.4), r, { rund: 3, tekst: lokk }),
  rottehaler: (u, r, o) => { const q = [[19.5, 13, 2.6], [13.5, 17, 3.6], [12.5, 25, 3.4], [14.5, 31, 1.3]]; [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 4, tekst: lokk })); [15, 43].forEach(x => { u.flate(x, 13, 2, 4, T[o.baand || 'rod'][4]); u.p(x, 13, T[o.baand || 'rod'][6]); }); },
  knute: (u, r) => form(u, E(30, 4.6, 5.4, 4.2), r, { rund: 4, tekst: (x, y) => Math.sin(Math.hypot(x - 28, y - 4) * 2) > 0.4 ? -0.16 : 0.05 }),
};
const FORAN = {
  langt: (u, r) => { kappe(u, r, LINJE.side); form(u, S([[20, 14, 2.2], [18.8, 22, 2.2], [19.5, 30, 1.8], [18.5, 37, 1.4]]), r, { rund: 3, tekst: lokk }); form(u, S([[40, 14, 2.2], [41.2, 22, 2.2], [40.5, 30, 1.8], [41.5, 37, 1.4]]), r, { rund: 3, tekst: lokk }); },
  bolger: (u, r) => { kappe(u, r, LINJE.midt); [[[21, 13, 2.4], [18.5, 20, 2.6], [20, 27, 2.2], [17.5, 34, 2.2]]].forEach(q => [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 3, tekst: lokk }))); },
  bob: (u, r) => { kappe(u, r, LINJE.lugg); const q = [[20, 15, 2], [19, 22, 2.4], [20.5, 28, 1.8]]; [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 3, tekst: lokk })); },
  krull: (u, r) => form(u, [E(23, 9.5, 5, 4), E(30, 7.5, 6, 4.5), E(37, 9.5, 5, 4), E(20, 15, 2.6, 4), E(40, 15, 2.6, 4)], r, { rund: 4, tekst: krus }),
  stramt: (u, r) => kappe(u, r, LINJE.hoy), skill: (u, r) => kappe(u, r, LINJE.midt), sving: (u, r) => kappe(u, r, LINJE.side),
  fletter: (u, r, o) => { kappe(u, r, LINJE.midt); const q = [[20, 18, 2.6], [18, 26, 2.8], [20, 34, 2.6], [20.5, 42, 1.8]]; flette(u, q, r, T[o.baand || 'rod']); flette(u, speilet(q), r, T[o.baand || 'rod']); },
  flette: (u, r, o) => { kappe(u, r, LINJE.side); flette(u, [[39.5, 19, 2.6], [41, 27, 3.2], [38, 35, 3], [36, 44, 2]], r, T[o.baand || 'rod']); form(u, S([[20.5, 14, 1.8], [19.4, 21, 1.6], [20.5, 26, 1.2]]), r, { rund: 2 }); },
  afro: (u, r) => form(u, [E(22.5, 9, 5.5, 5), E(30, 6, 7, 5.4), E(37.5, 9, 5.5, 5), E(19.6, 15, 3, 5), E(40.4, 15, 3, 5)], r, { rund: 6, tekst: krus }),
  locs: (u, r) => { kappe(u, r, LINJE.midt, { tekst: rad }); const q = [[20.6, 13, 2], [18.8, 20, 2], [19.6, 28, 1.7]]; [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 3, tekst: perle })); },
  pannelugg: (u, r) => { kappe(u, r, LINJE.lugg); const q = [[20, 14, 2.2], [18.8, 22, 2.3], [19.6, 30, 2], [18.6, 37, 1.4]]; [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 3, tekst: lokk })); },
  krone: (u, r) => { kappe(u, r, LINJE.midt); form(u, S([[18.6, 14, 2], [22, 8, 2.5], [30, 4.8, 2.7], [38, 8, 2.5], [41.4, 14, 2]]), r, { rund: 3, lys: 0.06, tekst: (x, y) => (x + y) % 5 < 2 ? -0.26 : 0 }); },
  pikse: (u, r) => { form(u, K([[20, 20], [18, 13], [21, 6], [29, 2.6], [38, 5], [42, 12], [40, 21], [39, 15], [36, 12.5], [31, 14.6], [25, 15.4], [22, 14]]), r, { rund: 5, tekst: glans }); form(u, S([[20.4, 14, 1.8], [20, 20, 1.6], [21.4, 23.5, 1]]), r, { rund: 2 }); },
  rader: (u, r) => kappe(u, r, LINJE.hoy, { tekst: rad }),
  lang_lugg: (u, r) => { kappe(u, r, LINJE.lugg); },
  // herrer
  bakover: (u, r) => form(u, K([[20.4, 19], [18.6, 11], [22, 4.6], [30, 2.2], [38, 4.6], [41.4, 11], [39.6, 19], [38.4, 12], [34, 9], [30, 8.4], [26, 9], [21.8, 12]]), r, { rund: 5, tekst: (x, y) => Math.sin((x - 30) * 1.2) > 0.55 ? -0.18 : y < 6 ? 0.08 : 0 }),
  sidesveis: (u, r) => form(u, K([[20.4, 19], [18.6, 12], [21, 6], [26, 3], [35, 2.4], [41, 6.4], [41.6, 13], [39.6, 19], [38.6, 14], [36, 13.4], [30, 11.8], [25, 8.4], [23, 11], [22, 14]]), r, { rund: 5, tekst: (x, y) => Math.sin(x * 0.6 + y * 1.3) > 0.6 ? 0.13 : 0 }),
  bollekutt: (u, r) => form(u, K([[19, 21], [17.6, 13], [21, 6], [30, 2.8], [39, 6], [42.4, 13], [41, 21], [39.4, 16], [35, 15], [30, 15.4], [25, 15], [20.8, 16]]), r, { rund: 6, tekst: glans }),
  flat: (u, r) => form(u, K([[20.4, 18], [19.4, 10], [19.6, 2.6], [22, 1.2], [38, 1.2], [40.4, 2.6], [40.6, 10], [39.6, 18], [38.4, 12], [30, 10], [21.8, 12]]), r, { rund: 4, tekst: krus }),
  kort: (u, r) => form(u, K([[20.5, 19], [18.5, 12], [22, 6], [29, 3], [38, 4.5], [41.5, 11], [39.5, 19], [38.5, 13], [33, 11.5], [26, 9.5], [22.5, 13]]), r, { rund: 5, tekst: glans }),
  bustete: (u, r) => form(u, K([[20, 19], [17.5, 13], [19, 10], [19, 6], [23, 6], [24, 1.6], [29, 4], [34, 0.8], [35, 4.6], [40, 4], [40, 8.5], [43, 11], [40, 19], [38, 13], [34, 14.5], [32, 11], [28, 14], [25, 11], [22.5, 15]]), r, { rund: 4, tekst: glans }),
  topp: (u, r) => { form(u, [K([[20.5, 19], [19.5, 12], [22, 8], [23, 13]]), K([[39.5, 19], [40.5, 12], [38, 8], [37, 13]])], r, { rund: 3, lys: -0.12 }); form(u, K([[21, 11], [20.5, 5.5], [26, 1.6], [35, 1.2], [41, 4.6], [40, 11], [36, 10.5], [30, 9], [25, 11.5]]), r, { rund: 5, tekst: (x, y) => Math.sin(x * 0.9 - y * 0.9) > 0.55 ? 0.15 : 0 }); },
  floke: (u, r) => { kappe(u, r, LINJE.midt); const q = [[21, 14, 2], [19.4, 21, 2.2], [20, 28, 1.6]]; [q, speilet(q)].forEach(p => form(u, S(p), r, { rund: 3, tekst: lokk })); },
  smaakrull: (u, r) => form(u, [E(23, 8, 4.4, 4.2), E(29, 5.8, 5, 4.2), E(36, 7, 4.8, 4.2), E(20.4, 13, 2.4, 4), E(39.8, 13, 2.4, 4), E(27, 10, 3, 2.4), E(33.5, 10, 3, 2.2)], r, { rund: 3, tekst: krus }),
  snau: (u, r) => form(u, K([[20.4, 18], [19.6, 11], [23, 6], [30, 4.4], [37, 6], [40.4, 11], [39.6, 18], [38, 12], [30, 10], [22, 12]]), r, { rund: 4, tekst: (x, y) => (x + y) % 3 === 0 ? 0.1 : 0 }),
  krans: (u, r) => [E(20.2, 18, 1.8, 4), E(39.8, 18, 1.8, 4)].forEach(f => form(u, f, r, { rund: 2 })),
};
const HATT = {
  straa: (u, f) => { const t = (x, y) => (x + y * 2) % 4 === 0 ? -0.16 : (x - y) % 5 === 0 ? 0.1 : 0; form(u, K([[10, 13], [18, 10], [30, 9], [42, 10], [50, 13], [41, 15], [30, 13.5], [19, 15]]), T.gul, { rund: 4, tekst: t }); form(u, K([[19.5, 11], [21, 4], [27, 1.4], [33, 1.4], [39, 4], [40.5, 11], [30, 10]]), T.gul, { rund: 6, tekst: t }); for (let x = 20; x < 41; x++) { const y = Math.round(9.6 - (1 - ((x - 30) / 10) ** 2) * 0.8); u.p(x, y, f[4]); u.p(x, y - 1, f[3]); } },
  lue: (u, f) => { form(u, K([[18.5, 12], [20, 5], [26, 1.6], [34, 1.6], [40, 5], [41.5, 12], [30, 10]]), f, { rund: 6, tekst: x => x % 3 === 0 ? -0.14 : 0 }); form(u, K([[18, 13.5], [18.5, 10], [30, 8], [41.5, 10], [42, 13.5], [30, 11.8]]), f, { rund: 3, lys: 0.1, tekst: x => x % 2 ? -0.12 : 0 }); },
  baand: (u, f) => { form(u, K([[19, 13], [19.4, 9.5], [30, 6.4], [40.6, 9.5], [41, 13], [30, 10]]), f, { rund: 3, tekst: (x, y) => (x * 3 + y) % 8 < 2 ? 0.16 : 0 }); form(u, [P([[20, 9], [13.5, 5], [15, 11]]), P([[20, 12], [14, 15], [19, 15.5]])], f, { rund: 2 }); },
  skaut: (u, f) => { form(u, K([[18.5, 18], [18, 11], [22, 5], [30, 2.6], [38, 5], [42, 11], [41.5, 18], [38, 12], [30, 9.4], [22, 12]]), f, { rund: 5, tekst: (x, y) => x % 5 === 0 && y % 4 === 0 ? -0.4 : 0 }); },
  topplue: (u, f, g = T.hvit) => { form(u, K([[18.5, 12], [20, 7], [26, 4.6], [34, 4.6], [40, 7], [41.5, 12], [30, 10]]), f, { rund: 6, tekst: (x, y) => x % 3 === 0 ? -0.14 : 0 }); form(u, E(30, 4.2, 4, 3.4), g, { rund: 3, tekst: krus }); form(u, K([[17.8, 14], [18.2, 9.8], [30, 7.8], [41.8, 9.8], [42.2, 14], [30, 12]]), g, { rund: 3, tekst: x => x % 2 ? -0.12 : 0 }); },
  pelslue: (u, f) => { form(u, K([[19, 11], [20.5, 4], [27, 1.4], [33, 1.4], [39.5, 4], [41, 11], [30, 9]]), f, { rund: 6 }); [[[18.6, 11, 2.8], [18, 18, 3], [19, 24, 2.2]]].forEach(q => [q, speilet(q)].forEach(p => form(u, S(p), T.graatre, { rund: 3, lys: 0.1, tekst: krus }))); form(u, K([[17.6, 13.4], [18.4, 8.4], [30, 6.4], [41.6, 8.4], [42.4, 13.4], [30, 11.8]]), T.graatre, { rund: 3, lys: 0.12, tekst: krus }); },
  hjelm: (u, f) => { form(u, K([[18.6, 11.6], [20, 4.6], [26, 1.4], [34, 1.4], [40, 4.6], [41.4, 11.6], [30, 10]]), f, { rund: 7, prikk: 0.1 }); u.strek([[30, 2], [30, 8]], f[2]); form(u, K([[16.4, 13.4], [18, 10.4], [30, 8.8], [42, 10.4], [43.6, 13.4], [30, 11.6]]), f, { rund: 3, lys: 0.08 }); form(u, E(30, 7, 3.4, 3), F.jern, { rund: 2 }); u.mal(E(30, 7, 2.2, 1.9), F.messing[6]); u.p(29, 6, W); },
  sydvest: (u, f) => { form(u, K([[19, 11], [20.6, 4.4], [27, 1.6], [33, 1.6], [39.4, 4.4], [41, 11], [30, 9.4]]), f, { rund: 6, tekst: x => (x - 30) % 7 === 0 ? -0.2 : 0 }); form(u, K([[13, 19], [16, 12], [22, 9.6], [30, 8.8], [38, 9.6], [44, 12], [47, 19], [42, 15.6], [36, 12.8], [30, 12], [24, 12.8], [18, 15.6]]), f, { rund: 4, lys: 0.04 }); },
  kokk: (u) => { form(u, [E(23, 4.6, 5, 4.4), E(30, 3.6, 6, 3.8), E(37, 4.6, 5, 4.4)], F.hvit, { rund: 5, tekst: (x, y) => x % 4 === 0 && y > 4 ? -0.12 : 0 }); form(u, K([[19.4, 12.4], [19.8, 7.6], [30, 6], [40.2, 7.6], [40.6, 12.4], [30, 10.4]]), F.hvit, { rund: 3 }); },
  filt: (u, f, g = T.laer) => { form(u, K([[12, 13], [19, 10], [30, 9], [41, 10], [48, 13], [41, 14.6], [30, 13.4], [19, 14.6]]), f, { rund: 4 }); form(u, K([[19.6, 11], [21, 3.6], [27, 1.6], [30, 3], [33, 1.6], [39, 3.6], [40.4, 11], [30, 10]]), f, { rund: 6 }); for (let x = 20; x < 41; x++) { const y = Math.round(9.4 - (1 - ((x - 30) / 10) ** 2) * 0.8); u.p(x, y, g[3]); u.p(x, y - 1, g[4]); } form(u, S([[38.6, 8, 1.6], [42, 3.4, 1.4], [43, 0.6, 0.6]]), F.rod, { rund: 2 }); },
  vakt: (u, f, g = T.rod) => { form(u, K([[18.6, 14], [19.4, 7], [26, 3.6], [34, 3.6], [40.6, 7], [41.4, 14], [38, 11.6], [30, 10.2], [22, 11.6]]), F.jern, { rund: 7, prikk: 0.1 }); form(u, K([[18, 13.6], [19, 9.8], [30, 8], [41, 9.8], [42, 13.6], [30, 11.6]]), F.messing, { rund: 3 }); form(u, S([[29, 4, 1.8], [33, 2.8, 2], [38.5, 3.4, 1.8], [43, 7, 1]]), g, { rund: 2 }); },
  briller: (u) => { form(u, K([[19, 12], [19.4, 8.6], [30, 6], [40.6, 8.6], [41, 12], [30, 9.4]]), T.laer, { rund: 2 }); [25.5, 34.5].forEach(x => { u.mal(E(x, 9, 4, 3.4), INK); u.mal(E(x, 9, 3.2, 2.6), F.messing[4]); u.mal(E(x, 9, 2.2, 1.8), F.vann[4]); u.p(x - 1, 8, W); }); },
};

// ---------------------------------------------------------------- ansikt. dx 1 gjør at alle ser litt mot høyre
// del: 'hode', 'skjegg' eller 'munn' når lagene tegnes hver for seg i deler.js, ellers alt
function ansikt(u, o, st, del) {
  const h = F[o.hud], r = HAAR[o.harf], k = o.kvinne, barn = o.barn, mork = bland(h[1], INK, 0.35), dx = 1, svart = '#1b1222', iris = o.iris || '#5a3a22', lys = bland(iris, '#ffffff', 0.35), alt = !del, bryn = bland(o.gammel || o.harf === 'hvit' ? r[2] : r[1], svart, o.gammel ? 0 : 0.25);
  if (alt || del === 'hode') {
  hud(u, [E(20.2, 20, 1.9, 2.7), E(39.8, 20, 1.9, 2.7)], h, { rund: 2 });
  hud(u, K(barn ? [[20.6, 18], [22, 10], [30, 6.5], [38, 10], [39.4, 18], [38, 25], [33.5, 29], [30, 29.6], [26.5, 29], [22, 25]] : k ? [[20.8, 17], [22, 10], [30, 6.5], [38, 10], [39.2, 17], [38, 23.5], [33.6, 28.6], [30, 30], [26.4, 28.6], [22, 23.5]] : [[20.6, 17], [22, 10], [30, 6.5], [38, 10], [39.4, 17], [38.8, 24], [35, 29], [30, 30.6], [25, 29], [21.2, 24]]), h, { rund: 8, lys: 0.12 });
  // øyne: ytterst til innerst for venstre øye, speilet for høyre
  const L = st.lukk, rad = L ? ['.....', '.....', 'k...k', '.kkk.'] : barn ? ['.kkk.', 'kDDDk', '.Dii.', '.wlw.'] : k ? ['kkkk.', 'kDDDk', '.wDiw', '.wilw'] : ['kkkk.', '.wDDw', '.wilw'], ey = barn ? 18 : k ? 17 : 18;
  const linser = { k: svart, D: bland(iris, svart, 0.6), i: iris, l: lys, w: '#eee4e2' };
  [[22, 1], [37, -1]].forEach(([x, v], n) => { rad.forEach((s, j) => [...s].forEach((t, i) => { if (t !== '.') u.p(x + dx + v * i, ey + j, linser[t]); })); if (!L) { u.p((n ? 34 : 24) + dx, ey + 1, W); if (k && !barn && !o.gammel) u.p(x + dx - v, ey, svart); } });
  // bryn, nese, kinn og munn
  if (barn) { u.strek([[24, 15], [26, 15]], bryn); u.strek([[35, 15], [37, 15]], bryn); }
  else if (k) { u.strek([[23, 15], [25, 14], [27, 14]], bryn); u.strek([[34, 14], [36, 14], [38, 15]], bryn); }
  else { u.strek([[23, 16], [27, 16]], bryn); u.strek([[24, 15], [26, 15]], bryn); u.strek([[34, 16], [38, 16]], bryn); u.strek([[35, 15], [37, 15]], bryn); }
  if (barn) u.flate(30, 23, 2, 1, h[2]); else { u.p(31, 21, h[6]); u.p(32, 22, h[2]); u.p(32, 23, h[2]); u.p(31, 23, mork); if (!k) { u.p(30, 23, h[2]); u.p(32, 21, h[2]); } }
  const kinn = bland(h[4], '#f0506a', k || barn ? 0.36 : 0.18); u.flate(22 + (k ? 1 : 0), 22, 3, 1, kinn); u.flate(36, 22, 3, 1, kinn);
  if (o.fregner) [[25, 22], [27, 21], [26, 23], [34, 21], [36, 21], [35, 23]].forEach(([x, y]) => u.p(x, y, h[2]));
  if (o.gammel) { u.strek([[23, 22], [25, 22]], h[2]); u.strek([[36, 22], [38, 22]], h[2]); u.strek([[27, 24], [26, 26]], h[2]); u.strek([[35, 24], [36, 26]], h[2]); u.strek([[28, 11], [33, 11]], h[3]); }
  }
  if (alt || del === 'skjegg') {
  if (o.skjegg === 'bart') form(u, K([[23.6, 25.6], [26, 22.8], [31, 23.4], [36, 22.8], [38.4, 25.6], [34, 25], [31, 24.8], [28, 25]]), r, { rund: 2, tekst: lokk });
  if (o.skjegg === 'fipp') { form(u, K([[27.6, 28], [31, 27.6], [34.4, 28], [33.4, 32], [31, 34.4], [28.6, 32]]), r, { rund: 3, tekst: lokk }); u.strek([[27, 24], [30, 23]], r[2]); u.strek([[32, 23], [35, 24]], r[2]); }
  if (o.skjegg === 'stubb') { const m = u.maske(K([[21.5, 22], [25, 25], [30, 24.5], [36, 25], [38.8, 22], [38, 26], [34.6, 29.4], [30, 30.6], [25.4, 29.4], [22, 26]])); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const i = (y * u.b + x) * 4, f = '#' + [0, 1, 2].map(e => u.d[i + e].toString(16).padStart(2, '0')).join(''); u.p(x, y, bland(f, r[1], (x + y) % 2 ? 0.42 : 0.28)); } }
  if (o.skjegg === 'kort') form(u, K([[20.6, 18], [23, 23.4], [27, 23.6], [31, 23], [35, 23.6], [38, 23.4], [39.6, 18], [39, 26], [35.4, 31], [30, 32.4], [24.8, 31], [21, 26]]), r, { rund: 4, tekst: lokk });
  if (o.skjegg === 'stort') form(u, K([[20, 17], [23, 23], [27, 23.6], [31, 22.8], [35, 23.6], [38, 23], [40, 17], [41, 27], [38, 34], [33, 39], [30, 40.5], [26, 39], [22, 34], [19, 27]]), r, { rund: 6, tekst: lokk });
  }
  if (alt || del === 'munn') {
  const skj = o.skjegg && o.skjegg !== 'stubb', lep = k ? bland(o.leppe || '#c8404e', h[3], 0.25) : bland(h[2], '#8a2f35', 0.4), my = 26;
  if (st.snakk) { u.flate(28, my - 1, 6, 1, '#4c1420'); u.flate(28, my, 6, 1, W); u.flate(28, my + 1, 6, 1, '#7a2230'); u.flate(29, my + 2, 4, 1, k ? lep : '#d8605c'); u.p(27, my - 1, mork); u.p(34, my - 1, mork); }
  else if (barn) { u.p(28, my - 1, mork); u.strek([[29, my], [32, my]], mork); u.p(33, my - 1, mork); }
  else if (o.tenner) { u.p(27, my - 1, mork); u.p(34, my - 1, mork); u.flate(28, my - 1, 6, 1, W); u.flate(29, my, 4, 1, k ? lep : skj ? '#8a3a38' : mork); u.p(28, my, mork); u.p(33, my, mork); }
  else if (k) { u.p(28, my - 1, mork); u.p(33, my - 1, mork); u.flate(29, my - 1, 4, 1, bland(lep, mork, 0.45)); u.flate(29, my, 4, 1, lep); u.p(30, my, bland(lep, '#ffffff', 0.4)); }
  else { u.p(27, my - 1, skj ? '#7a3030' : mork); u.strek([[28, my], [32, my]], skj ? '#7a3030' : mork); u.p(33, my, mork); u.p(34, my - 1, skj ? '#7a3030' : mork); if (!skj) u.flate(29, my + 2, 3, 1, h[3]); }
  }
  if (o.brille && alt) [25, 36].forEach(x => { for (let a = 0; a < 40; a++) u.p(x - 0.5 + dx * 0.5 + Math.cos(a / 40 * 6.283) * 4.2, 19.5 + Math.sin(a / 40 * 6.283) * 3.8, o.brille); u.strek([[30, 18], [31, 18]], o.brille); });
}

// ---------------------------------------------------------------- klær
const RUTE = (x, y) => ((x >> 2) % 2 ? -0.13 : 0) + ((y >> 2) % 2 ? -0.13 : 0), STRIKK = (x, y) => (x + (y % 2)) % 3 === 0 ? -0.13 : 0, STRIPE = (x, y) => (y >> 1) % 3 === 0 ? 0.3 : 0, FOLD = (x, y) => Math.sin(x * 0.9 + y * 0.12) > 0.72 ? -0.12 : 0, MONSTER = { rute: RUTE, strikk: STRIKK, stripe: STRIPE };
const hals = (u, o) => hud(u, S([[30, 26, o.kvinne || o.barn ? 2.6 : 3.8], [30, 35, o.kvinne || o.barn ? 2.9 : 4.4]]), F[o.hud], { lys: -0.2 });
// o.maal gir en annen kroppsform: halve bredder av skuldre, bryst (eller mage), liv og hofter, r er tykkelsen på armene, w på beina og d hvor langt de står fra midten. Uten maal er alt som før
function kropp(u, o) { const M_ = o.maal, topp = M_ && [[M_.skuldre, o.kvinne ? 36 : 36.5], [M_.skuldre * 0.52, 33.4]], nede = M_ && (o.kvinne ? [[M_.bryst, 41], [M_.liv, 45.5], o.skjort ? [M_.liv + 0.4, 47.5] : [M_.hofter, 52]] : [[M_.bryst, 43], [M_.liv, 48], [M_.hofter, 52]]); const k = o.kvinne, t = T[o.topp], tekst = MONSTER[o.monster] || FOLD, b = k ? 1 : o.bred || 1;
  const X = x => 30 + (x - 30) * b, form_ = M_ ? K([...topp.map(([v, y]) => [30 - v, y]), ...[...topp].reverse().map(([v, y]) => [30 + v, y]), ...nede.map(([v, y]) => [30 + v, y]), ...[...nede].reverse().map(([v, y]) => [30 - v, y])]) : k ? K([[22.6, 36], [26, 33.4], [34, 33.4], [37.4, 36], [37.2, 41], [35, 45.5], ...(o.skjort ? [[35.4, 47.5], [24.6, 47.5]] : [[36.8, 52], [23.2, 52]]), [25, 45.5], [22.8, 41]]) : K([[20, 36.5], [25, 33.4], [35, 33.4], [40, 36.5], [39, 43], [37, 52], [23, 52], [21, 43]].map(([x, y]) => [X(x), y]));
  const m = form(u, form_, t, { rund: 7, tekst }), i = k ? 25 : 23, B = { bare: m, rund: 4 }, L = T[o.lag || 'lin'];
  if (o.krage === 'v') { u.mal(P([[27, 32], [33, 32], [30, 37]]), F[o.hud][3], m); u.strek([[27, 33], [30, 37]], t[6], m); u.strek([[33, 33], [30, 37]], t[1], m); }
  if (o.krage === 'skjorte') { form(u, [P([[25, 32], [30, 34], [27, 38]]), P([[35, 32], [30, 34], [33, 38]])], t, { rund: 2, lys: 0.16 }); u.strek([[30, 37], [30, 51]], t[1], m); [40, 44, 48].forEach(y => u.p(31, y, t[6])); }
  if (o.plagg === 'vest') { [[[14, 32], [26, 32], [28, 40], [28, 53], [14, 53]], [[46, 32], [34, 32], [32, 40], [32, 53], [46, 53]]].forEach(q => form(u, P(q), L, { ...B, tekst: FOLD })); [42, 46].forEach(y => u.p(33, y, F.messing[6])); }
  if (o.plagg === 'jakke') { [[[14, 32], [27, 32], [28, 38], [27, 53], [14, 53]], [[46, 32], [33, 32], [32, 38], [33, 53], [46, 53]]].forEach(q => form(u, P(q), L, B)); u.flate(34, 41, 3, 1, L[6]); u.flate(23, 47, 3, 1, L[1]); u.flate(35, 47, 3, 1, L[1]); }
  if (o.plagg === 'overall') { form(u, P([[i + 1.5, 40], [60 - i - 1.5, 40], ...(M_ ? [[30 + M_.hofter + 3, 46], [30 + M_.hofter + 3, 53], [27 - M_.hofter, 53], [27 - M_.hofter, 46]] : [[39, 53], [21, 53]])]), L, { ...B, tekst: FOLD }); [[i + 2, 40, i, 33], [57 - i, 40, 59 - i, 33]].forEach(([a, c, d, e]) => { u.strek([[a, c], [d, e]], L[3], m); u.strek([[a + 1, c], [d + 1, e]], L[2], m); u.flate(a, 40, 2, 2, F.messing[6]); }); u.flate(28, 43, 5, 1, L[5]); u.flate(28, 44, 5, 3, L[3]); }
  if (o.plagg === 'seler') [i + 2, 57 - i].forEach(x => { u.strek([[x, 33], [x, 52]], L[3], m); u.strek([[x + 1, 33], [x + 1, 52]], L[1], m); });
  if (o.plagg === 'forkle') { form(u, P([[i + 2, 39], [58 - i, 39], [60 - i, 53], [i, 53]]), L, B); u.strek([[i + 2, 39], [i, 33]], L[2], m); u.strek([[58 - i, 39], [60 - i, 33]], L[2], m); }
  if (o.plagg === 'spenner') [25, 34].forEach(x => { u.flate(x, 36, 2, 3, F.jern[5]); u.p(x, 36, W); u.strek([[x + 1, 39], [x + 1, 44]], F.messing[4], m); });
  if (o.belte) { for (let x = 14; x < 47; x++) { [0, 1].forEach(j => { const y = (k ? 45 : 50) + j; if (m[y * u.b + x]) u.p(x, y, T[o.belte][3 - j * 2]); }); } u.flate(29, k ? 45 : 50, 3, 2, F.messing[5]); }
}
function arm(u, o, q, foran) { const t = T[o.plagg === 'jakke' ? o.lag : o.topp], h = F[o.hud], r = (o.maal ? o.maal.r : o.barn ? 2.4 : o.kvinne ? 2.5 : 3.4 * (o.bred ? 1.12 : 1)) + (o.tykk ? 0.7 : 0), [a, b, c] = q, tekst = MONSTER[o.monster] || undefined, haand = o.barn ? 2.1 : o.kvinne ? 2.3 : 2.9;
  if (o.kort) { hud(u, S([[...a, r * 0.8], [...b, r * 0.8], [...c, r * 0.66]]), h, { rund: 3 }); form(u, S([[...a, r + 0.3], [a[0] + (b[0] - a[0]) * 0.65, a[1] + (b[1] - a[1]) * 0.65, r + 0.2]]), t, { rund: 3, tekst }); } else form(u, S([[...a, r], [...b, r * 0.92], [...c, r * 0.8]]), t, { rund: r, tekst });
  const v = Math.hypot(c[0] - b[0], c[1] - b[1]) || 1; hud(u, E(c[0] + (c[0] - b[0]) / v * 1.6, c[1] + (c[1] - b[1]) / v * 1.8, haand), o.vott ? F[o.vott] : h, { rund: 3 }); }

// ---------------------------------------------------------------- bein og stillinger
const sko = (u, x, y, f, v, liten) => { const s = liten ? 0.8 : 1; form(u, K([[x - 2.8 * s, y - 5.5 * s], [x + 2.8 * s, y - 5.5 * s], [x + 3 * s, y - 2.6], [x + (3 + 2.4 * Math.max(0, v)) * s, y - 1], [x + (3 + 2.4 * Math.max(0, v)) * s, y + 0.8], [x - (3 + 2.4 * Math.max(0, -v)) * s, y + 0.8], [x - (3 + 2.4 * Math.max(0, -v)) * s, y - 1], [x - 3 * s, y - 2.6]]), f, { rund: 3 }); };
function beina(u, o, st) { const b = T[o.bukse || 'bark'], s = T[o.sko || 'laer'], w = o.maal ? o.maal.w : o.barn ? 3 : o.kvinne ? 3.2 : 3.9, H = o.barn ? 45 : 50, G = o.barn ? 57 : 70, d = o.maal ? o.maal.d : o.barn ? 3.4 : o.kvinne ? 3.8 : 4.6 * (o.bred ? 1.15 : 1), sk = o.skjort ? T[o.skjort] : null, langt = o.barn ? 52 : o.langt ? 66 : 61;
  // [hofte, kne, fot] for hvert bein. Den som går, løfter ett bein om gangen
  const p = st.gang === 1 ? [[30 - d, 33 - d, G - 4, 1], [30 + d, 28 + d, G, 1]] : st.gang === 2 ? [[30 + d, 34 + d, G - 4, 1], [30 - d, 28 - d, G, 1]] : [[30 - d, 29.4 - d, G, -1], [30 + d, 30.6 + d, G, 1]];
  p.forEach(([x, X, y, v]) => { form(u, S([[x, H, w], [(x + X) / 2 + (y < G ? 2.4 : 0), (H + y) / 2 - (y < G ? 1 : 0), w * 0.92], [X, y - 5, w * 0.78]]), sk && !o.bukse ? T.lin : o.kne ? F[o.hud] : b, { rund: 4 }); if (o.kne) form(u, S([[x, H, w], [x + (X - x) * 0.4 + (y < G ? 1.6 : 0), H + (y - H) * 0.42, w * 1.02]]), b, { rund: 4 }); sko(u, X, y, s, v, o.barn); });
  if (sk) { const g = st.gang ? (st.gang === 1 ? -1.4 : 1.4) : 0, y0 = o.barn ? 40 : 45, v = o.maal ? o.maal.liv : 5, bb = o.maal ? o.maal.skjort - (o.langt ? 0.5 : 0) : o.barn ? 8.5 : o.langt ? 10 : 10.5; form(u, K([[30 - v, y0], [30 + v, y0], [30 + bb - 2.4, (y0 + langt) / 2], [30 + bb + g, langt - 1], [30 + g, langt + 1], [30 - bb + g, langt - 1], [30 - bb + 2.4, (y0 + langt) / 2]]), sk, { rund: 7, tekst: (x, y) => (MONSTER[o.skjortm] ? MONSTER[o.skjortm](x, y) : 0) + (y > y0 + 5 && Math.sin((x - 30) * 0.95 * 20 / (y - y0 + 12)) > 0.55 ? -0.16 : 0) });
    for (let x = 0; x < 60; x++) for (let y = langt - 3; y < langt - 1; y++) if (o.bord && u.a(x, y) && Math.abs(x - 30 - g) < bb - 0.5) u.p(x, y, (x + y) % 3 ? T[o.bord][4] : T[o.bord][6]);
    if (o.plagg === 'forkle') form(u, P([[25.5, y0 + 2], [34.5, y0 + 2], [36.5 + g, langt - 6], [23.5 + g, langt - 6]]), T[o.lag], { rund: 4 }); }
  else if (o.plagg === 'forkle') form(u, P([[24, 48], [36, 48], [37, 60], [23, 60]]), T[o.lag], { rund: 4, tekst: FOLD });
  else if (o.frakk) form(u, K([[23, 48], [37, 48], [40, 60], [30, 61.5], [20, 60]]), T[o.plagg === 'jakke' ? o.lag : o.topp], { rund: 7, tekst: (x, y) => Math.abs(x - 30) < 0.8 ? -0.4 : FOLD(x, y) }); }
function lar(u, o) { const f = T[o.skjort || o.bukse || 'bark'], s = T[o.sko || 'laer'], G = o.barn ? 57 : 70, w = o.maal ? o.maal.w + 0.4 : o.barn ? 3 : o.kvinne ? 3.6 : 4.2, d = o.barn ? 7 : 9;
  if (o.skjort) form(u, K([[24, G - 11], [36, G - 11], [42, G - 5], [41, G - 1], [30, G], [19, G - 1], [18, G - 5]]), f, { rund: 6, tekst: (x, y) => Math.sin((x - 30) * 0.8) > 0.6 ? -0.13 : 0 }); else form(u, E(30, G - 6, d - 1, 4), f, { rund: 4, lys: -0.1 });
  [-1, 1].forEach(v => { if (!o.skjort) form(u, S([[30 + v * 4, G - 6.5, w], [30 + v * d, G - 5, w]]), f, { rund: 4 }); form(u, E(30 + v * (d + (o.skjort ? -2 : 1.5)), G - 2, o.barn ? 2.8 : 3.4, 3), s, { rund: 3 }); }); }
const ARMER = { ned: { v: [[22.5, 37], [20, 43], [20.5, 48.5]] }, hofte: { v: [[22.5, 37], [16.5, 42.5], [21.5, 47]] }, lomme: { v: [[22.5, 37], [18.5, 43.5], [22, 49]] } };
// Tegner en figur i én stilling. st: { lukk, snakk, gang: 1/2, arm: 'frem'/'opp', sitt }. haand er der spillet setter redskapet
function tegn(o, st = {}) {
  const barn = o.barn, H = barn ? 60 : 76, o_ = bein({ b: 76, h: H }), b_ = bein(o_), r = HAAR[o.harf], q = barn ? 1 : o.kvinne ? 0 : o.bred ? 3.4 : 2, [fx, fy] = o.haand || [51, 43], [ox, oy] = o.opp || [47, 24], dyh = barn ? 1 : 0;
  // barn har samme hode, men kortere og smalere kropp uten voksne former
  if (BAK[o.bak]) BAK[o.bak](o_, r);
  if (o.kappe) form(o_, K([[22, 34], [38, 34], [42, 46], [43, 60], [30, 62], [17, 60], [18, 46]]), T[o.kappe], { rund: 7, lys: -0.1, tekst: FOLD });
  const sving = st.gang === 1 ? 2.5 : st.gang === 2 ? -2.5 : 0, s = ([x, y], v, g = 0) => [v < 0 ? x - q : 60 - x + q, y + dyh + g];
  const A = barn ? [[24, 34], [21, 38], [20.5, 42]] : ARMER[o.armer || 'ned'].v, B = barn ? A : ARMER[o.armer2 || 'ned'].v, gaar = (q_, v, g) => q_.map((p, i) => { const [x, y] = s(p, v); return [x + g * i * 0.5, y - Math.abs(g) * i * 0.2]; });
  hals(o_, o); if (barn) { const t = T[o.topp], m = form(o_, K([[24, 33], [30, 31.6], [36, 33], [36.4, 40], [36, 46], [24, 46], [23.6, 40]]), t, { rund: 6, tekst: MONSTER[o.monster] }); if (o.plagg === 'overall') { const L = T[o.lag]; form(o_, P([[25, 37], [35, 37], [38, 47], [22, 47]]), L, { bare: m, rund: 4 }); [25, 34].forEach(x => { o_.strek([[x, 37], [x, 32]], L[3], m); o_.p(x, 37, F.messing[6]); }); } }
  else kropp(o_, o);
  const vis = st.arm ? null : gaar(B, 1, -sving), venstre = st.skvett ? speilet([[37.5, 37], [46, 34], [46, 25]]) : gaar(A, -1, sving);
  arm(o_, o, venstre); if (vis) arm(o_, o, vis);
  ansikt(o_, o, st); (FORAN[o.har] || (() => 0))(o_, r, o);
  if (o.hatt) { HATT[o.hatt](o_, T[o.hattf || 'rod']); }
  if (o.hijab) { const f = T[o.hijab]; form(o_, K([[21.5, 17], [23, 11.5], [30, 9], [37, 11.5], [38.5, 17], [37.5, 24], [30, 30.6], [38, 33], [43, 26], [43, 14], [38, 6], [30, 3], [22, 6], [17, 14], [17, 26], [22, 33], [30, 30.6], [22.5, 24]]), f, { rund: 4, tekst: lokk }); form(o_, K([[20, 29], [25, 28.6], [30, 31], [35, 28.6], [40, 29], [40, 36], [34, 40], [27, 42], [21, 36]]), f, { rund: 5, tekst: (x, y) => Math.sin(x * 0.7 + y * 1.1) > 0.6 ? -0.16 : 0 }); o_.p(37, 32, F.messing[6]); o_.p(38, 32, F.messing[4]); }
  if (o.skjerf) { const f = T[o.skjerf], t = (x) => (x >> 2) % 2 ? -0.16 : 0; form(o_, S([[23, 32.4, 2.2], [30, 34.6, 2.6], [37, 32.4, 2.2]]), f, { rund: 3, tekst: t }); form(o_, S([[34, 35, 2.2], [35, 40, 2.2], [34, 45, 2]]), f, { rund: 3, tekst: (x, y) => (y >> 2) % 2 ? -0.16 : 0 }); }
  if (o.sjal) form(o_, K([[20.5, 37], [24, 32], [30, 34.4], [36, 32], [39.5, 37], [36, 40], [30, 44], [24, 40]]), T[o.sjal], { rund: 4, tekst: tvinn });
  if (o.pels) form(o_, K([[19, 36], [24, 31.6], [30, 34], [36, 31.6], [41, 36], [37, 39], [30, 37.4], [23, 39]]), T.graatre, { rund: 3, lys: 0.12, tekst: krus });
  if (o.blomst) rosett(o_, 21, 11, T[o.blomst]);
  if (o.orering) { [20, 40].forEach(x => { o_.p(x, 23, F.messing[6]); o_.p(x, 24, F.messing[4]); }); }
  if (o.fugl) { form(o_, K([[7, 28], [12, 25], [17, 27], [17, 32], [11, 33], [3, 31]]), F.bla, { rund: 4, lys: 0.05 }); form(o_, E(16, 25.5, 3.3, 3.1), F.bla, { rund: 3, lys: 0.12 }); form(o_, E(15, 30, 2.4, 2), F.gul, { rund: 2 }); o_.p(17, 25, INK); o_.p(17, 24, W); o_.flate(19, 26, 2, 1, F.oransje[4]); }
  if (o.veske) { o_.strek([[24, 34], [37, 49]], T.laer[1]); o_.strek([[25, 34], [38, 49]], T.laer[4]); form(o_, P([[36, 47], [44, 47], [44, 54], [36, 54]]), T.laer, { rund: 3 }); o_.flate(39, 50, 2, 2, F.messing[5]); if (vis) arm(o_, o, vis); }
  if (o.kurv && !st.arm) { form(o_, P([[34, 48], [49, 48], [47, 57], [36, 57]]), F.tre, { rund: 3, tekst: (x, y) => (x + y) % 3 === 0 ? -0.2 : 0 }); [37, 41.5, 46].forEach((x, i) => form(o_, E(x, 47.4, 2.8), i % 2 ? F.gronn : F.rod, { rund: 3, lys: 0.05 })); hud(o_, E(40, 50, 2.3), F[o.hud], { rund: 3 }); }
  if (st.arm === 'frem') { const a = s(B[0], 1); arm(o_, o, barn ? [a, [41, 38], [45, 37]] : [a, [(a[0] + fx) / 2, (a[1] + fy) / 2 + 2.5], [fx - 1.6, fy + 0.4]]); }
  if (st.arm === 'opp') { const a = s(B[0], 1); arm(o_, o, barn ? [a, [41, 32], [43, 25]] : [a, [Math.max(a[0] + 4, ox - 1), 35], [ox, oy + 1.8]]); }
  // sett sammen: sitter figuren, ligger beina over kroppen
  const u = ny(o.b || 60, H, () => 0), dx = (o.fx || 30) - 30, ned = barn ? 7 : 11, F_ = bein(o_);
  if (st.sitt) { over(F_, o_, 0, ned); lar(b_, o); for (let y = H - (barn ? 2 : 5); y < H; y++) for (let x = 0; x < 76; x++) F_.blott(x, y); over(F_, b_); }
  else if (o.kappe || o.bak === 'langt') { beina(b_, o, st); const ny_ = bein(o_); over(ny_, o_); over(ny_, b_); const kr = bein(o_); over(kr, o_); for (let y = 52; y < H; y++) for (let x = 0; x < 76; x++) kr.blott(x, y); over(F_, ny_); over(F_, kr); }
  else { beina(b_, o, st); over(F_, b_); over(F_, o_); }
  // skjørt og frakk henger over hoftene, så livet går i ett med dem
  over(u, F_, dx, 0); omriss(u); return u;
}

// ---------------------------------------------------------------- folkene. haand og opp følger Skulder i Tegning.cpp
const VOKSNE = {
  ida: { kvinne: 1, hud: 'hudB', harf: 'svart', bak: 'knute', har: 'stramt', hatt: 'baand', hattf: 'gul', topp: 'rod', monster: 'rute', plagg: 'overall', lag: 'bla', bukse: 'bla', sko: 'svart', tenner: 1, iris: '#8a5a2c', armer: 'hofte', orering: 1, haand: [51, 40], opp: [47, 21] },
  ada: { kvinne: 1, gammel: 1, hud: 'hudC', harf: 'hvit', har: 'flette', baand: 'rod', hatt: 'straa', hattf: 'vin', topp: 'gul', krage: 'skjorte', frakk: 1, bukse: 'marine', sko: 'gront', iris: '#5a8aa0', haand: [47, 41], opp: [43, 22] },
  rosa: { kvinne: 1, hud: 'hudB', harf: 'svart', bak: 'krull', har: 'krull', blomst: 'rod', topp: 'gul', skjort: 'gul', plagg: 'forkle', lag: 'lin', sko: 'laer', tenner: 1, iris: '#6a3a1c', kurv: 1, bord: 'rod' },
  edda: { kvinne: 1, gammel: 1, hud: 'hudC', harf: 'hvit', bak: 'knute', har: 'skill', topp: 'lilla', skjort: 'lilla', langt: 1, sjal: 'rosa', bord: 'gul', sko: 'bark', iris: '#5a6a9a', brille: '#8a5a1c' },
  liv: { kvinne: 1, hud: 'hudA', harf: 'rod', bak: 'bolger', har: 'bolger', topp: 'gront', skjort: 'gront', krage: 'v', belte: 'laer', bord: 'lin', sko: 'laer', fregner: 1, iris: '#2f8a5a', armer: 'hofte' },
  una: { kvinne: 1, hud: 'hudB', harf: 'svart', har: 'fletter', baand: 'gul', hatt: 'skaut', hattf: 'hvit', topp: 'korall', kort: 1, bukse: 'marine', belte: 'laer', sko: 'laer', tenner: 1, iris: '#7a4a20', orering: 1 },
  mira: { kvinne: 1, hud: 'hudC', harf: 'brun', bak: 'bob', har: 'bob', hatt: 'briller', topp: 'oransje', plagg: 'vest', lag: 'laer', bukse: 'graatre', sko: 'bark', belte: 'svart', iris: '#c98a2a', armer: 'hofte', tenner: 1 },
  freya: { kvinne: 1, hud: 'hudA', harf: 'blond', har: 'flette', baand: 'bla', topp: 'bla', skjort: 'bla', langt: 1, plagg: 'spenner', belte: 'laer', bord: 'gul', sko: 'laer', iris: '#2f78b8' },
  noor: { kvinne: 1, hud: 'hudC', harf: 'svart', hijab: 'gront', topp: 'vin', skjort: 'vin', langt: 1, bord: 'messing', belte: 'messing', sko: 'bark', iris: '#5a3a1c', leppe: '#b83248' },
  signe: { kvinne: 1, hud: 'hudD', harf: 'kastanje', bak: 'langt', har: 'langt', topp: 'lin', krage: 'v', plagg: 'vest', lag: 'gronn', bukse: 'bark', belte: 'laer', sko: 'svart', iris: '#4a8a4a', fregner: 1 },
  yara: { kvinne: 1, hud: 'hudE', harf: 'svart', bak: 'langt', har: 'langt', blomst: 'korall', topp: 'lin', kort: 1, krage: 'v', skjort: 'korall', bord: 'gul', belte: 'gul', sko: 'laer', iris: '#5a3018', orering: 1, armer: 'hofte', leppe: '#c23a50' },
  astrid: { kvinne: 1, hud: 'hudD', harf: 'lys', bak: 'hale', har: 'sving', topp: 'marine', monster: 'strikk', skjerf: 'rod', bukse: 'laer', sko: 'svart', iris: '#4a7a9a', armer: 'hofte' },
  bo: { hud: 'hudA', harf: 'rod', har: 'krans', skjegg: 'stort', hatt: 'lue', hattf: 'gronn', bred: 1.18, topp: 'rod', monster: 'rute', plagg: 'seler', lag: 'laer', belte: 'bark', bukse: 'graatre', sko: 'bark', fugl: 1, iris: '#4a7a5a', b: 76, fx: 34, haand: [58, 39], opp: [54, 20] },
  ned: { hud: 'hudD', harf: 'brun', har: 'bustete', brille: '#1d1220', topp: 'lin', plagg: 'jakke', lag: 'gront', skjerf: 'gul', bukse: 'gront', sko: 'rod', iris: '#6a4a2a', fregner: 1, haand: [50, 41], opp: [46, 22] },
  tor: { hud: 'hudA', harf: 'svart', har: 'krans', skjegg: 'kort', bred: 1.12, topp: 'graatre', kort: 1, plagg: 'forkle', lag: 'laer', bukse: 'svart', sko: 'bark', iris: '#4a5a6a', armer: 'hofte' },
  finn: { hud: 'hudA', harf: 'blond', har: 'kort', hatt: 'straa', hattf: 'bla', topp: 'bla', monster: 'rute', krage: 'skjorte', bukse: 'laer', belte: 'svart', sko: 'bark', tenner: 1, iris: '#3f86c0', armer2: 'lomme' },
  sam: { hud: 'hudE', harf: 'svart', har: 'snau', topp: 'oransje', bukse: 'marine', belte: 'laer', sko: 'laer', veske: 1, tenner: 1, iris: '#5a3018' },
  jo: { hud: 'hudD', harf: 'brun', har: 'krans', skjegg: 'kort', hatt: 'lue', hattf: 'rod', topp: 'gronn', monster: 'strikk', bukse: 'bark', sko: 'svart', iris: '#5a7a3a', armer: 'lomme', armer2: 'lomme' },
  leo: { hud: 'hudA', harf: 'kastanje', har: 'bustete', topp: 'lin', krage: 'v', plagg: 'vest', lag: 'laer', bukse: 'marine', belte: 'svart', sko: 'laer', tenner: 1, iris: '#3f8a6a', armer: 'hofte' },
  erik: { hud: 'hudD', harf: 'blond', bak: 'halvlang', har: 'floke', skjegg: 'kort', bred: 1.1, topp: 'marine', pels: 1, frakk: 1, belte: 'laer', bukse: 'graatre', sko: 'bark', iris: '#3f86c0' },
  kai: { hud: 'hudA', harf: 'svart', har: 'topp', topp: 'hvit', plagg: 'jakke', lag: 'marine', bukse: 'svart', sko: 'rod', iris: '#3a2418', armer: 'lomme', armer2: 'lomme' },
  omar: { hud: 'hudC', harf: 'svart', har: 'kort', skjegg: 'kort', topp: 'vin', krage: 'skjorte', frakk: 1, belte: 'messing', bukse: 'svart', sko: 'laer', iris: '#5a3a1c' },
  nils: { hud: 'hudD', harf: 'rod', har: 'smaakrull', topp: 'sennep', monster: 'strikk', bukse: 'gront', sko: 'laer', fregner: 1, tenner: 1, iris: '#4a7ab0' },
  mateo: { hud: 'hudC', harf: 'brun', har: 'sving', skjegg: 'stubb', topp: 'lin', kort: 1, krage: 'v', skjerf: 'vin', bukse: 'laer', belte: 'svart', sko: 'bark', iris: '#7a5a2a', armer2: 'hofte' },
};
const B = o => ({ barn: 1, ...o });
// barn0, 2, 4 og 6 er jenter, 1, 3, 5 og 7 er gutter. Reglene i Familie regner med det
const BARNA = {
  barn0: B({ hud: 'hudB', harf: 'svart', bak: 'krull', har: 'krull', topp: 'gul', plagg: 'overall', lag: 'bla', bukse: 'bla', sko: 'rod', iris: '#6a3a1c' }),
  barn1: B({ hud: 'hudA', harf: 'blond', har: 'kort', topp: 'rod', monster: 'stripe', bukse: 'marine', sko: 'laer', iris: '#3f86c0' }),
  barn2: B({ hud: 'hudD', harf: 'rod', har: 'fletter', baand: 'gront', topp: 'gront', skjort: 'gront', bukse: 'bark', sko: 'laer', fregner: 1, iris: '#4a8a5a' }),
  barn3: B({ hud: 'hudE', harf: 'svart', har: 'snau', topp: 'oransje', monster: 'stripe', bukse: 'graatre', sko: 'bla', iris: '#4a2a18' }),
  barn4: B({ hud: 'hudC', harf: 'brun', bak: 'bob', har: 'bob', topp: 'lilla', monster: 'strikk', bukse: 'marine', sko: 'gul', iris: '#6a4420' }),
  barn5: B({ hud: 'hudC', harf: 'svart', har: 'bustete', topp: 'gronn', plagg: 'overall', lag: 'laer', bukse: 'laer', sko: 'bark', iris: '#3a2418' }),
  barn6: B({ hud: 'hudD', harf: 'lys', har: 'fletter', baand: 'rod', hatt: 'lue', hattf: 'bla', topp: 'sennep', monster: 'strikk', bukse: 'bark', sko: 'rod', iris: '#4a7a9a' }),
  barn7: B({ hud: 'hudA', harf: 'kastanje', har: 'smaakrull', topp: 'korall', monster: 'stripe', bukse: 'gront', sko: 'laer', iris: '#5a6a3a' }),
};
const FIGURER = { ...VOKSNE, ...BARNA };
const STILLING = { '': {}, _b: { lukk: 1 }, _m: { snakk: 1 }, _1: { gang: 1 }, _2: { gang: 2 }, _f: { arm: 'frem' }, _o: { arm: 'opp' }, _s: { sitt: 1 }, _t: { sitt: 1, lukk: 1 } };
const SKVETT = { arm: 'opp', snakk: 1, skvett: 1 };
module.exports = { HAAR, T, BAK, FORAN, HATT, ARMER, ansikt, hals, kropp, arm, beina, lar, omriss, rosett, over, krus, tvinn, lokk, FOLD, VOKSNE, BARNA, FIGURER, STILLING, SKVETT, tegn };
if (require.main === module) { // prøveark: node Verktoy/figurer.js <fil> [skala] [alle]
  const alle = process.argv[4], n = Object.keys(FIGURER), st = alle ? Object.values(STILLING) : [{}], c = alle ? new Bilde(st.length * 2 * 70, Math.ceil(n.length / 2) * 80) : new Bilde(8 * 72, 4 * 82); c.flate(0, 0, c.b, c.h, '#2f7d4c');
  n.forEach((k, i) => st.forEach((s, j) => { const u = tegn(FIGURER[k], s), fx = FIGURER[k].fx || 30; c.legg(u, alle ? (i % 2) * st.length * 70 + j * 70 + 34 - fx : (i % 8) * 72 + 36 - fx, (alle ? (i >> 1) * 80 : (i >> 3) * 82) + 78 - u.h); }));
  require('fs').writeFileSync(process.argv[2], c.skala(+process.argv[3] || 3).png());
}
