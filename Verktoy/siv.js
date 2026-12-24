// Siv i klynger. vannsiv0 til vannsiv5 står ute i grunt vann, landsiv0 til landsiv2 inne på land, og _v er utgaven med vinter
// Fotpunktet er der stilkene går ned i vannet. Under det ligger ringer og speiling, så de skal aldri stå over bredden. Bredden på klyngen er smal, middels og bred, to av hver
// strykskum0 til strykskum3 er skummet om en stein i elven, i fire bilder som går rundt. De er tegnet for vann som renner mot høyre, og spillet vrir dem dit elven renner
'use strict';
const { Bilde, rampe, stoy } = require('./kunst.js'), { rgb } = require('./tegn.js');
const GRONN = rampe('#123a34', '#2a6a3c', '#5c9a3c', '#a8cc58'), HALM = rampe('#4a3a34', '#8c6c44', '#c8a468', '#f0dca4'), KOLBE = rampe('#2c1820', '#6a3a28', '#a8683c', '#d8a064'), INK = '#101c2c';
const punkt = (u, x, y, f, a = 255) => { x = Math.round(x); y = Math.round(y); if (x < 0 || y < 0 || x >= u.b || y >= u.h) return; const k = (y * u.b + x) * 4, c = rgb(f); for (let e = 0; e < 3; e++) u.d[k + e] = c[e]; u.d[k + 3] = a; };
const VANNLINJE = 58, H = 74;
function klynge(b, antall, fro, vinter, land) {
  const u = new Bilde(b, H), R = vinter ? HALM : GRONN, straa = [];
  for (let i = 0; i < antall; i++) { // høyest på midten, og føttene i en ujevn flekk og ikke på rad
    const t = (i + 0.5 + (stoy(i, fro, 1) - 0.5) * 0.9) / antall, x = 7 + t * (b - 14), midt = 1 - Math.abs(t - 0.5 - (stoy(fro, 5) - 0.5) * 0.4) * 1.3;
    straa.push({ x, y: VANNLINJE + Math.round((stoy(i, fro, 2) - 0.5) * 9), l: 13 + 28 * midt * (0.55 + 0.6 * stoy(i, fro, 3)), h: (t - 0.5) * 7 + (stoy(i, fro, 4) - 0.5) * 8, kolbe: i % 3 === 1 && midt > 0.35 }); }
  straa.sort((p, q) => p.y - q.y);
  const sti = (s, f) => { for (let q = 0; q <= s.l; q++) { const v = q / s.l; f(s.x + s.h * v * v, s.y - q, v); } };
  straa.forEach(s => { sti(s, (x, y, v) => { const n = v < 0.6 ? 2 : 1; for (let i = 0; i < n; i++) punkt(u, x + i, y, R[Math.max(0, Math.min(6, Math.round(1.6 + v * 3.6 - i * 1.4 + stoy(Math.round(s.x), 9) * 0.9)))]); });
    if (s.kolbe) { const x = Math.round(s.x + s.h), y = Math.round(s.y - s.l); for (let j = 0; j < 9; j++) for (let i = -1; i < 2; i++) punkt(u, x + i, y + j - 5, KOLBE[Math.max(0, 4 - i * 2 - (j > 6 ? 1 : 0))]); punkt(u, x, y - 6, R[4]); punkt(u, x, y - 7, R[4]); if (vinter) [-1, 0, 1].forEach(i => punkt(u, x + i, y - 5, '#f4fbff')); }
    else { const bl = s.x + s.h * 0.35, by = s.y - s.l * 0.55, v = stoy(Math.round(s.x), fro) < 0.5 ? -1 : 1; for (let q = 0; q < 7; q++) punkt(u, bl + v * q, by - 3 + q * q * 0.13, R[4]); } }); // et blad som henger
  u.kontur(INK);
  // foten: konturen bort, og stilken løses opp mot vannet eller i gresset, hver på sin høyde
  const fot = new Int16Array(b).fill(-1); straa.forEach(s => { for (let i = -2; i < 4; i++) { const x = Math.round(s.x) + i; if (x >= 0 && x < b) fot[x] = Math.max(fot[x], s.y); } });
  for (let x = 0; x < b; x++) for (let y = VANNLINJE - 6; y < H; y++) if (y > fot[x]) punkt(u, x, y, INK, 0);
  if (land) { for (let i = 0; i < antall * 2; i++) { const x = 4 + stoy(i, fro, 11) * (b - 9), y = VANNLINJE - 2 + stoy(i, fro, 12) * 6, l = 3 + stoy(i, fro, 13) * 5; for (let q = 0; q < l; q++) punkt(u, x + (stoy(i, 14) - 0.5) * q, y - q, vinter ? '#e4f0f8' : R[q > l - 2 ? 4 : 2]); } return u; }
  straa.forEach((s, i) => { const x = Math.round(s.x), v = '#6ec4d8';
    punkt(u, x, s.y, v, 200); punkt(u, x + 1, s.y - 1, '#2c6e80'); // vannet står opp om stilken
    if (i % 2 === fro % 2) { const r = 3 + Math.round(stoy(i, fro, 6) * 2); for (let q = -r; q <= r; q++) if (Math.abs(q) > 1) punkt(u, x + q, s.y + (Math.abs(q) > r - 2 ? 0 : 1), '#a8e0e8', 150); }
    for (let q = 2; q < Math.min(13, s.l * 0.4); q++) if (q % 3) for (let k = 0; k < 2; k++) if (!u.a(x + k, s.y + q)) punkt(u, x + k - s.h * q * 0.02 + (q % 6 < 3 ? 0 : 1), s.y + q, vinter ? '#8c7c60' : '#1c5a50', 150 - q * 9); });
  return u;
}
const VANN = [[22, 5], [24, 6], [36, 10], [38, 9], [54, 16], [58, 15]], LAND = [[26, 6], [38, 10], [44, 13]];
function sivet(legg) { for (const v of [false, true]) { const e = v ? '_v' : ''; VANN.forEach(([b, n], i) => legg('vannsiv' + i + e, klynge(b, n, i + 3, v, false), b / 2, VANNLINJE)); LAND.forEach(([b, n], i) => legg('landsiv' + i + e, klynge(b, n, i + 20, v, true), b / 2, VANNLINJE + 2)); } }
function strykskum(nr) {
  const u = new Bilde(68, 44), klatt = (x, y, f, a) => { x = Math.round(x / 2) * 2; y = Math.round(y / 2) * 2; for (let j = 0; j < 2; j++) for (let i = 0; i < 2; i++) punkt(u, x + i, y + j, f, a); };
  for (let v = 100; v <= 260; v += 8) { const r = 11 + (stoy(v, nr, 21) < 0.4 ? 2 : 0), w = v * Math.PI / 180; klatt(20 + Math.cos(w) * r, 21 + Math.sin(w) * r * 0.8, stoy(v, nr, 22) < 0.65 ? '#eefaff' : '#a4e2ee', 235); } // vannet bryter mot steinen
  for (const s of [-1, 1]) for (let q = 0; q < 42; q += 2) if ((q - nr * 4 + 48) % 16 < 9 - q * 0.12) klatt(20 + q, 21 + s * (9 + q * 0.16 + (stoy(q >> 2, s, 23) - 0.5) * 2), q < 14 ? '#eefaff' : '#a4e2ee', 230 - q * 4); // og to striper som brer seg ut bak den
  for (let q = 10; q < 30; q += 2) if ((q - nr * 4 + 50) % 16 < 4) klatt(20 + q, 21 + (stoy(q, 24) - 0.5) * 8, '#7cc4dc', 180); return u;
}
function skummet(legg) { for (let i = 0; i < 4; i++) legg('strykskum' + i, strykskum(i), 20, 21); }
module.exports = { sivet, skummet };
if (require.main === module) { const c = new Bilde(420, 172); c.flate(0, 0, 420, 172, '#1f4d8c'); c.flate(290, 0, 130, 170, '#4f8a4c'); for (let i = 0; i < 4; i++) c.legg(strykskum(i), i * 72, 126); let x = 4, y = 4; sivet((n, u) => { if (n === 'vannsiv0_v') { x = 4; y = 88; } if (n.startsWith('landsiv0')) x = 294; c.legg(u, x, y); x += u.b + 3; }); require('fs').writeFileSync(process.argv[2], c.skala(4).png()); }
