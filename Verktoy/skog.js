// Tegner alt i spillet på ett ark: Content/Bilder/ark.png med ark.txt (navn x y b h fotx foty), og bakken i bakke.png. Kjør: node Verktoy/skog.js
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const { Bilde, E, P, K, S, F, PI, INK, W, bland, rampe, tone, glass, stoy, mykstoy, ny, form, kontur, planke, lov, tilfeldig } = require('./kunst.js'), { FIGURER, STILLING, SKVETT, tegn } = require('./figurer.js'), { VEKST, siv } = require('./ting.js'), { vinter } = require('./vinter.js'), { hytter } = require('./hytter.js'), { biomtraer } = require('./biomtraer.js'), { husdeler, tak } = require('./husdeler.js'), { bygninger } = require('./bygninger.js'), { arbeidsdyr } = require('./arbeidsdyr.js'), { krig } = require('./krig.js'), { behov } = require('./behov.js'), { aarstider } = require('./aarstider.js'), { husdyr } = require('./husdyr.js');
const { natur } = require('./natur.js');
const { steder } = require('./steder.js');
const { sivet, skummet } = require('./siv.js'), { blomster } = require('./blomster.js'), { orken } = require('./orken.js'), { villvarer } = require('./villvarer.js'), { regnskog } = require('./regnskog.js'), { kilder } = require('./kilder.js'), { salt } = require('./salt.js');
const { slitasje } = require('./slitasje.js');
const { lager } = require('./lager.js');
const { husformer, brukte } = require('./husformer.js'), { lagerformer } = require('./lagerformer.js');
const { hyttetrinn } = require('./hyttetrinn.js');
const { farlig } = require('./farlig.js');
const pakking = require('./pakking.js');
const { mur } = require('./mur.js'), { veier } = require('./vei.js'), { aand } = require('./aand.js');
const { brygge } = require('./brygge.js'); // dekket ute i vannet, robåtene, handelsbåten og det som hører til
const { plassen } = require('./plassen.js'); // plassen rundt bålet i leir, landsby, by og storby
const { aker } = require('./aker.js');
const UT = path.join(__dirname, '..', 'Content', 'Bilder'), ark = [], legg = (navn, u, fx = u.b / 2, fy = u.h) => ark.push({ navn, u, fx, fy });
const fbm = (x, y, s) => mykstoy(x, y, s) * 0.55 + mykstoy(x * 2.1, y * 2.1, s + 1) * 0.3 + mykstoy(x * 4.3, y * 4.3, s + 2) * 0.15;
// dype, mettede farger: blågrønn skygge, varmt lys
const EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), GRAN = rampe('#0a1a36', '#0f3f50', '#1a705c', '#4fb878', '#c2f2a4'), GULL = rampe('#2d1a3c', '#8a4030', '#dc8a2c', '#fcd04a', '#fff6b4'), LILLA = rampe('#1c1444', '#54308a', '#b04cae', '#f58cb4', '#ffe2dc'), BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), LYSBARK = rampe('#2a2440', '#77708a', '#cfc8c4', '#fff8ea'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc');

// en løvklase: blad lagt som takstein nedenfra og opp, så de øverste ligger ytterst og fanger lyset
const klase = (r, b, h, fro, spiss) => ny(b + 10, h + 10, u => { const rnd = tilfeldig(fro), cx = u.b / 2, cy = u.h / 2, q = []; const m = new Bilde(u.b, u.h); m.mal(E(cx, cy + 1, b / 2 - 3, h / 2 - 3), r[0]); u.legg(m, 0, 0);
  for (let i = 0; i < b * h * 0.24; i++) { const a = rnd() * 2 * PI, d = Math.sqrt(rnd()), bul = 1 + 0.09 * Math.sin(a * 5 + fro); q.push([Math.cos(a) * d * bul, Math.sin(a) * d * bul, rnd()]); } q.sort((a, c) => c[1] - a[1]);
  q.forEach(([x, y, s]) => { const X = Math.round(cx + x * (b / 2 - 1)), Y = Math.round(cy + y * (h / 2 - 1)), z = Math.sqrt(Math.max(0, 1 - x * x - y * y)), L = 0.3 - x * 0.24 - y * 0.42 + z * 0.24 + (s - 0.5) * 0.2, t = k => r[Math.max(0, Math.min(6, Math.round((L + k) * 6)))], v = x < 0 ? -1 : 1;
    if (spiss) { u.p(X, Y + 2, t(-0.2)); u.p(X, Y + 1, t(-0.08)); u.p(X, Y, t(0.05)); u.p(X, Y - 1, t(0.14)); u.p(X + v, Y + 1, t(-0.14)); u.p(X + 1, Y, t(-0.05)); return; }
    u.flate(X - 1, Y + 2, 3, 1, t(-0.34)); u.flate(X - 2, Y + 1, 4, 1, t(-0.12)); u.flate(X - 2, Y, 5, 1, t(0)); u.flate(X - 1, Y - 1, 4, 1, t(0.06)); u.p(X, Y - 2, t(0.16)); u.p(X + 1, Y - 2, t(0.12)); u.p(X + 2 * v, Y + 1, t(-0.2)); });
  u.kontur(bland(r[0], '#060a1c', 0.45)); });
for (const [n, r] of [['eik', EIK], ['gull', GULL], ['lilla', LILLA]]) for (let i = 0; i < 3; i++) { const u = klase(r, 46 - i * 5, 36 - i * 3, i * 17 + n.length * 5 + 3); legg(n + i, u, u.b / 2, u.h / 2); }
// granskjørt: hengende bar i tre størrelser, og en topp
[64, 52, 40, 27].forEach((b, i) => { const h = 30 - i * 2; const u = ny(b + 8, h + 8, c => { const rnd = tilfeldig(40 + i), cx = c.b / 2, q = []; for (let k = 0; k < b * 11; k++) { const t = Math.sqrt(rnd()), x = (rnd() * 2 - 1); q.push([x, t]); } q.sort((a, d) => d[1] - a[1]); q.forEach(([x, t]) => { const X = Math.round(cx + x * t * b / 2), Y = Math.round(3 + t * (h - 6) + Math.abs(x) * 3 * t + (Math.sin(x * 9 + i) > 0.2 ? 2 : 0) * t), L = 0.76 - t * 0.5 - x * 0.22 + (rnd() - 0.5) * 0.24, f = k => GRAN[Math.max(0, Math.min(6, Math.round((L + k) * 6)))]; c.p(X, Y - 1, f(0.14)); c.p(X, Y, f(0.02)); c.p(X + (x > 0 ? 1 : -1), Y, f(0)); c.p(X, Y + 1, f(-0.12)); c.p(X + (x > 0 ? 1 : -1), Y + 2, f(-0.22)); c.p(X, Y + 2, f(-0.3)); }); c.kontur('#081428'); }); legg('gran' + i, u, u.b / 2, 6); });
const stamme = (n, r, bred, fro) => legg(n, ny(40, 66, u => { form(u, [S([[20, 58, 6.5 * bred], [19, 44, 5 * bred], [21, 24, 4 * bred], [20, 4, 2.6 * bred]]), S([[16, 57, 3 * bred], [8, 62, 1.4]]), S([[24, 57, 3 * bred], [33, 62, 1.4]]), S([[20, 58, 3], [19, 63, 1.6]]), S([[20, 32, 2.4], [32, 14, 1.5]]), S([[20, 38, 2.2], [8, 20, 1.4]])], r, { rund: 6, tekst: (x, y) => Math.sin(x * 1.5 + Math.sin(y * 0.24 + fro) * 2) > 0.45 ? -0.17 : stoy(x, y >> 1, fro) > 0.9 ? 0.15 : 0 }); if (n === 'bjork') for (let i = 0; i < 11; i++) u.flate(14 + stoy(i, 1) * 9, 6 + i * 5, 2 + stoy(i, 2) * 4, 1, r[0]); for (let i = 0; i < 26; i++) { const x = Math.round(12 + stoy(i, 1, fro) * 14), y = Math.round(44 + stoy(i, 2, fro) * 18); if (u.a(x, y) && n !== 'bjork') { u.p(x, y, EIK[4]); u.p(x, y + 1, EIK[2]); } } u.kontur('#0a0a1e'); }), 20, 61);
stamme('stamme', BARK, 1, 2); stamme('bjork', LYSBARK, 0.75, 4);
legg('stubbe', ny(30, 26, u => { form(u, [K([[6, 9], [24, 9], [25, 19], [28, 23], [15, 24], [2, 23], [5, 19]])], BARK, { rund: 6, tekst: x => Math.sin(x * 1.9) > 0.4 ? -0.18 : 0 }); form(u, E(15, 9, 9.4, 5), F.tre, { rund: 3, lys: 0.16, tekst: (x, y) => Math.floor(Math.hypot(x - 15, (y - 9) * 1.9)) % 3 === 0 ? -0.26 : 0 }); u.flate(20, 16, 4, 2, EIK[4]); u.flate(21, 15, 2, 1, EIK[5]); u.kontur('#0a0a1e'); }), 15, 22);
for (let i = 0; i < 3; i++) legg('berg' + i, ny(52, 50, u => { const v = k => (stoy(i, k, 5) - 0.5) * 7; form(u, P([[4, 40], [6 + v(1), 22], [16, 9 + v(2)], [28 + v(3), 5], [42, 14 + v(4)], [48, 34], [44, 44], [12, 46]]), STEIN, { rund: 12, tekst: (x, y) => (mykstoy(x / 6, y / 4, i) - 0.5) * 0.5 + (Math.abs((x * 0.7 + y + i * 9) % 23 - 11) < 0.8 ? -0.25 : 0) }); form(u, P([[2, 45], [6, 33], [16, 30], [24, 38], [22, 47]]), STEIN, { rund: 7, lys: 0.05 }); lov(u, [[20 + v(6), 11, 9, 3.4], [33, 13, 7, 3]], EIK, i + 3); [[34, 27], [29, 32], [38, 34], [14, 37]].forEach(([x, y]) => { u.flate(x, y, 3, 2, F.messing[4]); u.p(x, y, W); u.p(x + 2, y + 1, F.messing[1]); }); u.kontur('#0a0a1e'); }), 26, 44);
// småting på skogbunnen
for (let v = 0; v < 4; v++) legg('gress' + v, ny(30, 24, u => { for (let i = 0; i < 9 + v * 2; i++) { const x = 6 + stoy(i, v) * 18, l = 7 + stoy(i, v, 3) * 12, h = (stoy(i, v, 5) - 0.5) * 11; for (let j = 0; j < l; j++) { const t = j / l; u.p(x + h * t * t, 23 - j, EIK[Math.min(6, 1 + Math.round(t * 4 + stoy(i, 7)))]); if (t < 0.55) u.p(x + 1 + h * t * t, 23 - j, EIK[1 + Math.round(t * 3)]); } } }), 15, 23);
for (let v = 0; v < 2; v++) legg('bregne' + v, ny(42, 30, u => { for (let i = 0; i < 7; i++) { const a = -PI / 2 + (i - 3) * 0.42, l = 17 + stoy(i, v) * 4; for (let j = 0; j < l; j++) { const t = j / l, x = 21 + Math.cos(a) * j, y = 28 + Math.sin(a) * j + t * t * 10 * Math.abs(Math.cos(a)), w = (1 - t) * 4 * Math.min(1, t * 5); u.p(x, y, GRAN[2]); if (j % 2) for (let k = 1; k <= w; k++) { u.p(x + k * Math.sin(-a), y + k * 0.7, GRAN[Math.min(6, 2 + (t * 4 | 0))]); u.p(x - k * Math.sin(-a), y - k * 0.5, GRAN[Math.min(6, 3 + (t * 4 | 0))]); } } } }), 21, 28);
// sopper: x, y er midt under hatten, r halve bredden. Lilla ridderhatt, steinsopp, en klynge skjellsopp og fluesopp
const sopper = (navn, r, liste, stilk, prikk) => legg(navn, ny(30, 28, u => { for (const [x, y, b, bunn, hoy = 0.74] of liste) { form(u, S([[x, y, b * stilk], [x + (bunn % 2 ? 0.6 : -0.4), bunn - 1, b * stilk * 1.25]]), F.puss, { rund: 2, lys: 0.06 }); u.flate(Math.round(x - b * 0.6), Math.round(y + 1), Math.round(b * 1.2), 1, F.puss[1]); form(u, (p, q) => Math.hypot(p - x, (q - y) / (hoy * 1.3)) < b && q < y + 1.4, r, { rund: 5, lys: 0.04 });
  if (prikk && b > 3) for (const [p, q] of [[-0.55, -0.2], [-0.1, -0.68], [0.45, -0.34], [0.1, -0.12]]) u.flate(Math.round(x + p * b), Math.round(y + q * b), b > 5 ? 2 : 1, 1, W); else u.flate(Math.round(x - b * 0.5), Math.round(y - b * 0.42), b > 4 ? 2 : 1, 1, r[6]); } u.kontur('#0a0a1e'); }), 15, 23);
const BRUN = rampe('#2a1620', '#6a3a2c', '#a8683c', '#dca868'), HONNING = rampe('#4a2c20', '#a0642c', '#dca048', '#fbe0a0');
sopper('sopp0', LILLA, [[10, 12, 6, 22], [20, 16, 4.4, 23]], 0.3); sopper('sopp1', LILLA, [[7, 17, 3.4, 23], [21, 16, 4, 23], [14, 11, 5.4, 22]], 0.28);
sopper('sopp2', BRUN, [[13, 13, 7.2, 23, 0.66], [23, 19, 3.2, 24]], 0.42); sopper('sopp3', HONNING, [[8, 14, 3, 22, 0.9], [17, 11, 3.2, 22, 0.9], [22, 16, 2.8, 23, 0.9], [13, 17, 3.2, 24, 0.9], [18, 19, 2.6, 24, 0.9]], 0.34);
sopper('sopp4', F.rod, [[13, 12, 6.6, 23, 0.7], [23, 18, 3.6, 24, 0.8]], 0.26, 1);
[['blom0', F.gul], ['blom1', LILLA], ['blom2', F.bla]].forEach(([n, r], v) => legg(n, ny(24, 20, u => { for (let i = 0; i < 6; i++) { const x = Math.round(3 + stoy(i, v, 2) * 17), y = Math.round(3 + stoy(i, v, 4) * 8); u.strek([[x, y], [x + i % 2, 19]], EIK[3]); u.flate(x - 1, y, 3, 1, r[5]); u.p(x, y - 1, r[6]); u.p(x, y + 1, r[3]); u.p(x, y, F.gul[6]); } }), 12, 19)); legg('siv', siv, 17, 42);
legg('busk', ny(44, 34, u => { lov(u, [[14, 21, 11, 9], [30, 21, 11, 9], [22, 14, 13, 10]], EIK, 8, { prikk: [10, LILLA] }); u.kontur('#0a1428'); }), 22, 30);
// bål, flammer, lys og partikler
legg('baal', ny(48, 30, u => { for (let i = 0; i < 9; i++) { const a = i / 9 * 2 * PI + 0.2; if (Math.sin(a) < 0.1) form(u, E(24 + Math.cos(a) * 18, 17 + Math.sin(a) * 7, 5, 4), STEIN, { rund: 4 }); } form(u, S([[13, 21, 3], [35, 12, 2.6]]), BARK, { rund: 3 }); form(u, S([[35, 21, 3], [13, 12, 2.6]]), BARK, { rund: 3 }); u.flate(20, 16, 8, 3, '#ff7a2a'); u.flate(22, 17, 4, 1, '#ffe08a'); for (let i = 0; i < 9; i++) { const a = i / 9 * 2 * PI + 0.2; if (Math.sin(a) >= 0.1) form(u, E(24 + Math.cos(a) * 18, 17 + Math.sin(a) * 7, 5, 4), STEIN, { rund: 4, lys: 0.06 }); } }), 24, 24);
[['#d8382c', 20, 34], ['#ff8a26', 14, 26], ['#ffe27a', 8, 16]].forEach(([f, b, h], i) => legg('flamme' + i, ny(b + 2, h + 2, u => u.mal(K([[b / 2 + 1, 1], [b * 0.8, h * 0.45], [b, h * 0.75], [b / 2 + 1, h], [1, h * 0.75], [b * 0.25, h * 0.5]]), f)), b / 2 + 1, h));
const myk = (n, b, h, f, k = 1) => legg(n, ny(b, h, u => { for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) { const d = Math.hypot((x + 0.5) / b * 2 - 1, (y + 0.5) / h * 2 - 1), a = Math.max(0, 1 - d); if (a > 0) u.p(x, y, f, Math.round(255 * k * a * a * (3 - 2 * a))); } }), b / 2, h / 2);
myk('glod', 128, 128, '#ffffff'); myk('taake', 160, 64, '#ffffff', 0.9);
legg('skygge', ny(48, 22, u => u.mal(E(24, 11, 23, 10), '#060820')), 24, 11);
legg('straale', ny(64, 200, u => { for (let y = 0; y < 200; y++) for (let x = 0; x < 64; x++) { const k = Math.sin((x + 0.5) / 64 * PI) * Math.pow(Math.sin((y + 0.5) / 200 * PI), 0.8) * (0.7 + 0.3 * Math.sin(x * 0.5)); u.p(x, y, '#ffffff', Math.round(255 * k)); } }), 32, 200);
legg('blad', ny(7, 5, u => { u.flate(1, 1, 5, 3, W); u.flate(0, 2, 7, 1, W); u.flate(1, 3, 5, 1, '#b8b8b8'); }), 3.5, 2.5); legg('prikk', ny(3, 3, u => u.flate(0, 0, 3, 3, W)), 1.5, 1.5); legg('poff', ny(20, 20, u => { u.mal([E(10, 10, 8), E(5, 12, 4), E(15, 12, 4)], W); u.mal(E(8, 7, 3), '#ffffff'); }), 10, 10); legg('hvit', ny(4, 4, u => u.flate(0, 0, 4, 4, W)), 0, 0);
legg('ring', ny(40, 40, u => { for (let y = 0; y < 40; y++) for (let x = 0; x < 40; x++) { const h = (x < 11 || x > 28) && (y < 11 || y > 28), k = x < 3 || y < 3 || x > 36 || y > 36; if (h && k && !((x < 1 || x > 38) && (y < 1 || y > 38))) u.p(x, y, W); } }), 20, 20);
// jorder og vekster
aker(legg); // jord, kanter og kål i fem stadier. v_spire og v_kal er ikoner på skjermen
for (const n of ['spire', 'kal']) { const u = VEKST[n](); u.kontur(INK); legg('v_' + n, u, 19, 42); }
// varer
legg('i_0', ny(24, 16, u => { form(u, S([[5, 8, 4.6], [18, 8, 4.6]]), BARK, { rund: 4, tekst: (x, y) => Math.sin(y * 2.2 + Math.sin(x * 0.5)) > 0.5 ? -0.15 : 0 }); form(u, E(5, 8, 3.6, 4.4), F.tre, { rund: 2, lys: 0.2 }); u.p(5, 8, F.tre[2]); u.kontur('#0a0a1e'); }), 12, 14);
legg('i_1', ny(20, 17, u => { form(u, P([[2, 13], [4, 5], [10, 2], [17, 6], [18, 13], [10, 15]]), STEIN, { rund: 5 }); u.kontur('#0a0a1e'); }), 10, 15);
legg('i_2', ny(24, 15, u => { form(u, [K([[2, 8], [8, 3], [16, 6], [16, 9], [8, 12]]), P([[15, 7], [22, 3], [21, 12]])], F.bla, { rund: 5, lys: 0.12 }); u.flate(5, 6, 2, 2, W); u.p(6, 7, INK); u.strek([[10, 5], [9, 10]], F.bla[1]); u.kontur('#0a0a1e'); }), 12, 13);
legg('i_3', ny(20, 18, u => { form(u, E(10, 9, 7.4, 7), LILLA, { rund: 7, lys: 0.04, tekst: (x, y) => Math.sin(Math.hypot(x - 7, y - 6) * 1.7) > 0.7 ? -0.2 : 0 }); form(u, [K([[1, 10], [6, 11], [9, 17], [3, 16]]), K([[19, 10], [14, 11], [11, 17], [17, 16]])], F.kal, { rund: 3 }); u.kontur('#0a0a1e'); }), 10, 16);
// hus med steinfot, tømmervegger, spontak, pipe og mose
legg('hus', ny(156, 152, u => { const G = 146;
  form(u, P([[104, 10], [122, 10], [122, 50], [104, 50]]), STEIN, { rund: 4, tekst: (x, y) => (y % 7 === 0 || (x + (Math.floor(y / 7) % 2) * 5) % 10 === 0 ? -0.3 : 0) }); planke(u, 101, 7, 24, 5, STEIN, 2);
  u.flate(16, 78, 124, G - 78, INK); for (let i = 0; i < 6; i++) planke(u, 17, 80 + i * 9, 122, 9, BARK, i + 2, { lys: 0.02 }); [14, 134].forEach(x => { for (let i = 0; i < 6; i++) { form(u, E(x + 4, 84 + i * 9, 5, 4.6), F.tre, { rund: 3, lys: 0.1, tekst: (a, b) => Math.floor(Math.hypot(a - x - 4, b - 84 - i * 9)) % 2 ? -0.2 : 0 }); } });
  for (let i = 0; i < 13; i++) form(u, E(20 + i * 9.7, 138 + (i % 2) * 2, 6, 5), STEIN, { rund: 5, lys: (stoy(i, 4) - 0.5) * 0.2 });
  u.flate(64, 94, 30, 46, INK); for (let i = 0; i < 4; i++) planke(u, 66 + i * 6.5, 96, 7, 43, F.gront, i + 3); [102, 126].forEach(y => { u.flate(66, y, 20, 3, F.jern[2]); u.flate(66, y, 20, 1, F.jern[5]); }); u.flate(86, 117, 4, 4, F.messing[5]); u.p(87, 118, W); planke(u, 60, 90, 38, 5, F.tre, 9); planke(u, 60, 94, 5, 46, F.tre, 4); planke(u, 93, 94, 5, 46, F.tre, 6); planke(u, 60, 139, 38, 7, STEIN, 5);
  [[27, 98], [106, 98]].forEach(([x, y]) => { u.flate(x - 2, y - 2, 28, 26, INK); planke(u, x - 1, y - 1, 26, 24, F.tre, 3); glass(u, x + 2, y + 2, 20, 18); u.flate(x + 11, y + 2, 2, 18, BARK[2]); u.flate(x + 2, y + 10, 20, 2, BARK[2]); planke(u, x - 4, y + 24, 32, 6, F.tre, 5); lov(u, [[x + 4, y + 23, 6, 4], [x + 13, y + 22, 7, 4], [x + 21, y + 23, 6, 4]], EIK, x, { prikk: [9, x < 60 ? LILLA : F.gul] }); });
  const m = u.maske(P([[26, 22], [130, 22], [154, 88], [2, 88]])); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) u.p(x, y, INK); tak(u, u.maske(P([[27, 23], [129, 23], [151, 86], [5, 86]])), F.tak, 3); planke(u, 24, 18, 108, 7, F.tre, 2, { lys: 0.12 }); for (let x = 4; x < 152; x += 1) { u.p(x, 87, BARK[1]); u.p(x, 86, BARK[4]); }
  lov(u, [[28, 80, 14, 5], [44, 84, 11, 4], [122, 32, 11, 5]], EIK, 5); u.kontur('#0a0a1e'); }), 78, 146);
legg('lager', ny(112, 84, u => { u.flate(6, 20, 100, 58, INK); for (let i = 0; i < 9; i++) planke(u, 7, 24 + i * 6, 98, 6, F.tre, i + 3, { lys: -0.12 }); for (let i = 0; i < 6; i++) planke(u, 7 + i * 16.4, 6, 16, 20, BARK, i + 5, { lys: 0.02 }); planke(u, 3, 3, 106, 6, F.tre, 3, { lys: 0.12 }); [3, 101].forEach(x => { planke(u, x, 4, 8, 76, F.tre, x, { lys: 0.05 }); form(u, E(x + 4, 4, 5, 4), F.tre, { rund: 3, lys: 0.16 }); }); planke(u, 3, 74, 106, 7, F.tre, 8, { lys: 0.1, spiker: 1 }); lov(u, [[14, 5, 9, 4]], EIK, 4); u.kontur('#0a0a1e'); }), 56, 80);
legg('stake', ny(8, 24, u => { planke(u, 2, 2, 4, 20, F.tre, 3); u.flate(2, 5, 4, 3, F.rod[4]); u.kontur('#0a0a1e'); }), 4, 22);
legg('vogn', ny(8, 8, () => 0), 4, 4);
// folk. _b blunker, _m snakker, _1 og _2 går, _f arm fram, _o arm opp, _s sitter, _t sitter og blunker
for (const [n, o] of Object.entries(FIGURER)) for (const [e, st] of Object.entries(STILLING)) legg('f_' + n + e, tegn(o, st), o.fx || 30, o.barn ? 58 : 71);
legg('f_ned_x', tegn(FIGURER.ned, SKVETT), 30, 71); // Ned når han skvetter

const redskap = { oks: u => { form(u, S([[4, 34, 1.6], [16, 8, 1.6]]), F.tre, { rund: 2 }); form(u, K([[12, 3], [19, 5], [28, 1], [29, 10], [26, 18], [17, 13], [11, 10]]), F.jern, { rund: 4 }); }, hakke: u => { form(u, S([[6, 36, 1.7], [17, 8, 1.7]]), F.tre, { rund: 2 }); form(u, K([[2, 14], [12, 4], [22, 4], [31, 15], [21, 9], [12, 9]]), F.jern, { rund: 3 }); }, hammer: u => { form(u, S([[8, 34, 1.7], [16, 12, 1.7]]), F.tre, { rund: 2 }); form(u, P([[8, 4], [24, 8], [22, 16], [7, 12]]), F.jern, { rund: 4 }); }, kanne: u => { form(u, S([[20, 22, 2.4], [29, 12, 2]]), F.irr, { rund: 3 }); form(u, K([[5, 14], [21, 14], [22, 31], [4, 31]]), F.irr, { rund: 7 }); form(u, S([[7, 15, 1.4], [13, 6, 1.4], [19, 15, 1.4]]), F.messing, { rund: 2 }); }, stang: u => { form(u, S([[3, 36, 1.4], [30, 3, 0.8]]), F.tre, { rund: 2 }); form(u, E(8, 31, 3), F.messing, { rund: 3 }); } }; for (const [n, f] of Object.entries(redskap)) legg('r_' + n, ny(34, 40, u => { f(u); u.kontur('#0a0a1e'); }), 6, 34);
legg('draape', ny(10, 13, u => { form(u, K([[5, 1.5], [8, 7], [7.4, 10.6], [5, 11.8], [2.6, 10.6], [2, 7]]), F.vann, { rund: 4, lys: 0.16, kant: null }); u.flate(3, 7, 1, 2, W); u.kontur('#101e3c'); }), 5, 13); // tegnet for at jorden trenger vann
// grensesnitt: runde flater som farges i spillet
legg('panel', ny(24, 24, u => { for (let y = 0; y < 24; y++) for (let x = 0; x < 24; x++) { const a = Math.min(x, 23 - x), b = Math.min(y, 23 - y); if (a + b >= 4 && !(a === 0 && b < 5) && !(b === 0 && a < 5)) u.p(x, y, W); } }), 0, 0);

hytter(legg);
vinter(ark, legg); // snøutgavene lages av bildene over, så de må ligge på arket først
biomtraer(ark, legg, klase); // løvskog, kyst og snøvidde
husdeler(legg); // delene har egne snølag
bygninger(legg); // graver, smie og gruveinngang, med snøutgaver
require('./skole.js').skolen(legg);
require('./kro.js').kroen(legg);
arbeidsdyr(legg); krig(legg); behov(legg); // dyr og redskap, våpen og brann, og ting som dekker behov
aarstider(legg, klase); // løvet om våren, sommeren og høsten, og soveplasser
husdyr(legg); // husdyr, hønsehus, gjerde og fôr
steder(legg); // sjeldne steder, båten og tingene derfra
blomster(legg); orken(legg); villvarer(legg); regnskog(legg, klase); kilder(legg); salt(legg); sivet(legg); skummet(legg); // siv i klynger ute i vannet og på land, og skum om steiner i elven
natur(legg); // livet i og ved elva, ville dyr, løv, snømenn og himmelen
slitasje(legg); // mose, hull, lapper og sprekker på slitte hus
lager(legg); // lageret i tre nivåer
husformer(legg, brukte); lagerformer(legg); // flere utseender på hus og lager, og røyken fra pipa
hyttetrinn(legg); // sankerhytta og skogvokterhytta på nivå 2 og 3
farlig(legg); // flere ulvestillinger, bjørn, villsvin, gaupe og andre plagsomme dyr
plassen(legg); brygge(legg); mur(legg); veier(legg); aand(legg); // muren satt sammen etter naboene, steinveiene og bruene, og tegnene fra byens ånd: fuglen, drømmen og varselet i bålet

// omriss av alle figurene og ulvene, så folk synes bak hus og ulvene i mørket: en hvit strek rett utenfor figuren, klippet tett inntil for å spare plass
for (const { navn, u, fx, fy } of ark.filter(s => s.navn.startsWith('f_') || (/^ulv(_|$)/.test(s.navn) && s.navn !== 'ulv_oyne'))) { let x0 = u.b, y0 = u.h, x1 = 0, y1 = 0; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y)) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
  legg(navn + '_k', ny(x1 - x0 + 3, y1 - y0 + 3, k => { for (let y = 0; y < k.h; y++) for (let x = 0; x < k.b; x++) { const X = x + x0 - 1, Y = y + y0 - 1; if (!u.a(X, Y) && (u.a(X - 1, Y) || u.a(X + 1, Y) || u.a(X, Y - 1) || u.a(X, Y + 1))) k.p(x, y, W); } }), fx - x0 + 1, fy - y0 + 1); }

let skrift; { // skriften fra Card Wardens
  const d = fs.readFileSync(path.join(__dirname, 'skrift.png')), b = d.readUInt32BE(16), h = d.readUInt32BE(20), k = d[25] === 6 ? 4 : 3, z = []; for (let i = 8; i < d.length;) { const n = d.readUInt32BE(i); if (d.toString('latin1', i + 4, i + 8) === 'IDAT') z.push(d.subarray(i + 8, i + 8 + n)); i += n + 12; } const r = zlib.inflateSync(Buffer.concat(z)), l = b * k; if (k !== 4) throw Error('skriften mangler gjennomsiktighet'); let f = Buffer.alloc(l); skrift = new Bilde(b, h);
  for (let y = 0; y < h; y++) { const t = r[y * (l + 1)], c = Buffer.from(r.subarray(y * (l + 1) + 1, (y + 1) * (l + 1))); for (let x = 0; x < l; x++) { const a = x >= 4 ? c[x - 4] : 0, o = f[x], e = x >= 4 ? f[x - 4] : 0; let v = 0; if (t === 1) v = a; else if (t === 2) v = o; else if (t === 3) v = (a + o) >> 1; else if (t === 4) { const p = a + o - e, A1 = Math.abs(p - a), O = Math.abs(p - o), C = Math.abs(p - e); v = A1 <= O && A1 <= C ? a : O <= C ? o : e; } c[x] = (c[x] + v) & 255; } for (let x = 0; x < l; x++) skrift.d[y * l + x] = c[x]; f = c; } }
// Tegnet, men ikke brukt i spillet ennå. De holdes utenfor arket, for hver rad koster minne på skjermkortet. Ta bort navnet her når koden begynner å bruke bildet; bildenavn.js sier fra hvis det er glemt
const VENTER = new Set('hest esel okse foll hund valp due dueslag plog slede stokkdrag krybbe hoyball hoystakk hone hane kylling sau lam geit bie honsehus gjerde hesje bikube korntonne bjorn bjornehi villsvin gaupe graarev bever beverdemning grevling huggorm veps vepsebol ulvevalp'.split(' ')), paaArket = s => !VENTER.has(s.navn.split(/[_\d]/)[0]); for (let i = ark.length; i--;) if (!paaArket(ark[i])) ark.splice(i, 1);
// pakk arket. Det er AB bredt og så høyt som det trengs, for spillet leser størrelsen fra bildet
const AB = 4096, FERDIG = s => s.navn.startsWith('f_'), hele = new Set(['#', 'hvit', 'panel']); // panel deles i ni av spillet, og hvit er bare én farge
// navn, ruten på arket, og foten regnet fra ruten. Er bildet klippet, følger det som er klippet bort til venstre og over, og størrelsen det ble tegnet med
const pakkArk = (liste, bredt) => { const h = pakking.legg(liste, bredt, hele), A = new Bilde(bredt, h), linjer = []; for (const s of liste) for (let y = 0; y < s.k.h; y++) for (let x = 0; x < s.k.b; x++) { const q = ((s.k.y + y) * s.u.b + s.k.x + x) * 4, k = ((s.sted.y + y) * bredt + s.sted.x + x) * 4; for (let e = 0; e < 4; e++) A.d[k + e] = s.u.d[q + e]; }
  for (const { navn, u, fx, fy, k, sted } of liste) if (navn !== '#') linjer.push([navn, sted.x, sted.y, k.b, k.h, fx - k.x, fy - k.y, ...(k.b < u.b || k.h < u.h ? [k.x, k.y, u.b, u.h] : [])].join(' ')); return { A, h, linjer }; };
const { A, h: AH, linjer } = pakkArk([...ark.filter(s => !FERDIG(s)), skrift = { navn: '#', u: skrift }], AB);
if ((AH + 800) * 3 > 16384 || AB * 3 > 16384) throw Error('arket er for stort for skjermkortet: ' + AB + ' x ' + AH); // spillet legger til FOLKEPLASS (800) rader og gjør det tre ganger så stort, se Pensel.cpp, og 16384 er grensen
// De ferdige figurene brukes bare når delene folk settes sammen av, mangler. De har et eget ark, som spillet først leser da (UPensel::Ferdig), så de koster ikke noe ellers
const folkeark = pakkArk(ark.filter(FERDIG), 2048);
for (let c = 33; c < 256; c++) { const { x: X, y: Y } = skrift.sted; let w = 0; for (let y = 0; y < 12; y++) for (let x = 0; x < 8; x++) if (skrift.u.a((c % 16) * 8 + x, (c >> 4) * 12 + y) > 127) w = Math.max(w, x + 1); if (w) linjer.push(`#${c} ${X + (c % 16) * 8} ${Y + (c >> 4) * 12} ${w} 12 0 0`); }
if (process.argv[2]) { const q = ark.filter(s => s.navn.startsWith('f_') && !s.navn.endsWith('_k')), c = new Bilde(9 * 78, 14 * 78); c.flate(0, 0, c.b, c.h, '#2f8450'); const rad = [...new Set(q.map(s => s.navn.split('_')[1]))]; rad.forEach((n, j) => q.filter(s => s.navn.split('_')[1] === n).sort((a, b) => a.navn < b.navn ? -1 : 1).slice(0, 9).forEach((s, i) => c.legg(s.u, i * 78, j * 78))); fs.writeFileSync(process.argv[2], c.skala(2).png()); }
fs.writeFileSync(path.join(UT, 'ark.png'), A.png()); fs.writeFileSync(path.join(UT, 'ark.txt'), linjer.join('\n') + '\n');
fs.writeFileSync(path.join(UT, 'folkeark.png'), folkeark.A.png()); fs.writeFileSync(path.join(UT, 'folkeark.txt'), folkeark.linjer.join('\n') + '\n');

// bakken: virvlende penselstrøk i få, dype toner. Elven må ligge der reglene legger den
{ const KANT = 8, Bb = 64, Hh = 50, s = 32, u = new Bilde(Bb * s, Hh * s), BUNN = rampe('#0f2c42', '#17544e', '#2f8450', '#74b84c', '#c0dc62'), elv = y => 37 + (((y % 17) + 17) % 17 < 8 ? 0 : 1) + (y > 22 ? 1 : 0);
  const midt = y => { const a = Math.floor(y - 0.5), t = y - 0.5 - a, q = t * t * (3 - 2 * t); return elv(a) * (1 - q) + elv(a + 1) * q + 2; };
  for (let j = 0; j < u.h; j++) for (let i = 0; i < u.b; i++) { const x = i / s - KANT, y = j / s - KANT, vx = fbm(x / 3, y / 3, 3) * 5, vy = fbm(x / 3 + 9, y / 3, 6) * 5, n = fbm(x / 2.6 + vx, y / 2.6 + vy, 1), v = Math.sin((n * 3 + fbm(x / 7, y / 7, 12) * 3) * PI * 2) * 0.5 + 0.5; const e = Math.abs(x - midt(y)) + (fbm(x * 1.5, y * 1.5, 7) - 0.5) * 0.7; let c;
    if (e < 2.02) { const st = Math.sin((y * 1.2 + fbm(x / 1.4, y / 3, 5) * 5 + (x - midt(y)) * 0.6) * PI); c = tone(F.vann, 0.2 + (2 - e) * 0.13 + (st > 0.86 ? 0.2 : st > 0.5 ? 0.06 : 0), i, j, 0.2); if (e > 1.93) c = '#5fb3c4'; } else if (e < 2.5) c = tone(F.sti, 0.66 - (e - 2) * 0.7 + (stoy(i >> 1, j >> 1) - 0.5) * 0.24, i, j);
    else c = tone(BUNN, 0.4 + (Math.floor(v * 4) / 4 - 0.4) * 0.3 + (fbm(x / 5, y / 5, 30) - 0.5) * 0.4 + (stoy(i >> 1, j >> 1, 2) > 0.93 ? 0.1 : 0), i, j, 0.25);
    const k = (j * u.b + i) * 4; u.d[k] = parseInt(c.slice(1, 3), 16); u.d[k + 1] = parseInt(c.slice(3, 5), 16); u.d[k + 2] = parseInt(c.slice(5, 7), 16); u.d[k + 3] = 255; }
  fs.writeFileSync(path.join(UT, 'bakke.png'), u.png()); }
console.log(ark.length, 'bilder,', AH, 'rader på arket og', folkeark.h, 'på folkearket');
