// Ville blomster, fra to til fire slag for hvert biom. Hvert bilde er en liten tue med stilker, blader og blomster, og fotpunktet er nederst på midten.
// De er bare pynt: spillet viser dem om våren og sommeren, noen få om høsten og ingen i snøen, så de har ingen vinterutgave.
// Ingen av dem ser ut som bær, åker eller planter folk kan sanke. Legg til et slag her og i Blomsten i Verden.cpp
'use strict';
const { Bilde, F, rampe, stoy, ny } = require('./kunst.js');
const BLAD = rampe('#143c34', '#2c6c3c', '#58a03c', '#a4cc54'), GRAA = rampe('#2c4448', '#58786c', '#94ac8c', '#ccd8b4'), MORK = rampe('#0c2c34', '#1c5448', '#388454', '#7cc074'), TORR = rampe('#5c4430', '#907040', '#c0a458', '#e8dc90');
const HVIT = rampe('#7484ac', '#b4c0dc', '#f0f4fc', '#ffffff'), ROD = rampe('#6c1430', '#b82834', '#ec5038', '#ffa468'), BLAA = rampe('#28347c', '#4460c4', '#7c9cf0', '#c8dcff'), LILLA = rampe('#442064', '#7c3ca4', '#b474d8', '#e8bcfc'), ROSA = rampe('#7c2458', '#c84884', '#f488ac', '#ffd0dc'), GUL = rampe('#94501c', '#d89024', '#fcd040', '#fff4a0'), ORANSJE = rampe('#80281c', '#cc5420', '#fc9038', '#ffd88c'), TURKIS = rampe('#145068', '#2494a4', '#60dcd4', '#d0fff0');
// en blomst i punktet x, y. f er rampen, m er midten
const HODER = {
  krage: (u, x, y, f, m) => { [[-2, 0], [2, 0], [0, -2], [0, 2], [-2, -1], [2, -1], [-1, -2], [1, -2], [-2, 1], [2, 1], [-1, 2], [1, 2]].forEach(([a, b]) => u.p(x + a, y + b, f[b > 0 ? 3 : 5])); [[-1, -1], [1, -1], [-1, 1], [1, 1]].forEach(([a, b]) => u.p(x + a, y + b, f[4])); u.flate(x - 1, y, 3, 1, m[4]); u.p(x, y - 1, m[5]); u.p(x, y + 1, m[2]); },
  skaal: (u, x, y, f, m) => { u.flate(x - 2, y - 2, 5, 3, f[4]); u.flate(x - 1, y + 1, 3, 1, f[2]); u.p(x - 2, y - 2, f[5]); u.p(x - 1, y - 3, f[5]); u.p(x + 2, y - 2, f[5]); u.p(x + 1, y - 3, f[4]); u.p(x - 2, y, f[3]); u.p(x + 2, y, f[2]); u.flate(x - 1, y - 1, 3, 1, f[2]); u.p(x, y - 1, m[1]); },
  stjerne: (u, x, y, f, m) => { [[0, -2], [-2, 0], [2, 0], [-1, 2], [1, 2]].forEach(([a, b]) => u.p(x + a, y + b, f[5])); [[0, -1], [-1, 0], [1, 0], [-1, 1], [1, 1]].forEach(([a, b]) => u.p(x + a, y + b, f[b > 0 ? 3 : 4])); u.p(x, y, m[5]); },
  pom: (u, x, y, f) => { for (let b = -2; b <= 2; b++) for (let a = -2; a <= 2; a++) if (a * a + b * b < 6) u.p(x + a, y + b, f[Math.max(1, Math.min(6, 4 - b + ((a * 3 + b * 5 + x) & 1) - (a > 1 ? 1 : 0)))]); },
  klokke: (u, x, y, f) => { for (const [a, b] of [[-2, 0], [2, 2], [-2, 5], [2, 7]]) { u.flate(x + a - 1, y + b, 3, 2, f[4]); u.p(x + a - 1, y + b + 2, f[5]); u.p(x + a + 1, y + b + 2, f[3]); u.p(x + a, y + b, f[5]); u.p(x + a + 1, y + b + 1, f[2]); } },
  spir: (u, x, y, f, m, l) => { for (let q = 0; q < l; q++) { const w = q < 2 ? 0 : q < l * 0.5 ? 1 : 2; for (let a = -w; a <= w; a++) if ((a + q) % 2 || !a) u.p(x + a, y + q, f[Math.max(1, Math.min(6, 5 - (a > 0 ? 2 : 0) - (q % 3 === 2 ? 1 : 0)))]); } },
  revebjelle: (u, x, y, f, m, l) => { for (let q = 0; q < l; q += 2) { const s = q % 4 ? -1 : 1, w = q < 3 ? 1 : 2; u.flate(x + (s > 0 ? 0 : -w), y + q, w + 1, 2, f[4]); u.p(x + s * w, y + q + 1, f[6]); u.p(x, y + q, f[2]); u.p(x - s, y + q + 1, f[3]); } },
  iris: (u, x, y, f, m) => { u.p(x, y - 3, f[5]); u.flate(x - 1, y - 2, 3, 2, f[4]); u.p(x - 3, y, f[4]); u.p(x + 3, y, f[3]); u.flate(x - 3, y + 1, 2, 2, f[5]); u.flate(x + 2, y + 1, 2, 2, f[3]); u.flate(x - 1, y, 3, 1, f[2]); u.p(x, y + 1, m[5]); u.p(x, y + 2, f[4]); },
};
// b, h: størrelse. n: stilker. l: korteste og lengste stilk. hode, f, m: se HODER. blad: gress, brede, rosett eller pute. spire: hvor langt et spir er
const tue = (fro, o) => ny(o.b || 34, o.h || 32, u => {
  const b = u.b, bunn = u.h - 2, G = o.g || BLAD, m = o.m || GUL, stilker = [];
  if (o.blad === 'pute') for (let y = 0; y < 9; y++) for (let x = 0; x < b; x++) { const a = (x - b / 2 + 0.5) / (b / 2 - 2), q = y / 8; if (a * a + (1 - q) * (1 - q) < 0.96 + stoy(x >> 1, y, fro) * 0.16 && y < 8) u.p(x, bunn - 8 + y, G[Math.max(1, Math.min(6, Math.round(4.4 - q * 3 + (stoy(x, y, fro) - 0.5) * 2.4)))]); }
  for (let i = 0; i < o.n; i++) { const t = (i + 0.5 + (stoy(i, fro, 1) - 0.5) * 0.8) / o.n; stilker.push({ x: Math.round(b / 2 + (t - 0.5) * (b - 18)), fy: bunn - Math.round(stoy(i, fro, 2) * 4), l: Math.round(o.l[0] + (o.l[1] - o.l[0]) * stoy(i, fro, 3)), h: (t - 0.5) * 9 + (stoy(i, fro, 4) - 0.5) * 3 }); }
  if (o.blad !== 'pute') for (let i = 0; i < o.n * 3; i++) { // bladene nederst
    const x = 6 + stoy(i, fro, 11) * (b - 12), l = (o.blad === 'gress' ? 8 : 5) + stoy(i, fro, 12) * 6, s = (x - b / 2) / b * 1.4 + (stoy(i, fro, 13) - 0.5) * 0.6; for (let q = 0; q < l; q++) { const v = q / l, px = x + s * q * (0.6 + v), py = bunn - q * (o.blad === 'gress' ? 1 : 0.72) + (o.blad === 'gress' ? 0 : v * v * 2), w = o.blad === 'gress' ? 1 : Math.round(3 * Math.sin(Math.PI * Math.min(1, v * 0.85 + 0.12))); u.flate(Math.round(px), Math.round(py), Math.max(1, w), 1, G[Math.max(1, Math.min(5, Math.round(1 + v * 3 + stoy(i, fro, 14))))]); } }
  stilker.sort((p, q) => p.fy - p.l - (q.fy - q.l)).forEach((s, i) => { let x = s.x, y = s.fy; for (let q = 0; q <= s.l; q++) { const v = q / s.l; x = Math.round(s.x + s.h * v * v); y = s.fy - q; u.p(x, y, G[v > 0.6 ? 3 : 2]); } if (s.l > 15 && o.blad === 'brede') for (let k = 4; k < s.l - (o.spire || 4) - 3; k += 4) { const d = (k / 4 + i) % 2 < 1 ? 1 : -1, px = Math.round(s.x + s.h * (k / s.l) ** 2); u.p(px + d, s.fy - k, G[3]); u.p(px + d * 2, s.fy - k - 1, G[4]); u.p(px + d * 3, s.fy - k - 1, G[3]); } HODER[o.hode](u, x, y, i % 3 === 2 && o.f2 ? o.f2 : o.f, m, o.spire || 0); });
});
const SLAG = {
  // skogen: revebjelle, skogstjerne og blåveis
  revebjelle: { n: 4, l: [20, 29], h: 38, hode: 'revebjelle', f: LILLA, spire: 14, blad: 'brede' }, skogstjerne: { n: 6, l: [5, 10], h: 22, hode: 'stjerne', f: HVIT, blad: 'brede' }, blaveis: { n: 7, l: [4, 9], h: 22, hode: 'stjerne', f: BLAA, m: HVIT, blad: 'brede', g: MORK },
  // enga: valmue, prestekrage og kornblomst
  valmue: { n: 5, l: [13, 21], hode: 'skaal', f: ROD, m: rampe('#0c0a1c', '#181428', '#2c2438', '#4c4058'), blad: 'gress' }, prestekrage: { n: 6, l: [10, 19], hode: 'krage', f: HVIT, blad: 'gress' }, kornblomst: { n: 6, l: [11, 20], hode: 'pom', f: BLAA, blad: 'gress' },
  // fjellet: fjellvalmue og fjellsmelle, som er en pute
  fjellvalmue: { n: 5, l: [8, 14], h: 24, hode: 'skaal', f: rampe('#8c7430', '#d0b448', '#f4e478', '#fffcd0'), blad: 'brede', g: GRAA }, fjellsmelle: { n: 9, l: [5, 9], h: 18, hode: 'stjerne', f: ROSA, blad: 'pute' },
  // myra: sverdlilje og kattehale
  sverdlilje: { n: 4, l: [18, 25], h: 36, hode: 'iris', f: GUL, m: ORANSJE, blad: 'gress' }, kattehale: { n: 5, l: [19, 27], h: 36, hode: 'spir', f: rampe('#641c5c', '#a83488', '#e468b4', '#ffb8dc'), spire: 13, blad: 'gress' },
  // løvskogen: liljekonvall og nøkleblom
  liljekonvall: { n: 4, l: [13, 17], h: 28, hode: 'klokke', f: HVIT, blad: 'brede' }, nokleblom: { n: 6, l: [9, 15], h: 26, hode: 'stjerne', f: GUL, m: ORANSJE, blad: 'brede' },
  // kysten: strandnellik og strandflatbelg
  strandnellik: { n: 7, l: [8, 14], h: 24, hode: 'pom', f: ROSA, blad: 'pute', g: GRAA }, strandvikke: { n: 6, l: [8, 15], h: 26, hode: 'spir', f: LILLA, spire: 6, blad: 'brede', g: GRAA },
  // snøvidda: reinrose og issoleie
  reinrose: { n: 7, l: [4, 9], h: 20, hode: 'krage', f: HVIT, blad: 'pute', g: GRAA }, issildre: { n: 8, l: [4, 7], h: 18, hode: 'stjerne', f: LILLA, m: ORANSJE, blad: 'pute', g: GRAA },
  // blomsterlunden: lavendel, pion og allium
  lavendel: { n: 8, l: [15, 23], hode: 'spir', f: LILLA, spire: 9, blad: 'gress', g: GRAA }, allium: { n: 4, l: [18, 26], h: 36, hode: 'pom', f: rampe('#542878', '#9450c0', '#cc90ec', '#f8dcff'), blad: 'gress' }, akeleie: { n: 5, l: [12, 20], hode: 'iris', f: ROSA, m: HVIT, blad: 'brede' },
  // kløften: solhatt og steinbrekke
  solhatt: { n: 5, l: [10, 18], h: 30, hode: 'krage', f: ORANSJE, m: ROD, blad: 'brede', g: TORR }, pensel: { n: 5, l: [10, 17], h: 28, hode: 'spir', f: ROD, spire: 7, blad: 'gress', g: TORR },
  // asken: geitrams er den første som kommer tilbake etter en brann
  geitrams: { n: 4, l: [20, 28], h: 38, hode: 'spir', f: ROSA, spire: 15, blad: 'brede', g: GRAA },
  // kjempeskogen: måneklokke og bregnestjerne
  maaneklokke: { n: 4, l: [16, 22], h: 34, hode: 'klokke', f: TURKIS, blad: 'brede', g: MORK }, skyggelilje: { n: 4, l: [13, 20], h: 32, hode: 'iris', f: LILLA, m: TURKIS, blad: 'brede', g: MORK },
  // regnskogen: orkidé og ildlilje
  orkide: { n: 5, l: [12, 21], h: 34, hode: 'iris', f: ROSA, m: GUL, blad: 'brede', g: MORK }, ildlilje: { n: 5, l: [10, 18], h: 30, hode: 'skaal', f: ORANSJE, m: ROD, blad: 'brede', g: MORK },
};
function blomster(legg) { Object.entries(SLAG).forEach(([navn, o], i) => { for (const v of [0, 1]) { const u = tue(i * 7 + v * 3 + 2, v ? { ...o, n: Math.max(3, Math.round(o.n * 0.65)), b: 26 } : o); legg(`v_${navn}${v}`, u, u.b / 2, u.h - 2); } }); }
module.exports = { blomster, SLAG };
if (require.main === module) { const c = new Bilde(420, 230); c.flate(0, 0, 420, 230, '#3f8c4a'); let x = 6, y = 4; blomster((n, u) => { if (x + u.b > 414) { x = 6; y += 42; } c.legg(u, x, y + 38 - u.h); x += u.b + 4; }); require('fs').writeFileSync(process.argv[2], c.skala(4).png()); }
