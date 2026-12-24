// Lageret i tre nivåer: skur av stokker og halm, trelager med loft og heis, og steinlager med port. Alle står på 3 x 2 ruter, så ingenting må flyttes når det bygges ut.
// Varene legges oppå av spillet, i åpningen: fra -33 til 33 bredt og fra 12 over fotpunktet, som på det første lageret. Åpningen er 74 bred på alle tre.
'use strict';
const { E, P, K, S, F, INK, rampe, tone, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, istapp, hauger, kopi } = require('./vinter.js'), { tak } = require('./husdeler.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), SKIFER = rampe('#141a3a', '#2f4272', '#5876a8', '#a8c4dc'), SPON = rampe('#24141c', '#5a3428', '#96603a', '#d8a060'), HALM = rampe('#4a2c18', '#8a6428', '#c8a040', '#f4dc88'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), KANT = '#0a0a1e', HULL = '#150d1c';
const B = 136, M = 68; // lerretet er like bredt for alle tre, og M er midten
const mur = (u, q, fro, lys = 0) => form(u, P(q), STEIN, { rund: 5, lys, tekst: (x, y) => { const r = Math.floor(y / 8), X = x + (r % 2) * 7, k = Math.floor(X / 14); return (y % 8 === 0 || X % 14 === 0 ? -0.34 : y % 8 === 1 ? 0.1 : 0) + (stoy(k, r, fro) - 0.5) * 0.2; } });
const halm = (u, m, fro) => { for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const lag = y + Math.round(mykstoy(x / 5, 1, fro) * 4), i = lag % 9; u.p(x, y, tone(HALM, 0.62 + (stoy(x, lag >> 3, fro) - 0.5) * 0.34 + (i === 8 ? -0.4 : i === 0 ? 0.14 : 0) - i * 0.015, x, y)); } };
const steiner = (u, fra, til, G, fro) => { for (let x = fra, i = 0; x <= til; x += 9.4, i++) form(u, E(x, G - 2 + (i % 2) * 1.5, 5.8, 4.4), STEIN, { rund: 4, lys: (stoy(i, fro) - 0.5) * 0.2 }); };

// 1: fire stolper, glisne bord bak og halm på taket
const G1 = 98, tak1 = [[25, 6], [111, 6], [126, 34], [10, 34]], skur = u => {
  u.flate(20, 30, 96, G1 - 34, HULL); for (let i = 0; i < 11; i++) planke(u, 22 + i * 8.6, 32 + (i * 5 % 3), 7, G1 - 40 - (i * 7 % 4), F.graatre, i + 2, { lys: -0.26 }); // sprekker mellom bordene
  planke(u, 20, 58, 96, 4, BARK, 3, { lys: -0.06 });
  form(u, P([[20, G1 - 12], [116, G1 - 12], [120, G1], [16, G1]]), F.jord, { rund: 3, lys: -0.02, tekst: (x, y) => (stoy(x, y, 3) - 0.5) * 0.3 + (y % 4 === 0 ? -0.12 : 0) });
  for (const [x, f] of [[17, 1], [112, 4]]) { form(u, S([[x + 4, G1 - 2, 3.8], [x + 3, 62, 3.4], [x + 4, 28, 3.2]]), F.bark, { rund: 4, lys: 0.08, tekst: (a, b) => Math.sin(b * 0.7 + f) > 0.8 ? -0.18 : 0 }); u.flate(x, 38, 8, 2, HALM[5]); u.flate(x, 40, 8, 1, HALM[2]); }
  [[[25, 48], [36, 36]], [[111, 48], [100, 36]]].forEach(q => form(u, S(q.map(p => [...p, 2])), BARK, { rund: 2, lys: 0.1 }));
  u.mal(P(tak1.map(([x, y]) => [x + (x < M ? -2 : 2), y + (y < 20 ? -2 : 2)])), INK); halm(u, u.maske(P(tak1)), 3); for (let x = 9; x < 127; x++) { const n = Math.round(stoy(x, 7) * 4); u.flate(x, 34, 1, n + 1, HALM[n > 2 ? 2 : 4]); } // ujevn kant
  form(u, S([[24, 6, 2.6], [112, 5, 2.6]]), F.bark, { rund: 3, lys: 0.1 }); [38, 68, 98].forEach(x => u.strek([[x - 3, 2], [x + 3, 10]], HALM[1]));
  form(u, [E(11, G1 - 4, 8, 6), E(8, G1 - 11, 5.4, 5)], HALM, { rund: 5, tekst: (x, y) => stoy(x, y >> 1, 5) > 0.7 ? -0.2 : 0 }); u.kontur(KANT); }; // et par halmdotter

// 2: tømmervegger, spontak, og et loft med heis og luke
const G2 = 138, tak2 = [[26, 24], [110, 24], [131, 66], [5, 66]], trelager = u => {
  u.flate(12, 62, 112, G2 - 64, HULL); for (let i = 0; i < 9; i++) planke(u, 31, 70 + i * 7, 74, 7, BARK, i + 3, { lys: -0.12 });
  for (const x of [11, 105]) for (let i = 0; i < 9; i++) form(u, S([[x + 4, 67 + i * 8, 4.2], [x + 16, 67 + i * 8, 4.2]]), F.tre, { rund: 4, lys: (stoy(i, x) - 0.5) * 0.12, tekst: (a, b) => stoy(a >> 2, b, i) > 0.82 ? -0.14 : 0 });
  for (const x of [28, 101]) planke(u, x, 64, 7, G2 - 67, F.tre, x, { lys: 0.1 }); planke(u, 24, 66, 88, 7, F.tre, 5, { lys: 0.14, spiker: 1 }); [[[35, 84], [45, 74]], [[101, 84], [91, 74]]].forEach(q => form(u, S(q.map(p => [...p, 2.2])), BARK, { rund: 2, lys: 0.14 }));
  planke(u, 27, G2 - 9, 82, 6, F.tre, 8, { lys: 0.06, spiker: 1 }); steiner(u, 13, 27, G2, 4); steiner(u, 110, 126, G2, 6); u.flate(27, G2 - 3, 82, 3, BARK[1]);
  u.mal(P(tak2.map(([x, y]) => [x + (x < M ? -2 : 2), y + (y < 40 ? -2 : 2)])), INK); tak(u, u.maske(P(tak2)), SPON, 5); planke(u, 22, 20, 92, 6, F.tre, 3, { lys: 0.12 }); u.flate(5, 65, 126, 1, BARK[4]); u.flate(5, 66, 126, 1, BARK[1]);
  // loftet: en kvist med luke, bjelke, tau og krok
  form(u, P([[52, 26], [84, 26], [84, 60], [52, 60]]), F.tre, { rund: 3, lys: 0.02, tekst: x => x % 6 === 0 ? -0.3 : x % 6 === 1 ? 0.1 : 0 }); u.flate(59, 34, 18, 24, INK); u.flate(60, 35, 16, 22, '#24141c'); planke(u, 60, 35, 6, 22, BARK, 4, { lys: 0.14 }); form(u, [E(71, 53, 4.6, 4)], HALM, { rund: 3 });
  u.mal(P([[68, 6], [92, 29], [44, 29]]), INK); tak(u, u.maske(P([[68, 8], [90, 28], [46, 28]])), SPON, 8); planke(u, 65, 22, 6, 9, F.tre, 2, { lys: 0.2 }); u.strek([[68, 30], [68, 40]], F.puss[4]); u.strek([[66, 41], [66, 43], [68, 44], [70, 42]], F.jern[5]);
  // et skilt med en tønne på
  u.strek([[116, 74], [116, 79]], F.jern[3]); form(u, P([[109, 79], [123, 79], [123, 93], [109, 93]]), F.puss, { rund: 3 }); form(u, E(116, 86, 4, 5), F.oransje, { rund: 3 }); u.flate(112, 84, 8, 1, F.jern[1]); u.flate(112, 88, 8, 1, F.jern[1]);
  // tønne og sekk ved veggen
  form(u, K([[9, G2 - 22], [21, G2 - 22], [23, G2 - 11], [21, G2], [9, G2], [7, G2 - 11]]), F.tre, { rund: 6, lys: 0.06, tekst: x => x % 4 === 0 ? -0.18 : 0 }); u.flate(8, G2 - 17, 14, 2, F.jern[3]); u.flate(8, G2 - 6, 14, 2, F.jern[3]); lov(u, [[24, 63, 9, 3.6], [100, 28, 8, 3.6]], EIK, 4); u.kontur(KANT); };

// 3: tykke murer med hjørnetårn, skifertak med to kvister, buet port med jernbeslåtte dører slått til side, lykter og et våpenskjold
const G3 = 166, tak3 = [[27, 30], [109, 30], [127, 78], [9, 78]], apning = [E(M, 104, 37, 20), P([[31, 104], [105, 104], [105, G3 - 4], [31, G3 - 4]])], steinlager = u => {
  mur(u, [[10, 74], [126, 74], [128, G3], [8, G3]], 5, 0.02); u.mal([E(M, 104, 41, 24), P([[27, 104], [109, 104], [109, G3], [27, G3]])], INK);
  for (let i = 0; i < 13; i++) { const a = Math.PI * (1 + (i + 0.5) / 13), c = [M + Math.cos(a) * 41, 105 + Math.sin(a) * 24]; form(u, E(c[0], c[1], 5, 4.4), STEIN, { rund: 3, lys: i === 6 ? 0.24 : 0.1 + (stoy(i, 3) - 0.5) * 0.14 }); }
  u.mal(apning, HULL); const inne = u.maske(apning); for (let y = 84; y < G3 - 4; y++) for (let x = 31; x < 106; x++) if (inne[y * B + x]) { const r = Math.floor(y / 9), X = x + (r % 2) * 8; u.p(x, y, tone(STEIN, 0.17 + (y % 9 === 0 || X % 16 === 0 ? -0.12 : 0) + (stoy(X >> 4, r, 9) - 0.5) * 0.08, x, y)); }
  form(u, P([[31, G3 - 11], [105, G3 - 11], [110, G3], [26, G3]]), STEIN, { rund: 3, lys: 0.1, tekst: (x, y) => (y === G3 - 6 ? -0.3 : (x + (y > G3 - 6 ? 9 : 0)) % 19 === 0 ? -0.26 : 0) }); // hellegulv og trinn
  // portdørene står åpne mot muren
  for (const [x, f] of [[13, 1], [108, 6]]) { u.flate(x - 1, 98, 17, G3 - 100, INK); for (let i = 0; i < 3; i++) planke(u, x + i * 5, 99, 5, G3 - 102, F.tre, i + f, { lys: 0.04 }); [108, 128, 148].forEach(y => { u.flate(x, y, 15, 3, F.jern[2]); u.flate(x, y, 15, 1, F.jern[5]); [2, 7, 12].forEach(a => u.p(x + a, y + 1, F.jern[6])); }); form(u, E(x < M ? x + 12 : x + 3, 138, 1.8, 2.4), F.messing, { rund: 2 }); }
  // tårn på hjørnene, med spisse tak
  for (const [x, f] of [[1, 3], [115, 8]]) { mur(u, [[x + 1, 50], [x + 19, 50], [x + 19, 98], [x + 1, 98]], f, 0.08); form(u, P([[x, 95], [x + 20, 95], [x + 15, 104], [x + 5, 104]]), STEIN, { rund: 3, lys: -0.06 }); planke(u, x, 84, 20, 4, STEIN, f, { lys: 0.16 }); }
  u.mal(P(tak3.map(([x, y]) => [x + (x < M ? -2 : 2), y + (y < 40 ? -2 : 2)])), INK); tak(u, u.maske(P(tak3)), SKIFER, 4); planke(u, 24, 26, 88, 6, STEIN, 3, { lys: 0.16 }); planke(u, 20, 76, 96, 5, F.tre, 6, { lys: 0.1 });
  for (const [x, f] of [[1, 2], [115, 7]]) { u.mal(P([[x + 10, 18], [x + 23, 53], [x - 3, 53]]), INK); tak(u, u.maske(P([[x + 10, 21], [x + 20.6, 52], [x - 0.6, 52]])), SKIFER, f); form(u, E(x + 10, 18, 2.4, 3), F.messing, { rund: 2 }); }
  for (const x of [36, 82]) { form(u, P([[x + 1, 50], [x + 17, 50], [x + 17, 70], [x + 1, 70]]), F.puss, { rund: 3, lys: -0.04 }); u.flate(x + 5, 54, 8, 13, INK); u.flate(x + 6, 55, 6, 11, '#ffc23c'); u.flate(x + 6, 55, 6, 3, '#fff0a0'); u.flate(x + 9, 55, 1, 11, INK); u.flate(x + 6, 60, 6, 1, INK); u.mal(P([[x + 9, 36], [x + 22, 53], [x - 4, 53]]), INK); tak(u, u.maske(P([[x + 9, 38.5], [x + 19.6, 52], [x - 1.6, 52]])), SKIFER, x); }
  // våpenskjoldet over porten: et kornbånd på blå bunn
  form(u, K([[58, 58], [78, 58], [77, 72], [68, 81], [59, 72]]), F.jern, { rund: 3, lys: 0.1 }); form(u, K([[60, 60], [76, 60], [75, 71], [68, 78], [61, 71]]), F.bla, { rund: 3, lys: 0.06 }); u.strek([[68, 63], [68, 74]], F.gul[5]); [64, 67, 70].forEach(y => { u.p(66, y, F.gul[5]); u.p(67, y + 1, F.gul[4]); u.p(70, y, F.gul[5]); u.p(69, y + 1, F.gul[4]); });
  // flagget på mønet
  u.flate(67, 4, 2, 23, F.tre[5]); form(u, K([[69, 5], [84, 7], [80, 11], [85, 15], [69, 15]]), F.rod, { rund: 3 }); form(u, E(68, 4, 2, 2), F.messing, { rund: 2 });
  steiner(u, 9, 27, G3, 2); steiner(u, 110, 129, G3, 5); lov(u, [[10, 101, 6, 5], [8, 112, 4, 6], [120, 76, 7, 3], [46, 31, 9, 3]], EIK, 6, { prikk: [5, F.rosa] }); u.kontur(KANT); };

const LAGER = { lager_1: [106, G1, skur], lager_2: [146, G2, trelager], lager_3: [172, G3, steinlager] };
// snøen ligger på takene og ved foten, og henger som istapper under kanten
const SNO = {
  lager_1: u => { sno(u, (x, y) => y >= 3 && y < 22 + mykstoy(x / 8, 1, 4) * 12 && P(tak1)(x, Math.max(y, 6)), { ut: 1, fro: 2 }); hauger(u, [[12, 99, 11, 5], [122, 100, 9, 4]], { ut: 1, fro: 3 }); [22, 41, 80, 104].forEach((x, i) => istapp(u, x, 37, 3 + i % 3)); },
  lager_2: u => { sno(u, (x, y) => (y >= 20 && y < 50 + mykstoy(x / 9, 2, 4) * 14 && P(tak2)(x, Math.max(y, 24)) && !(x > 48 && x < 88 && y > 28)) || (y < 21 + mykstoy(x / 5, 2, 6) * 6 && P([[68, 6], [92, 29], [44, 29]])(x, y)), { ut: 1, fro: 4 }); hauger(u, [[14, 139, 12, 5], [122, 140, 11, 4]], { ut: 1, fro: 5 }); [12, 33, 97, 122].forEach((x, i) => istapp(u, x, 67, 3 + i % 3 * 2)); },
  lager_3: u => { const vindu = x => (x > 32 && x < 58) || (x > 78 && x < 104); sno(u, (x, y) => (y >= 26 && y < 56 + mykstoy(x / 9, 3, 4) * 14 && P(tak3)(x, Math.max(y, 30)) && !(vindu(x) && y > 48) && !(x > 57 && x < 79 && y > 56)) || (y < 40 + mykstoy(x / 4, 3, 7) * 8 && (P([[11, 18], [24, 53], [-2, 53]])(x, y) || P([[125, 18], [138, 53], [112, 53]])(x, y))), { ut: 1, fro: 6 }); hauger(u, [[14, 167, 12, 5], [122, 168, 12, 4]], { ut: 1, fro: 7 }); [30, 52, 84, 106].forEach((x, i) => istapp(u, x, 81, 3 + i % 3)); },
};
const lager = legg => { for (const [n, [h, fot, f]] of Object.entries(LAGER)) { const u = ny(B, h, f), v = kopi(u); SNO[n](v); legg(n, u, M, fot); legg(n + '_v', v, M, fot); } };
module.exports = { lager };

if (require.main === module) { // prøveark: node Verktoy/lager.js <fil>
  const fs = require('fs'), { Bilde } = require('./tegn.js'), u = new Bilde(3 * 150, 2 * 190); u.flate(0, 0, u.b, u.h, '#2f6b3c'); u.flate(0, 190, u.b, 190, '#d4def0'); let i = 0; lager((n, b, fx, fy) => { const x = (i >> 1) * 150 + 75 - fx, y = (i % 2) * 190 + 180 - fy; for (let Y = 0; Y < b.h; Y++) for (let X = 0; X < b.b; X++) { const k = (Y * b.b + X) * 4; if (b.d[k + 3]) for (let e = 0; e < 4; e++) u.d[((y + Y) * u.b + x + X) * 4 + e] = b.d[k + e]; } i++; });
  fs.writeFileSync(process.argv[2], JSON.stringify({ b: u.b, h: u.h })); fs.writeFileSync(process.argv[2] + '.raw', Buffer.from(u.d)); }
