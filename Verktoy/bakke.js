// Tegner bakken for hvert biom: Content/Bilder/bakke_<biom>.png, og bakke_<biom>_v.png om vinteren. 512 x 512 piksler, 16 ruter, og går i ett når de gjentas.
// Kjør: node Verktoy/bakke.js [mappe for oversiktsbilder]
'use strict';
const fs = require('fs'), path = require('path'), { Bilde, F, PI, bland, rampe, tone, stoy } = require('./kunst.js');
const UT = path.join(__dirname, '..', 'Content', 'Bilder'), N = 512, RUTER = 16, s = N / RUTER;

// støy som biter seg selv i halen: n felter bortover et bilde, og felt n er felt 0 igjen
const rest = (a, n) => ((a % n) + n) % n;
const ring = (x, y, fro, n) => { x *= n / RUTER; y *= n / RUTER; const a = Math.floor(x), b = Math.floor(y), f = t => t * t * (3 - 2 * t), i = f(x - a), j = f(y - b), q = (c, d) => stoy(rest(c, n), rest(d, n), fro); return (q(a, b) * (1 - i) + q(a + 1, b) * i) * (1 - j) + (q(a, b + 1) * (1 - i) + q(a + 1, b + 1) * i) * j; };
const fbm = (x, y, fro, n) => ring(x, y, fro, n) * 0.55 + ring(x, y, fro + 1, n * 2) * 0.3 + ring(x, y, fro + 2, n * 4) * 0.15;
// flekker som mose og kulper: små og jevnt spredt, så øyet ikke finner igjen mønsteret, og vridd, så kantene ikke blir rette
const flekk = (x, y, fro, n) => fbm(x + (fbm(x, y, fro + 21, 7) - 0.5) * 5, y + (fbm(x, y, fro + 24, 7) - 0.5) * 5, fro, n);
// de virvlende penselstrøkene fra bakke.png, 0 til 1
const virvel = (x, y, fro, n = 6, dra = 13) => { const vx = fbm(x, y, fro + 2, 5) * dra, vy = fbm(x, y, fro + 5, 5) * dra; return Math.sin((fbm(x + vx, y + vy, fro, n) * 3 + fbm(x, y, fro + 11, 2) * 3) * PI * 2) * 0.5 + 0.5; };
const trinn = (v, n = 4) => Math.floor(Math.min(0.999, v) * n) / n;
// sprekker mellom steinheller: avstand til nærmeste grense, og hvilken helle vi står på
const helle = (x, y, fro, n) => { x *= n / RUTER; y *= n / RUTER; const a = Math.floor(x), b = Math.floor(y); let d1 = 9, d2 = 9, id = 0; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) { const c = rest(a + i, n), e = rest(b + j, n), d = Math.hypot(a + i + 0.15 + stoy(c, e, fro) * 0.7 - x, b + j + 0.15 + stoy(c, e, fro + 1) * 0.7 - y); if (d < d1) { d2 = d1; d1 = d; id = stoy(c, e, fro + 2); } else if (d < d2) d2 = d; } return [d2 - d1, id]; };

const SKOG = rampe('#0f2c42', '#17544e', '#2f8450', '#74b84c', '#c0dc62'), ENG = rampe('#6e3c22', '#a4642a', '#d09a38', '#ecc452', '#fbeea0'), FJELL = rampe('#232a4a', '#44506e', '#6f7e94', '#a3b0b6', '#dfe8dc'), MYR = rampe('#140f33', '#2c215c', '#4c3884', '#7c5cac', '#bc98d4');
// hvert biom har sin egen farge, også i snøen, så man ser forskjell fra langt unna
const MOSE = rampe('#1c3440', '#2c5450', '#4a7c58', '#86a868'), SNO = rampe('#5a78b4', '#8fb0d8', '#c4daee', '#eaf4fa', '#ffffff'), SNOENG = rampe('#6c84b8', '#a4bcdc', '#dce6ee', '#f8f8f2', '#ffffff'), SNOMYR = rampe('#5c58a4', '#9890d0', '#cec4ea', '#ece8fa', '#ffffff'), IS = rampe('#1b3a6c', '#3a6c9c', '#7db0cc', '#c2e2ec', '#f4fcfc'), KULP = rampe('#10243c', '#1a4654', '#33707a', '#7fb4a8');
const prikk = (i, j, fro) => stoy(i >> 1, j >> 1, fro);

// Hvert biom gir en farge for piksel i, j, der x og y er i ruter. v er vinter: samme strøk, så bakken ikke hopper når snøen kommer
const BIOM = {
  skog: (i, j, x, y, v) => { const q = trinn(virvel(x, y, 1)), f = flekk(x, y, 30, 4) - 0.5;
    if (!v) return tone(SKOG, 0.4 + (q - 0.4) * 0.3 + f * 0.36 + (prikk(i, j, 2) > 0.93 ? 0.1 : 0), i, j, 0.25);
    const m = flekk(x, y, 34, 11); if (m > 0.665) return tone(MOSE, 0.36 + (q - 0.4) * 0.3 + prikk(i, j, 2) * 0.2, i, j, 0.25); if (m > 0.64) return tone(SNO, 0.3, i, j, 0.25); // mose stikker opp
    return tone(SNO, 0.62 + (q - 0.4) * 0.26 + f * 0.26 + (prikk(i, j, 2) > 0.95 ? 0.12 : 0), i, j, 0.25); },
  eng: (i, j, x, y, v) => { const q = trinn(virvel(x, y, 41, 4, 9), 3), f = flekk(x, y, 50, 4) - 0.5, straa = ring(x, y, 53, 128) * ring(x, y, 54, 32), b = stoy(i >> 2, j >> 2, 57), midt = (i & 3) < 2 && (j & 3) < 2;
    if (!v) { if (b > 0.9965 && midt) return ['#4a9a58', '#fff8ea', '#f58cb4'][Math.floor(stoy(i >> 2, j >> 2, 58) * 3)]; return tone(ENG, 0.42 + (q - 0.33) * 0.2 + f * 0.3 + (straa > 0.62 ? 0.12 : 0), i, j, 0.25); }
    if (b > 0.965 && (i & 3) === 1) return (j & 3) < 3 ? '#d09a38' : '#a4bcdc'; // visne strå gjennom snøen
    return tone(SNOENG, 0.64 + (q - 0.33) * 0.16 + f * 0.3, i, j, 0.25); },
  fjell: (i, j, x, y, v) => { const wx = x + fbm(x, y, 61, 8) * 1.6, wy = y + fbm(x, y, 64, 8) * 1.6, [d, id] = helle(wx, wy, 67, 7), q = trinn(virvel(x, y, 70, 5, 8), 3), f = flekk(x, y, 80, 4) - 0.5, kant = helle(wx + 0.09, wy + 0.12, 67, 7)[0], mose = flekk(x, y, 84, 10);
    const spr = d < 0.035 ? -0.3 : kant < 0.04 ? 0.16 : 0, L = 0.46 + (id - 0.5) * 0.2 + (q - 0.33) * 0.2 + f * 0.24 + spr;
    if (!v) return mose > 0.645 && spr >= 0 ? tone(MOSE, 0.5 + (q - 0.33) * 0.2 + (prikk(i, j, 5) > 0.9 ? 0.12 : 0), i, j, 0.25) : tone(FJELL, L + (prikk(i, j, 6) > 0.95 ? 0.1 : 0), i, j, 0.25);
    const bar = flekk(x, y, 87, 9); if (bar > 0.63 && spr >= 0) return tone(FJELL, L, i, j, 0.25); // vinden har blåst steinen bar
    if (d < 0.035) return bar > 0.54 ? tone(FJELL, L + 0.1, i, j, 0.25) : tone(SNO, 0.3, i, j, 0.25); return tone(SNO, 0.66 + (id - 0.4) * 0.2 + (q - 0.33) * 0.16 + f * 0.24 + Math.max(0, spr) * 0.8, i, j, 0.25); },
  myr: (i, j, x, y, v) => { const q = trinn(virvel(x, y, 91, 5, 8)), f = flekk(x, y, 100, 4) - 0.5, dyp = flekk(x, y, 104, 9) - 0.655;
    if (dyp > 0) { const st = Math.sin((y * 1.5 + fbm(x, y, 111, 8) * 4) * PI); return v ? tone(IS, 0.62 + (st > 0.8 ? 0.2 : 0) + f * 0.2, i, j, 0.25) : tone(KULP, 0.3 + (st > 0.86 ? 0.26 : 0) + (dyp < 0.012 ? 0.2 : 0), i, j, 0.25); }
    if (dyp > -0.022) return v ? tone(SNOMYR, 0.34, i, j, 0.25) : tone(MYR, 0.14, i, j, 0.25); // våt kant
    if (!v) return tone(MYR, 0.42 + (q - 0.4) * 0.3 + f * 0.34 + (prikk(i, j, 9) > 0.94 ? 0.14 : 0), i, j, 0.25);
    return flekk(x, y, 114, 12) > 0.655 ? tone(MYR, 0.46 + (q - 0.4) * 0.3 + prikk(i, j, 9) * 0.2, i, j, 0.25) : tone(SNOMYR, 0.56 + (q - 0.4) * 0.24 + f * 0.34, i, j, 0.25); },
  // åpent vann også om vinteren, med isflak: ingen kan gå på det, og det skal synes
  vann: (i, j, x, y, v) => { const st = Math.sin((y * 1.25 + fbm(x, y, 121, 8) * 5) * PI), f = flekk(x, y, 125, 5) - 0.5, L = 0.32 + f * 0.3 + (st > 0.86 ? 0.2 : st > 0.5 ? 0.06 : 0); if (!v) return tone(F.vann, L, i, j, 0.2);
    const wx = x + fbm(x, y, 131, 10), wy = y + fbm(x, y, 134, 10), [d, id] = helle(wx, wy, 137, 13); if (id > 0.8 && d > 0.16) return d < 0.22 ? IS[3] : tone(IS, 0.86 + f * 0.3, i, j, 0.25); return tone(F.vann, L - 0.1, i, j, 0.2); },
};

const sett = (u, i, j, c) => { const k = (j * u.b + i) * 4; u.d[k] = parseInt(c.slice(1, 3), 16); u.d[k + 1] = parseInt(c.slice(3, 5), 16); u.d[k + 2] = parseInt(c.slice(5, 7), 16); u.d[k + 3] = 255; };
const FLIS = {}; for (const [n, f] of Object.entries(BIOM)) for (const v of [0, 1]) { const u = new Bilde(N, N), navn = n + (v ? '_v' : ''); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) sett(u, i, j, f(i, j, i / s, j / s, v)); FLIS[navn] = u; fs.writeFileSync(path.join(UT, `bakke_${navn}.png`), u.png()); }
console.log(Object.keys(FLIS).length, 'bakkebilder');

// oversikt: hvert bilde gjentatt 3 x 3 (halv størrelse), og et kart med overganger mellom biomene
if (process.argv[2]) { const mappe = process.argv[2], navn = Object.keys(BIOM), M = 8, H = N / 2; fs.mkdirSync(mappe, { recursive: true });
  const o = new Bilde(5 * (3 * H + M) - M, 2 * (3 * H + M) - M); o.d.fill(255);
  navn.forEach((n, a) => [n, n + '_v'].forEach((m, b) => { const t = FLIS[m].d; for (let j = 0; j < 3 * H; j++) for (let i = 0; i < 3 * H; i++) { const x = i % H * 2, y = j % H * 2, k = ((b * (3 * H + M) + j) * o.b + a * (3 * H + M) + i) * 4; for (let e = 0; e < 3; e++) o.d[k + e] = (t[(y * N + x) * 4 + e] + t[(y * N + x + 1) * 4 + e] + t[((y + 1) * N + x) * 4 + e] + t[((y + 1) * N + x + 1) * 4 + e]) >> 2; } }));
  fs.writeFileSync(path.join(mappe, 'bakke-3x3.png'), o.png());
  // overgangen: grensen bølger, og de siste pikslene drysses. En elv med strand renner gjennom
  const b = 40 * s, h = 24 * s, k = new Bilde(b, h * 2 + M); k.d.fill(255);
  for (const v of [0, 1]) for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { const x = i / s, y = j / s, bol = (fbm(x, y, 201, 6) - 0.5) * 5 + (fbm(x, y, 205, 24) - 0.5) * 1.6, dr = (stoy(i >> 1, j >> 1, 209) - 0.5) * 0.7, e = Math.abs(x - 20 - Math.sin(y / 5) * 2 - (fbm(x, y, 211, 16) - 0.5) * 0.8), v_ = v ? '_v' : '';
    const n = x < 20 + Math.sin(y / 5) * 2 ? (y + bol * 0.8 + dr < 12 ? 'skog' : 'myr') : y - bol * 0.8 + dr < 12 ? 'fjell' : 'eng', J = v * (h + M) + j;
    if (e >= 2 && e < 2.35) { sett(k, i, J, v ? tone(SNO, 0.4, i, j) : tone(F.sti, 0.6 - (e - 2) * 0.7 + (stoy(i >> 1, j >> 1) - 0.5) * 0.24, i, j)); continue; } if (e > 1.94 && e < 2) { sett(k, i, J, v ? IS[5] : '#5fb3c4'); continue; }
    const t = FLIS[(e < 2 ? 'vann' : n) + v_].d, q = ((j % N) * N + i % N) * 4, w = (J * k.b + i) * 4; for (let c = 0; c < 3; c++) k.d[w + c] = t[q + c]; }
  fs.writeFileSync(path.join(mappe, 'bakke-overganger.png'), k.png()); }
