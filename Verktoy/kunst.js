// Detaljert tegning: sju toner per farge, struktur i flatene, løvverk blad for blad, og figurene med personlighet
'use strict';
const { Bilde, E, P, K, S, tilfeldig, rgb } = require('./tegn.js');
const PI = Math.PI, INK = '#17111d', W = '#ffffff';
const hex = c => '#' + c.map(v => Math.max(0, Math.min(255, Math.round(v))).toString(16).padStart(2, '0')).join('');
const bland = (a, b, t) => { const x = rgb(a), y = rgb(b); return hex(x.map((v, i) => v + (y[i] - v) * t)); };
const rampe = (...f) => Array.from({ length: 7 }, (_, i) => { const q = i / 6 * (f.length - 1), n = Math.min(f.length - 2, Math.floor(q)); return bland(f[n], f[n + 1], q - n); });
const F = {
  gress: rampe('#17382f', '#2c5b38', '#4f8440', '#8bb050'), lov: rampe('#16302f', '#28583a', '#4f8a3c', '#a4c354'), host: rampe('#4a1c26', '#96392a', '#d97a2e', '#fbd06a'), rosa: rampe('#5a2447', '#a5486b', '#e58a9c', '#ffd9d2'),
  bark: rampe('#23161d', '#4a2f2b', '#7c5239', '#b98a58'), tre: rampe('#2c1a1f', '#5c3830', '#96623d', '#d9a766'), graatre: rampe('#2b2630', '#565058', '#8b8279', '#c4b89c'), jord: rampe('#1f1319', '#432a28', '#6d4632', '#a57549'), sti: rampe('#4a3128', '#7f573a', '#b4875a', '#dfbd86'),
  stein: rampe('#23242f', '#4b5160', '#808893', '#c5cdc8'), messing: rampe('#4a2418', '#96571f', '#dc9d2e', '#fff0a4'), kobber: rampe('#3d1a1c', '#8a3d2a', '#d07a4a', '#ffd3a0'), irr: rampe('#153a3f', '#27706c', '#5aae96', '#c6ecc8'), jern: rampe('#1f222e', '#474f60', '#808c9b', '#d8e3e6'),
  tak: rampe('#3c1420', '#7f2a2c', '#c04f36', '#f3965c'), puss: rampe('#7b5f55', '#b3947a', '#e3cda6', '#fff6dc'), vann: rampe('#132650', '#1f4d8c', '#3589c4', '#9fe0ec'), oransje: rampe('#6b1f20', '#bd4a22', '#f08a2c', '#ffe08a'), lilla: rampe('#24153c', '#513079', '#8a5ab4', '#d6b0e8'), kal: rampe('#143c45', '#2a7a74', '#5cb795', '#cff0c2'), rod: rampe('#4a1222', '#a02831', '#df5240', '#ffa77a'), bla: rampe('#171d42', '#2d4480', '#4f7dbd', '#a9d3ea'), gul: rampe('#6b3a14', '#bd7d1c', '#f2bd38', '#fff3a6'), hvit: rampe('#6d6584', '#a9a3b8', '#e2dcdc', '#ffffff'), svart: rampe('#120f1b', '#28222f', '#46404d', '#7d7780'), gronn: rampe('#182f2a', '#34583a', '#628a46', '#b2c86c'), gront: rampe('#122a2e', '#1f525a', '#3b8580', '#9fd8bc'),
  hudA: rampe('#6b3130', '#b8694e', '#eda67c', '#ffe0bd'), hudB: rampe('#2f1820', '#66392e', '#a0653f', '#d9a06a'), hudC: rampe('#54282b', '#99593d', '#d39360', '#f7cd96'), hudD: rampe('#6b3a3c', '#b57863', '#e2ae92', '#ffe6d0'), hudE: rampe('#24131c', '#4c2a28', '#7f4c36', '#bd8258'),
};
const BAY = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5].map(v => v / 16 - 0.47);
const tone = (ramp, L, x, y, d = 0.55) => ramp[Math.max(0, Math.min(6, Math.round(L * 6 + BAY[(y & 3) * 4 + (x & 3)] * d)))];
// rutene i et vindu om dagen: mørkt glass med blankt lys på skrå. Husene har ikke strøm, så ingen vinduer er malt gule
const glass = (u, x, y, b, h) => { for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) u.p(x + i, y + j, tone(F.vann, 0.2 + (h - 1 - j) * 0.008 + ((i + j) % 17 < 4 ? 0.26 : (i + j) % 17 === 6 ? 0.2 : 0), i, j)); };
const stoy = (x, y, s = 1) => { const n = Math.sin(x * 127.1 + y * 311.7 + s * 74.7) * 43758.5453; return n - Math.floor(n); };
const mykstoy = (x, y, s) => { const a = Math.floor(x), b = Math.floor(y), u = x - a, v = y - b, f = t => t * t * (3 - 2 * t), i = f(u), j = f(v); return (stoy(a, b, s) * (1 - i) + stoy(a + 1, b, s) * i) * (1 - j) + (stoy(a, b + 1, s) * (1 - i) + stoy(a + 1, b + 1, s) * i) * j; };
const ny = (b, h, f) => { const u = new Bilde(b, h); f(u); return u; };

// En form med runding, lys ovenfra til venstre, gjenskinn nederst til høyre, struktur (tekst) og farget kant
function form(c, f, ramp, o = {}) {
  const m = c.maske(f, o.bare), { b, h } = c, r = o.rund || 7, H = new Float32Array(b * h), inne = (x, y) => x >= 0 && y >= 0 && x < b && y < h && m[y * b + x], n = Math.ceil(r);
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (m[y * b + x]) { let d = r; for (let j = -n; j <= n; j++) for (let i = -n; i <= n; i++) { const e = i * i + j * j; if (e < d * d && !inne(x + i, y + j)) d = Math.sqrt(e); } const q = 1 - d / r; H[y * b + x] = Math.sqrt(1 - q * q) * r; }
  let G = H; for (let k = 0; k < 2; k++) { const N = new Float32Array(b * h); for (let y = 1; y < h - 1; y++) for (let x = 1; x < b - 1; x++) { let s = 0; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) s += G[(y + j) * b + x + i]; N[y * b + x] = s / 9; } G = N; }
  const v = (x, y) => x >= 0 && y >= 0 && x < b && y < h ? G[y * b + x] : 0, kant = o.kant === undefined ? bland(ramp[0], INK, 0.55) : o.kant;
  for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) {
    if (m[y * b + x]) { const nx = (v(x - 1, y) - v(x + 1, y)) / 2, ny_ = (v(x, y - 1) - v(x, y + 1)) / 2, l = Math.hypot(nx, ny_, 1), s = (-0.5 * nx - 0.66 * ny_ + 0.56) / l;
      // normalen peker ut av kanten: fortegnet snus fordi høyden stiger innover
      const lys = 0.2 + 0.68 * Math.max(-0.15, (0.5 * nx + 0.66 * ny_ + 0.56) / l) + (s > 0.95 ? 0.08 : 0);
      const flip = 0.2 + 0.68 * Math.max(-0.15, s); c.p(x, y, tone(ramp, (o.snu ? lys : flip) + (o.lys || 0) + (o.tekst ? o.tekst(x, y) : 0), x, y, o.prikk === undefined ? 0.35 : o.prikk)); }
    else if (kant && (inne(x + 1, y) || inne(x - 1, y) || inne(x, y + 1) || inne(x, y - 1))) c.p(x, y, kant);
  }
  return m;
}
const kontur = (u, f = INK) => { u.kontur(f); return u; };
const speil = u => { const v = new Bilde(u.b, u.h); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) for (let e = 0; e < 4; e++) v.d[(y * u.b + x) * 4 + e] = u.d[(y * u.b + u.b - 1 - x) * 4 + e]; return v; };
// planke med årer, kvister og spiker
function planke(c, x, y, b, h, ramp, fro = 1, o = {}) {
  const v = b >= h; for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { const a = v ? i : j, t = v ? j : i, d = v ? h : b, k = Math.sin(a * 0.16 + Math.sin(t * 1.4 + fro) * 1.7 + fro * 3) > 0.72 && t > 0 && t < d - 1 ? -0.14 : 0; c.p(x + i, y + j, tone(ramp, 0.56 + (o.lys || 0) + (stoy(fro, 3) - 0.5) * 0.14 + (t === 0 ? 0.2 : t === d - 1 ? -0.26 : 0) + k + (stoy(a >> 2, t, fro) - 0.5) * 0.08, x + i, y + j)); }
  if (o.spiker) { const q = v ? [[x + 2, y + (h >> 1)], [x + b - 3, y + (h >> 1)]] : [[x + (b >> 1), y + 2], [x + (b >> 1), y + h - 3]]; q.forEach(([a, e]) => { c.p(a, e, F.jern[5]); c.p(a, e + 1, F.jern[0]); }); }
}
const ramme = (c, x, y, b, h, f = INK) => { c.flate(x, y, b, 1, f); c.flate(x, y + h - 1, b, 1, f); c.flate(x, y, 1, h, f); c.flate(x + b - 1, y, 1, h, f); };
// løvverk: tusen små blader over runde klaser, bakerst først
function lov(c, klaser, ramp, fro = 1, o = {}) {
  const rnd = tilfeldig(fro * 991);
  klaser.forEach(([cx, cy, rx, ry]) => { c.mal(E(cx, cy + 1, rx, ry), bland(ramp[0], INK, 0.35));
    const n = Math.round(rx * ry * 0.5), q = []; for (let i = 0; i < n; i++) { const a = rnd() * 2 * PI, d = Math.sqrt(rnd()); q.push([Math.cos(a) * d, Math.sin(a) * d]); }
    q.sort((a, b) => b[1] + b[0] * 0.5 - a[1] - a[0] * 0.5).forEach(([a, b]) => { const L = 0.5 - a * 0.26 - b * 0.42 + (rnd() - 0.5) * 0.2, x = Math.round(cx + a * rx), y = Math.round(cy + b * ry), t = k => ramp[Math.max(0, Math.min(6, Math.round((L + k) * 6)))], s = rnd() < 0.5;
      c.p(x, y + 1, t(-0.3)); c.p(x + 1, y + 1, t(-0.22)); c.p(x, y, t(0)); c.p(x + 1, y, t(0.03)); c.p(s ? x - 1 : x + 2, y, t(-0.08)); c.p(s ? x : x + 1, y - 1, t(0.16)); }); });
  if (o.prikk) for (let i = 0; i < o.prikk[0]; i++) { const [cx, cy, rx, ry] = klaser[Math.floor(rnd() * klaser.length)], a = rnd() * 2 * PI, d = rnd() * 0.85, x = Math.round(cx + Math.cos(a) * d * rx), y = Math.round(cy + Math.sin(a) * d * ry); c.flate(x, y, 2, 2, o.prikk[1][3]); c.p(x, y, o.prikk[1][6]); c.p(x + 1, y + 1, o.prikk[1][1]); }
}
const tre = (ramp, fro = 1, o = {}) => ny(104, 122, u => {
  form(u, [S([[52, 116, 9], [51, 98, 6.5], [53, 78, 5.5], [48, 56, 3]]), S([[45, 117, 3], [38, 118, 1.6]]), S([[58, 116, 4], [67, 118, 1.6]]), S([[53, 82, 3.4], [66, 64, 2.4], [72, 52, 1.6]]), S([[52, 86, 3], [36, 66, 2.2]])], F.bark, { rund: 7, tekst: (x, y) => Math.sin(x * 1.5 + Math.sin(y * 0.21) * 2) > 0.45 ? -0.16 : stoy(x, y >> 1) > 0.9 ? 0.16 : 0 });
  u.mal(E(54, 96, 2.4, 3.4), F.bark[0]); u.p(53, 93, F.bark[5]); for (let i = 0; i < 14; i++) { const x = 44 + stoy(i, 1) * 12, y = 100 + stoy(i, 2) * 14; if (u.a(Math.round(x), Math.round(y))) { u.p(x, y, F.gress[5]); u.p(x, y + 1, F.gress[3]); } }
  lov(u, [[24, 54, 19, 15], [80, 52, 19, 16], [52, 62, 24, 14], [38, 32, 21, 18], [68, 30, 20, 17], [52, 18, 19, 14], [30, 44, 16, 12], [74, 46, 16, 11], [52, 42, 22, 15]], ramp, fro, o); });

// ------------------------------------------------ figurene. Lerret 60 x 76, føttene på y 70, midt på x 30
const strek = (u, q, f) => u.strek(q, f);
// Uttrykket figurene tegnes med akkurat nå: lukkede øyne, åpen munn, og hvor høyre arm er (frem eller opp)
const UTT = { lukk: 0, snakk: 0, arm: '' };
const munn = (u, x, y, b = 3.2, h = 2.6) => { if (!UTT.snakk) return; u.mal(E(x, y, b + 1, h + 0.8), '#5a2327'); u.mal(E(x, y, b, h), '#4c1420'); u.flate(Math.round(x - b + 1), Math.round(y - h), Math.round(b * 2 - 2), 1, W); u.flate(Math.round(x - 1), Math.round(y + h - 1), 3, 1, '#d8605c'); };
// høyre arm fra skulderen: strakt fram for å bære og slå, eller løftet over hodet
const armen = (u, x, y, r, f, hud, o = {}) => { if (!UTT.arm) return false; const q = UTT.arm === 'opp' ? [[x, y, r], [x + 8, y - 3, r * 0.9], [x + 9, y - 13, r * 0.78]] : [[x, y, r], [x + 7, y + 5, r * 0.9], [x + 13, y + 3, r * 0.78]]; form(u, S(q), f, { rund: r, ...o }); hand(u, q[2][0], q[2][1] - (UTT.arm === 'opp' ? 3 : 0), hud, Math.max(2.8, r * 0.75)); return true; };
function oye(u, x, y, o = {}) { if (UTT.lukk) { strek(u, [[x, y + 2], [x + 1, y + 3], [x + 3, y + 3], [x + 4, y + 2]], '#1d1220'); return; } // 5 bredt og 6 høyt. lokk 0 til 3 er hvor tungt øyelokket er
  const i = o.iris || '#4a6a8a', l = o.lokk || 0, r = o.stor ? ['.kkk.', 'kwwwk', 'kwikk', 'kwikk', 'kwiik', '.www.'] : ['.kkk.', 'kwwkk', 'kwikk', '.wii.', '.....']; r.forEach((s, j) => [...s].forEach((t, n) => { const X = o.speil ? x + 4 - n : x + n; if (t !== '.') u.p(X, y + j, j < l ? o.hud : { k: '#1d1220', w: W, i }[t]); })); if (l) for (let n = 0; n < 5; n++) u.p(x + n, y + l, '#1d1220');
}
const hand = (u, x, y, hud, r = 3) => form(u, E(x, y, r), hud, { rund: 3, lys: 0.06 });
const stovel = (u, x, y, ramp, v = 1) => { form(u, [S([[x, y - 9, 3.4], [x, y - 3, 3.4]]), K([[x - 3.4, y - 4], [x + 3 * v, y - 5], [x + 6.5 * v, y - 2], [x + 6.5 * v, y + 0.6], [x - 3.6 * v, y + 0.6]])], ramp, { rund: 4 }); u.flate(Math.min(x - 3, x + 6 * v), Math.round(y), 10, 1, bland(ramp[0], INK, 0.6)); u.flate(x - 3, y - 9, 7, 1, ramp[5]); };
const FOLK = {
  // Ida: høy og sterk, alltid på farten. Går med store skritt, bærer for mye, og nynner
  ida: (o = {}) => ny(60, 76, u => { const h = F.hudB;
    stovel(u, 21, 69, F.svart); stovel(u, 38, 68, F.svart); form(u, [S([[26, 48, 5], [21, 60, 4]]), S([[33, 48, 5], [38, 59, 4]])], F.bla, { rund: 5, tekst: (x, y) => (x + y) % 7 === 0 ? -0.08 : 0 }); strek(u, [[20, 57], [24, 58]], F.bla[5]); u.flate(35, 55, 5, 4, F.lilla[4]); u.p(35, 55, F.gul[5]); u.p(39, 58, F.gul[5]);
    form(u, K([[21, 36], [29, 32], [39, 35], [39, 49], [30, 52], [21, 49]]), F.rod, { rund: 7, tekst: (x, y) => (x % 6 === 0 || y % 6 === 0 ? -0.15 : 0) }); form(u, P([[24, 40], [36, 40], [37, 51], [23, 51]]), F.bla, { rund: 4, lys: 0.05 }); strek(u, [[24, 40], [22, 34]], F.bla[2]); strek(u, [[36, 40], [37, 34]], F.bla[2]); u.flate(24, 40, 2, 2, F.messing[6]); u.flate(35, 40, 2, 2, F.messing[6]);
    form(u, S([[30, 34, 4], [30, 28, 4]]), h, { rund: 4, lys: -0.15 });
    form(u, [E(30, 7.5, 7, 5.6), E(25, 10, 5, 4)], F.svart, { rund: 6, tekst: (x, y) => Math.sin(Math.hypot(x - 30, y - 6) * 2.2) > 0.4 ? 0.16 : 0 }); form(u, K([[17, 21], [20, 11], [30, 8], [41, 11], [43, 21], [40, 27], [20, 27]]), F.svart, { rund: 7, tekst: (x, y) => Math.sin(x * 1.3 + y * 0.5) > 0.6 ? 0.14 : 0 });
    form(u, K([[21, 18], [30, 14], [40, 17], [41, 25], [36, 32], [29, 33], [22, 28]]), h, { rund: 9, lys: 0.06 }); form(u, E(19.5, 23, 2.4, 3), h, { rund: 3 }); u.flate(18, 26, 2, 3, F.messing[5]); u.p(18, 28, F.messing[2]);
    form(u, K([[18, 14], [29, 9], [42, 14], [42, 18], [30, 14.5], [19, 19]]), F.gul, { rund: 4, tekst: (x, y) => (x * 3 + y) % 8 < 2 ? 0.2 : 0 }); form(u, [P([[19, 15], [12, 11], [13, 17]]), P([[19, 17], [13, 21], [18, 21]])], F.gul, { rund: 2 });
    strek(u, [[26, 19], [30, 18]], F.svart[1]); strek(u, [[35, 18], [39, 19]], F.svart[1]); oye(u, 26, 20, { iris: '#8a5a2c' }); oye(u, 35, 20, { iris: '#8a5a2c' }); strek(u, [[33, 24], [34, 25]], h[1]); // stort smil med tenner
    u.flate(29, 27, 8, 2, W); strek(u, [[28, 26], [37, 26]], h[0]); strek(u, [[29, 29], [36, 29]], h[0]); u.p(28, 27, h[0]); u.p(37, 27, h[0]); u.flate(24, 26, 3, 1, h[6]); u.p(39, 26, h[6]);
    if (o.kasse !== false) { for (let i = 0; i < 5; i++) { const x = 27 + i * 5.6; form(u, E(x, 41 - (i % 2) * 2, 5, 4.6), i % 2 ? F.lilla : F.oransje, { rund: 5, tekst: (a, b) => i % 2 ? (Math.sin(Math.hypot(a - x, b - 36) * 2) > 0.5 ? 0.12 : 0) : Math.abs(a - x) % 3 < 1 ? -0.14 : 0 }); } 
      u.flate(23, 42, 32, 15, INK); [0, 1, 2].forEach(i => planke(u, 24, 43 + i * 4 + (i ? 1 : 0), 30, 4, F.tre, i + 4, { spiker: 1 })); planke(u, 24, 43, 3, 13, F.tre, 7, { lys: 0.1 }); planke(u, 51, 43, 3, 13, F.tre, 8, { lys: -0.1 }); }
    form(u, S([[22, 37, 4], [16, 44, 3.6], [21, 50, 3]]), F.rod, { rund: 4, tekst: (x, y) => x % 5 === 0 ? -0.12 : 0 }); form(u, S([[20, 49, 2.8], [25, 51, 2.8]]), h, { rund: 3 }); hand(u, 26, 51, h, 3.2); munn(u, 33, 28, 3.6, 2.8); armen(u, 38, 37, 4, F.rod, h, { tekst: (x, y) => x % 5 === 0 ? -0.12 : 0 }); kontur(u); }),
  // Bo: svær tømmerhogger med diger skjegg og snille øyne. Sier unnskyld til trærne. En fugl bor på skulderen
  bo: (o = {}) => ny(76, 76, u => { const h = F.hudA; u._x = 34;
    stovel(u, 26, 69, F.bark); stovel(u, 43, 69, F.bark); form(u, [S([[29, 52, 7], [26, 61, 5]]), S([[41, 52, 7], [43, 61, 5]])], F.graatre, { rund: 6 });
    form(u, K([[17, 36], [25, 28], [44, 28], [52, 36], [52, 51], [44, 58], [25, 58], [17, 51]]), F.rod, { rund: 11, tekst: (x, y) => ((x >> 2) % 2 ? -0.13 : 0) + ((y >> 2) % 2 ? -0.13 : 0) }); u.flate(19, 53, 32, 4, F.bark[1]); u.flate(19, 53, 32, 1, F.bark[4]); u.flate(33, 52, 5, 6, F.messing[4]); u.flate(34, 54, 3, 2, F.bark[0]); [25, 44].forEach(x => { strek(u, [[x, 30], [x, 53]], F.bark[1]); strek(u, [[x + 1, 30], [x + 1, 53]], F.bark[3]); });
    form(u, K([[23, 20], [26, 10], [35, 7], [45, 10], [48, 20], [45, 30], [26, 30]]), h, { rund: 10, lys: 0.04 }); form(u, E(23, 21, 2.6, 3.4), h, { rund: 3 }); u.p(23, 21, h[1]);
    form(u, K([[23, 22], [28, 25], [35, 23], [43, 25], [48, 22], [49, 31], [44, 40], [35, 44], [26, 40], [22, 31]]), F.host, { rund: 8, lys: -0.04, tekst: (x, y) => Math.sin(x * 1.4 + Math.sin(y * 0.4) * 1.2) > 0.35 ? -0.15 : Math.sin(x * 0.9 - y * 0.3) > 0.85 ? 0.16 : 0 }); form(u, [K([[27, 25], [35, 22], [36, 27], [29, 29]]), K([[44, 25], [36, 22], [35, 27], [42, 29]])], F.host, { rund: 4, lys: 0.08 }); strek(u, [[33, 30], [38, 30]], '#5a1f22'); u.flate(34, 31, 3, 1, '#c25a55');
    form(u, E(36, 21.5, 3.6, 2.8), h, { rund: 3, lys: 0.02 }); u.p(35, 20, h[6]); oye(u, 28, 15, { iris: '#4a7a5a' }); oye(u, 39, 15, { iris: '#4a7a5a' }); strek(u, [[27, 14], [29, 12], [32, 12]], F.host[2]); strek(u, [[40, 12], [43, 12], [45, 14]], F.host[2]); strek(u, [[27, 13], [29, 11], [32, 11]], F.host[4]); strek(u, [[40, 11], [43, 11], [45, 13]], F.host[4]); // bekymrede bryn
    form(u, K([[21, 12], [24, 4], [34, 0.8], [45, 3], [49, 12], [36, 8.5]]), F.gronn, { rund: 6, tekst: (x, y) => x % 3 === 0 ? -0.13 : 0 }); form(u, K([[21, 10], [35, 6.5], [49, 10], [49, 14], [35, 10.5], [21, 14]]), F.gronn, { rund: 3, lys: 0.12, tekst: x => x % 2 ? -0.1 : 0 }); form(u, E(35, 1.6, 3.2, 2.6), F.hvit, { rund: 3 });
    form(u, S([[20, 36, 6], [13, 43, 5.4], [16, 50, 4.6]]), F.rod, { rund: 6, tekst: (x, y) => ((x >> 2) % 2 ? -0.13 : 0) + ((y >> 2) % 2 ? -0.13 : 0) }); hand(u, 18, 53, h, 4);
    if (o.oks !== false) { form(u, S([[50, 60, 1.6], [61, 30, 1.6]]), F.tre, { rund: 2 }); form(u, K([[58, 24], [64, 26], [73, 20], [75, 28], [72, 36], [62, 33], [57, 31]]), F.jern, { rund: 4, tekst: x => x > 70 ? 0.3 : 0 }); u.flate(59, 26, 3, 5, F.rod[3]); }
    munn(u, 35.5, 31, 3.4, 2.4); if (!armen(u, 49, 36, 5.8, F.rod, h, { tekst: (x, y) => ((x >> 2) % 2 ? -0.13 : 0) + ((y >> 2) % 2 ? -0.13 : 0) })) { form(u, S([[50, 36, 6], [57, 42, 5.2], [56, 46, 4.4]]), F.rod, { rund: 6, tekst: (x, y) => ((x >> 2) % 2 ? -0.13 : 0) + ((y >> 2) % 2 ? -0.13 : 0) }); hand(u, 56, 47, h, 4); }
    form(u, K([[10, 27], [15, 23], [21, 25], [20, 31], [14, 32], [6, 30]]), F.bla, { rund: 4, lys: 0.05 }); form(u, E(19, 23, 4, 3.8), F.bla, { rund: 4, lys: 0.12 }); form(u, E(18, 28, 3, 2.6), F.gul, { rund: 3 }); u.p(20, 22, INK); u.p(20, 21, W); u.flate(23, 23, 3, 1, F.oransje[4]); u.flate(17, 32, 1, 2, F.oransje[2]); kontur(u); }),
  // Ned: tynn ung nybegynner med digre briller og for langt skjerf. Redd for maskinene, men lærer fort
  ned: (o = {}) => ny(60, 76, u => { const h = F.hudD;
    form(u, S([[33, 38, 2.6], [44, 42, 2.4], [52, 38, 2.6], [57, 42, 2]]), F.gul, { rund: 3, tekst: x => (x >> 2) % 2 ? -0.24 : 0 });
    stovel(u, 24, 69, F.rod, -1); stovel(u, 37, 67, F.rod); form(u, [S([[27, 48, 3.6], [23, 54, 3], [25, 61, 3]]), S([[32, 48, 3.6], [37, 53, 3], [36, 59, 3]])], F.gront, { rund: 4 }); u.flate(24, 53, 3, 3, F.gul[3]);
    form(u, K([[22, 36], [29, 33], [37, 36], [37, 49], [30, 51], [22, 49]]), F.hvit, { rund: 6, tekst: (x, y) => x % 4 === 0 ? -0.1 : 0 }); form(u, K([[21, 37], [26, 35], [27, 51], [21, 50]]), F.gront, { rund: 4 }); form(u, K([[38, 37], [33, 35], [32, 51], [38, 50]]), F.gront, { rund: 4 }); u.flate(33, 43, 4, 4, F.gront[4]); u.flate(35, 40, 1, 4, F.gul[5]); u.p(35, 39, F.rod[4]);
    // hendene opp i forskrekkelse, frø i lufta
    if (o.ro) { form(u, S([[22, 38, 3], [17, 44, 2.7], [20, 50, 2.4]]), F.gront, { rund: 3 }); hand(u, 21, 51, h, 2.8); if (!UTT.arm) { form(u, S([[37, 38, 3], [42, 44, 2.7], [39, 50, 2.4]]), F.gront, { rund: 3 }); hand(u, 38, 51, h, 2.8); } } else { form(u, S([[22, 38, 3], [13, 38, 2.6], [10, 29, 2.4]]), F.gront, { rund: 3 }); form(u, S([[37, 38, 3], [46, 36, 2.6], [49, 27, 2.4]]), F.gront, { rund: 3 }); [[10, 25, -1], [49, 23, 1]].forEach(([x, y]) => { hand(u, x, y, h, 2.8); [-2, 0, 2].forEach(d => { u.flate(x + d, y - 5, 1, 3, h[5]); u.p(x + d, y - 6, INK); }); }); }
    form(u, K([[18, 20], [20, 11], [30, 8], [40, 11], [42, 20], [39, 29], [30, 33], [21, 29]]), h, { rund: 10, lys: 0.06 }); form(u, [E(17.5, 21, 2.6, 3.4), E(42.5, 21, 2.6, 3.4)], h, { rund: 3 });
    form(u, K([[17, 16], [15, 8], [20, 9], [19, 2], [26, 6], [29, 0], [33, 5], [40, 1], [39, 7], [46, 8], [42, 17], [37, 11], [30, 13], [25, 10], [20, 17]]), F.bark, { rund: 5, lys: 0.1, tekst: (x, y) => Math.sin(x * 0.9 + y * 0.8) > 0.55 ? 0.15 : 0 });
    [[23, 20], [36, 20]].forEach(([x, y]) => { u.mal(E(x, y, 6.6, 6.2), INK); u.mal(E(x, y, 5.6, 5.2), '#d6f2f2'); u.mal(E(x, y, 4.6, 4.4), W); if (UTT.lukk) { u.mal(E(x, y, 4.6, 4.4), h[4]); strek(u, [[x - 3, y], [x - 1, y + 1], [x + 1, y + 1], [x + 3, y]], '#1d1220'); return; } u.mal(E(x + 0.5, y + 0.5, 1.8, 2), '#1d1220'); u.p(x, y, W); strek(u, [[x - 4, y - 1], [x - 2, y - 3]], '#a9e2ee'); }); u.flate(29, 19, 2, 2, INK); strek(u, [[19, 11], [24, 12]], F.bark[1]); strek(u, [[35, 12], [40, 11]], F.bark[1]);
    [[27, 26], [32, 26], [25, 27], [34, 27]].forEach(([x, y]) => u.p(x, y, h[2])); if (o.ro) strek(u, [[28, 28], [30, 29], [32, 28]], '#5a2327'); else { u.mal(E(30, 29, 2.8, 2), '#4c1823'); u.flate(29, 28, 3, 1, W); } munn(u, 30, 29, 3, 2.4);
    form(u, S([[21, 33, 3], [30, 36, 3.4], [39, 33, 3]]), F.gul, { rund: 3, tekst: x => (x >> 2) % 2 ? -0.24 : 0 }); if (o.ro) armen(u, 37, 38, 3, F.gront, h); else [[14, 14], [6, 18], [54, 14], [46, 9], [3, 28], [56, 24]].forEach(([x, y]) => { u.flate(x, y, 2, 2, F.puss[5]); u.p(x + 1, y + 1, F.jord[4]); }); kontur(u); }),
  // Ada: gammel sjømann, gretten og stillferdig. Sitter på en kasse i gul regnfrakk og tåler ikke bråk ved vannet
  ada: (o = {}) => ny(60, 76, u => { const h = F.hudC;
    if (o.sitt !== false) { u.flate(12, 53, 26, 19, INK); [0, 1, 2].forEach(i => planke(u, 13, 54 + i * 6, 24, 5, F.graatre, i + 2, { spiker: 1 })); }
    stovel(u, 41, 69, F.gront); stovel(u, 34, 70, F.gront); form(u, [S([[27, 53, 5], [38, 54, 4.4], [41, 61, 3.6]])], F.bla, { rund: 5 });
    form(u, K([[17, 38], [25, 32], [36, 34], [40, 42], [41, 55], [28, 58], [14, 56]]), F.gul, { rund: 9, tekst: (x, y) => Math.sin(x * 0.5 + y * 0.15) > 0.85 ? -0.14 : 0 }); strek(u, [[33, 37], [35, 56]], F.gul[1]); [41, 46, 51].forEach(y => { u.flate(30, y, 3, 2, F.bark[2]); u.p(30, y, F.bark[5]); });
    form(u, [S([[18, 28, 3.6], [15, 36, 3.2], [16, 44, 2.8], [14, 49, 1.6]])], F.hvit, { rund: 4, tekst: (x, y) => (x + y) % 5 < 2 ? -0.18 : 0 }); u.flate(13, 45, 5, 2, F.rod[4]);
    form(u, K([[19, 21], [22, 12], [31, 10], [40, 13], [41, 22], [38, 30], [30, 33], [21, 29]]), h, { rund: 9, lys: 0.02 }); form(u, K([[18, 24], [17, 14], [24, 11], [24, 17], [21, 26]]), F.hvit, { rund: 4, tekst: (x, y) => (x + y) % 4 === 0 ? -0.15 : 0 });
    // tunge lokk, buskete bryn, krokete nese og munn på skrå
    oye(u, 26, 18, { iris: '#5a8aa0', lokk: 2, hud: h[3] }); oye(u, 35, 18, { iris: '#5a8aa0', lokk: 1, hud: h[3] }); form(u, [S([[25, 17, 1.2], [30, 18.5, 1.3]]), S([[35, 18, 1.3], [40, 15.5, 1.2]])], F.hvit, { rund: 2, kant: null }); form(u, K([[32, 19], [36, 24], [35, 26], [31, 25]]), h, { rund: 3, lys: 0.1 }); strek(u, [[28, 29], [32, 28], [36, 29], [37, 30]], '#5a2327'); [[24, 24, 26, 25], [37, 25, 39, 24], [25, 27, 26, 29]].forEach(([a, b, c_, d]) => strek(u, [[a, b], [c_, d]], h[2])); 
    form(u, K([[10, 19], [18, 12], [31, 10], [43, 13], [50, 17], [40, 17], [30, 15], [19, 18]]), F.gul, { rund: 4 }); form(u, K([[19, 14], [21, 6], [30, 3], [38, 6], [41, 14], [30, 12]]), F.gul, { rund: 6 }); strek(u, [[20, 12], [30, 10], [40, 12]], F.gul[1]);
    munn(u, 32, 29.5, 3.2, 2); if (UTT.arm) { form(u, S([[21, 38, 4.4], [20, 47, 4], [23, 52, 3.4]]), F.gul, { rund: 5 }); hand(u, 24, 54, h, 3); armen(u, 34, 38, 4.2, F.gul, h); kontur(u); return; } form(u, S([[21, 38, 4.4], [24, 47, 4], [34, 46, 3.4]]), F.gul, { rund: 5 }); hand(u, 37, 45, h, 3.2); if (o.sitt !== false) { form(u, S([[28, 49, 1.3], [42, 43, 1.2], [59, 32, 0.9]]), F.tre, { rund: 2 }); form(u, E(41, 47, 2.6), F.messing, { rund: 3 }); } hand(u, 38, 44, h, 2.8); kontur(u); }),
  // Mira: liten, bred og full av sot. Hodelykt, manglende tann og latter. Elsker alt som glitrer
  mira: (o = {}) => ny(66, 76, u => { const h = F.hudE;
    stovel(u, 23, 69, F.bark); stovel(u, 38, 69, F.bark); form(u, [S([[26, 56, 5.6], [23, 62, 4.6]]), S([[36, 56, 5.6], [38, 62, 4.6]])], F.graatre, { rund: 5 });
    form(u, K([[16, 44], [23, 38], [39, 38], [46, 44], [46, 55], [38, 60], [24, 60], [16, 55]]), F.oransje, { rund: 9, lys: -0.08, tekst: (x, y) => stoy(x >> 1, y >> 1, 4) > 0.84 ? -0.22 : 0 }); form(u, P([[22, 45], [40, 45], [41, 60], [21, 60]]), F.graatre, { rund: 5, tekst: (x, y) => stoy(x >> 1, y >> 1, 9) > 0.8 ? -0.18 : 0 }); u.flate(26, 50, 10, 6, F.graatre[2]); u.flate(27, 48, 2, 6, F.jern[6]); u.flate(31, 47, 3, 5, F.gul[4]); u.p(31, 47, W);
    form(u, K([[15, 30], [16, 21], [24, 15], [38, 15], [46, 21], [47, 30], [42, 39], [31, 42], [20, 39]]), h, { rund: 11, lys: 0.06 }); form(u, [E(13.5, 30, 5, 6), E(48.5, 30, 5, 6)], F.svart, { rund: 5, lys: 0.12, tekst: (x, y) => stoy(x >> 1, y >> 1, 3) > 0.5 ? 0.16 : 0 }); [[14, 36], [48, 36]].forEach(([x, y]) => u.flate(x - 1, y - 1, 3, 2, F.gront[5]));
    oye(u, 21, 24, { iris: '#c98a2a', stor: 1 }); oye(u, 36, 24, { iris: '#c98a2a', stor: 1 }); u.p(23, 25, W); u.p(38, 25, W); form(u, E(31, 30.5, 3, 2.2), h, { rund: 3, lys: 0.12 });
    u.mal(K([[22, 32], [31, 34], [40, 32], [38, 37], [31, 39.5], [24, 37]]), '#4c1420'); u.flate(24, 33, 5, 2, W); u.flate(31, 34, 6, 2, W); u.flate(37, 33, 2, 2, W); u.flate(28, 37, 6, 2, '#d8605c'); u.flate(18, 31, 3, 1, h[6]); u.flate(41, 31, 3, 1, h[6]); [[19, 28], [20, 29], [43, 35], [42, 36], [43, 36], [18, 35]].forEach(([x, y]) => u.p(x, y, h[0]));
    form(u, K([[14, 23], [17, 11], [31, 5.4], [45, 11], [48, 23], [31, 19]]), F.messing, { rund: 9, lys: -0.05, tekst: (x, y) => stoy(x >> 1, y >> 1, 2) > 0.88 ? -0.25 : Math.abs(x - 31) < 2 ? 0.12 : 0 }); form(u, K([[11, 23], [31, 17.5], [51, 23], [50, 25.5], [31, 21], [12, 25.5]]), F.messing, { rund: 3 }); u.mal(E(31, 13, 6), INK); form(u, E(31, 13, 5), F.jern, { rund: 3 }); u.mal(E(31, 13, 3.6), '#fff7c0'); u.mal(E(30, 12, 1.6), W);
    form(u, S([[17, 44, 4.6], [10, 50, 4], [15, 55, 3.6]]), F.oransje, { rund: 5, lys: -0.05 }); hand(u, 17, 55, h, 3.8); form(u, S([[45, 44, 4.6], [53, 40, 4], [54, 33, 3.6]]), F.oransje, { rund: 5, lys: -0.05 });
    if (o.malm !== false) { form(u, P([[48, 25], [52, 18], [59, 17], [64, 22], [63, 29], [56, 32], [50, 30]]), F.stein, { rund: 5 }); [[53, 21], [58, 20], [60, 26], [54, 27], [57, 24]].forEach(([x, y]) => { u.flate(x, y, 2, 2, F.kobber[5]); u.p(x, y, W); }); } hand(u, 54, 31, h, 3.8); kontur(u); }),
  // Du: arvingen, med oldemors digre hatt og nøkkelen på ryggen
  deg: () => ny(60, 76, u => { const h = F.hudC;
    form(u, S([[43, 58, 1.8], [44, 30, 1.8]]), F.messing, { rund: 2 }); form(u, [E(39, 26, 5.4, 4.6), E(50, 26, 5.4, 4.6)], F.messing, { rund: 4 }); [39, 50].forEach(x => u.mal(E(x, 26, 2.4, 2), INK)); form(u, P([[44, 52], [50, 52], [50, 58], [47, 58], [47, 56], [44, 56]]), F.messing, { rund: 2 });
    stovel(u, 23, 69, F.bark); stovel(u, 36, 69, F.bark); form(u, [S([[26, 50, 5], [23, 61, 4]]), S([[33, 50, 5], [36, 61, 4]])], F.graatre, { rund: 5 }); form(u, K([[20, 38], [28, 34], [38, 37], [40, 53], [30, 56], [19, 53]]), F.gront, { rund: 8, tekst: (x, y) => x % 5 === 0 ? -0.1 : 0 }); strek(u, [[30, 38], [30, 54]], F.gront[1]); [42, 47].forEach(y => u.flate(31, y, 2, 2, F.messing[5])); u.flate(21, 47, 7, 5, F.gront[2]); u.flate(21, 47, 7, 1, F.gront[5]); u.flate(23, 43, 2, 5, F.jern[6]); u.flate(18, 52, 22, 2, F.bark[2]);
    form(u, S([[20, 40, 4], [15, 47, 3.6], [17, 53, 3]]), F.gront, { rund: 4 }); hand(u, 18, 55, h, 3.2); form(u, S([[38, 40, 4], [42, 45, 3.6], [43, 48, 3]]), F.gront, { rund: 4 }); hand(u, 44, 49, h, 3.2);
    form(u, K([[18, 23], [20, 15], [29, 12], [39, 15], [41, 23], [38, 32], [29, 35], [21, 32]]), h, { rund: 10, lys: 0.06 }); form(u, [K([[18, 18], [23, 16], [21, 24], [18, 30], [15, 27]]), K([[41, 18], [37, 16], [39, 24], [41, 30], [44, 27]])], F.host, { rund: 4, tekst: (x, y) => Math.sin(x * 1.5 + y * 0.4) > 0.5 ? 0.15 : 0 }); oye(u, 24, 22, { iris: '#3f7a5a' }); oye(u, 33, 22, { iris: '#3f7a5a' }); strek(u, [[24, 21], [28, 20]], F.host[1]); strek(u, [[33, 20], [37, 21]], F.host[1]); u.p(30, 27, h[1]); u.p(31, 27, h[2]); strek(u, [[27, 30], [29, 31], [32, 31], [34, 29]], '#5a2327'); u.flate(22, 28, 3, 1, F.rod[5]); u.flate(36, 28, 3, 1, F.rod[5]);
    form(u, S([[20, 35, 2.8], [29, 38, 3.2], [38, 35, 2.8]]), F.rod, { rund: 3 }); form(u, P([[22, 37], [27, 38], [24, 47], [19, 44]]), F.rod, { rund: 3 });
    const straa = (x, y) => (x + y * 2) % 4 === 0 ? -0.16 : (x - y) % 5 === 0 ? 0.12 : 0; form(u, K([[4, 19], [14, 14], [30, 12], [46, 14], [55, 19], [46, 21], [30, 17.5], [13, 21.5]]), F.gul, { rund: 4, tekst: straa }); form(u, K([[17, 15], [19, 6], [29, 2], [39, 5], [42, 15], [30, 13]]), F.gul, { rund: 7, tekst: straa }); strek(u, [[18, 13], [30, 11], [41, 13]], F.rod[3]); strek(u, [[18, 12], [30, 10], [41, 12]], F.rod[4]); form(u, K([[38, 11], [42, 2], [46, 0.6], [44, 8]]), F.bla, { rund: 2 }); kontur(u); }),
};
module.exports = { Bilde, E, P, K, S, F, PI, INK, W, hex, bland, rampe, tone, glass, stoy, mykstoy, ny, form, kontur, speil, planke, ramme, lov, tre, FOLK, oye, UTT, munn, armen, tilfeldig };
if (require.main === module) { // prøveark: node Verktoy/kunst.js <fil>
  const c = new Bilde(420, 210); c.flate(0, 0, 420, 210, F.gress[3]); Object.values(FOLK).forEach((f, i) => c.legg(f(), 4 + i * 68, 6)); [F.lov, F.host, F.rosa].forEach((r, i) => c.legg(tre(r, i + 2), 10 + i * 110, 84)); require('fs').writeFileSync(process.argv[2], c.skala(4).png());
}
