// Tegner skiltet på forsiden: Content/Bilder/forside.png. Med et bilde fra spillet bak lages også en skisse av hele forsiden.
// Kjør: node Verktoy/forside.js [bilde fra spillet.png] [skisse ut.png]
'use strict';
const fs = require('fs'), path = require('path');
const { Bilde, E, P, S, F, INK, tone, bland, stoy, ny, form, planke, lov, tilfeldig } = require('./kunst.js'), { skriv, tekstbredde } = require('./tegn.js');

// skriften i spillet, gjort tre ganger så stor med runde hjørner (Scale3x), så bokstavene er de samme som ellers
const stor = (ord, k = 3) => {
  const b = tekstbredde(ord) + 2, u = new Bilde(b, 14); skriv(u, ord, 1, 1, '#ffffff'); const a = (x, y) => u.a(x, y) > 0, ut = new Uint8Array(b * k * 14 * k);
  for (let y = 0; y < 14; y++) for (let x = 0; x < b; x++) { const m = a(x, y), o = a(x, y - 1), n = a(x, y + 1), v = a(x - 1, y), h = a(x + 1, y);
    for (let j = 0; j < k; j++) for (let i = 0; i < k; i++) { let q = m; const V = i === 0, H = i === k - 1, O = j === 0, N = j === k - 1;
      if (o !== n && v !== h) { if (O && V && o === v) q = o; if (O && H && o === h) q = o; if (N && V && n === v) q = n; if (N && H && n === h) q = n; }
      ut[(y * k + j) * b * k + x * k + i] = q; } }
  return { b: b * k, h: 14 * k, d: ut };
};
const maske = (s, X, Y, fet = 1) => (x, y) => { for (let i = 0; i <= fet; i++) { const a = Math.floor(x - X - i), b = Math.floor(y - Y); if (a >= 0 && b >= 0 && a < s.b && b < s.h && s.d[b * s.b + a]) return true; } return false; };

const SB = 292, SH = 128;
const skilt = ny(SB, SH, u => {
  // to tau, tre planker med ujevne ender, og løv i hjørnene
  for (const x of [58, 234]) for (let y = 0; y < 22; y++) { u.p(x - 1, y, INK); u.p(x + 3, y, INK); for (let i = 0; i < 3; i++) u.p(x + i, y, (y + i) % 4 < 2 ? F.messing[4] : F.messing[2]); }
  const pl = [[10, 18, 272, 30], [16, 49, 262, 30], [8, 80, 270, 22]];
  pl.forEach(([x, y, b, h], n) => { u.flate(x - 2, y - 1, b + 4, h + 2, INK); u.flate(x - 1, y - 2, b + 2, h + 4, INK); planke(u, x, y, b, h, F.tre, 11 + n * 5, { lys: -0.12 }); for (const e of [0, 1]) for (let j = 0; j < h; j++) if (stoy(j >> 1, n, e + 3) > 0.62) { const X = e ? x + b - 1 : x; u.p(X, y + j, INK); }
    for (const [a, c] of [[x + 7, y + 6], [x + b - 9, y + 6]]) { form(u, E(a, c, 2.6), F.jern, { rund: 2 }); } });
  const ord = (t, y, ramp, just) => { const s = stor(t), x = Math.round(SB / 2 - s.b / 2 + (just || 0)), m = maske(s, x, y); for (let j = 0; j < SH; j++) for (let i = 0; i < SB; i++) for (const [a, b] of [[0, 3], [1, 3], [-1, 2], [2, 2]]) if (m(i - a, j - b) && u.a(i, j)) { u.p(i, j, F.tre[0]); break; } form(u, m, ramp, { rund: 3, lys: 0.1, kant: INK }); return [x, s]; };
  ord('Clockwork', 14, F.messing); ord('Acres', 46, F.kal);
  // tannhjulet ved siden av Acres
  const hjul = (x, y, r, n, ramp) => { const t = [E(x, y, r)]; for (let i = 0; i < n; i++) { const a = i / n * Math.PI * 2; t.push(S([[x + Math.cos(a) * r * 0.7, y + Math.sin(a) * r * 0.7, 2.4], [x + Math.cos(a) * (r + 3.4), y + Math.sin(a) * (r + 3.4), 2.1]])); } form(u, t, ramp, { rund: 4 }); u.mal(E(x, y, r * 0.42), INK); u.mal(E(x, y + 0.6, r * 0.42 - 1.2), F.tre[1]); };
  hjul(232, 64, 11, 9, F.messing); hjul(253, 72, 7, 7, F.kobber); 
  hjul(56, 66, 8.5, 8, F.kobber);
  skriv(u, 'A town in a very big forest', SB / 2, 84, F.puss[6], { just: 0.5, skygge: F.tre[0] });
  lov(u, [[12, 22, 12, 9], [24, 16, 11, 7], [8, 34, 8, 8]], F.lov, 3); lov(u, [[278, 94, 12, 9], [264, 101, 13, 7], [284, 82, 7, 8]], F.lov, 5, { prikk: [7, F.rosa] }); lov(u, [[276, 20, 10, 6], [266, 16, 8, 5]], F.host, 7); lov(u, [[14, 99, 10, 6], [26, 103, 9, 5]], F.host, 9);
});
fs.writeFileSync(path.join(__dirname, '..', 'Content', 'Bilder', 'forside.png'), skilt.png());

// ------------------------------------------------ skissen, 960 x 540 doblet
if (process.argv[2]) {
  const zlib = require('zlib'); const lesPng = fil => { const d = fs.readFileSync(fil); let i = 8, b, h, k, z = []; while (i < d.length) { const n = d.readUInt32BE(i), t = d.toString('latin1', i + 4, i + 8), q = d.subarray(i + 8, i + 8 + n); if (t === 'IHDR') { b = q.readUInt32BE(0); h = q.readUInt32BE(4); k = q[9] === 6 ? 4 : 3; } if (t === 'IDAT') z.push(q); i += n + 12; }
    const r = zlib.inflateSync(Buffer.concat(z)), l = b * k, ut = Buffer.alloc(l * h); for (let y = 0; y < h; y++) for (let x = 0, t = r[y * (l + 1)]; x < l; x++) { const a = x >= k ? ut[y * l + x - k] : 0, o = y ? ut[(y - 1) * l + x] : 0, e = x >= k && y ? ut[(y - 1) * l + x - k] : 0; let v = 0; if (t === 1) v = a; else if (t === 2) v = o; else if (t === 3) v = (a + o) >> 1; else if (t === 4) { const p = a + o - e, A = Math.abs(p - a), O = Math.abs(p - o), C = Math.abs(p - e); v = A <= O && A <= C ? a : O <= C ? o : e; } ut[y * l + x] = (r[y * (l + 1) + 1 + x] + v) & 255; } return { b, h, k, d: ut }; };
  const g = lesPng(process.argv[2]), u = new Bilde(1920, 1080), X0 = 500, Y0 = 135, Bb = 1100, Q = 1.42;
  for (let y = 0; y < 1080; y++) for (let x = 0; x < 1920; x++) { let sx = Math.floor((x - 520) / Q + X0), sy = Math.floor(y / Q + Y0); sx = Math.max(130, Math.min(1870, sx)); const i = (sy * g.b + sx) * g.k, m = 0.45 + 0.5 * Math.min(1, Math.max(0, (x - 350) / 700)), j = (y * 1920 + x) * 4; for (let e = 0; e < 3; e++) u.d[j + e] = Math.round(g.d[i + e] * m + [10, 16, 40][e] * (1 - m)); u.d[j + 3] = 255; }
  const c = new Bilde(960, 540); c.legg(skilt, 40, 8);
  const plate = (x, y, b, h, f) => { c.flate(x + 1, y, b - 2, h, f); c.flate(x, y + 1, b, h - 2, f); };
  const knapp = (t, y, o = {}) => { plate(86, y + 3, 200, 34, '#0c1226'); plate(86, y, 200, 34, o.gull ? '#ffc83d' : '#2b3d68'); skriv(c, t, 186, y + (o.under ? 5 : 11), o.gull ? '#22264a' : '#ffffff', { just: 0.5 }); if (o.under) skriv(c, o.under, 186, y + 18, '#6d4632', { just: 0.5 }); };
  knapp('Continue', 150, { gull: 1, under: 'Mossford, day 4, 5 people' }); ['New game', 'Load game', 'Settings', 'Quit'].forEach((t, i) => knapp(t, 194 + i * 42));
  skriv(c, 'Saved today 20:14', 948, 522, '#8f9cc4', { just: 1 }); u.legg(c, 0, 0, { skala: 2 }); fs.writeFileSync(process.argv[3], u.png());
}
