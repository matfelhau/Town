// Kildelandet: terrasser av kalk med varmt vann, geysirer, svovel, bleike døde trær og okergress. skog.js legger dem på arket
//   trær: bleiktre0-4, salttre0-4 til saltsletta og dodtre2-4 til askelandet (hele)   berg: terrasse0-1, basseng, geysir og strålen fra den   smått: svovel, okergress, vindfall
'use strict';
const { K, P, S, W, rampe, stoy, mykstoy, ny, form } = require('./kunst.js'), { topp, hauger, kopi } = require('./vinter.js');
const KANT = '#0a0a1e'; const SINTER = rampe('#745c5c', '#b8947c', '#e4ccac', '#fbf0d8', '#ffffff'), TURKIS = rampe('#0c4c7c', '#1490b0', '#4cd0cc', '#b0f8e4', '#ffffff'), OKER = rampe('#8c3c1c', '#cc6c1c', '#f0a42c', '#fce070'), SVOVEL = rampe('#806414', '#c8a81c', '#f4e03c', '#fffcb0'), BLEIK = rampe('#544858', '#948488', '#ccc0b4', '#f8f0e0'), SALT = rampe('#94588c', '#c8a0c0', '#eedce6', '#fff8fa', '#ffffff'), KULL = rampe('#120c1e', '#30263e', '#584a66', '#8c7c98'), GLOD = ['#a8301c', '#ff6a1e', '#ffb838'];
const s = (u, x, y, f) => u.p(Math.round(x), Math.round(y), f);

// kildelandet. En terrasse er bassenger i trapp. Vannet renner over kanten og legger igjen kalk som dryppstein
const terrasse = i => ny(148, 112, u => { const T = i === 2 ? [[74, 92, 46, 15, 9]] : i ? [[74, 86, 66, 21, 16], [58, 62, 40, 14, 17], [66, 40, 22, 8, 15]] : [[74, 88, 68, 20, 14], [88, 68, 46, 15, 15], [70, 48, 32, 11, 14], [84, 28, 17, 6.6, 14]];
  T.forEach(([x, y, a, b, h], n) => { const bol = v => 1 + 0.07 * Math.sin(v * 5 + n * 2) + 0.045 * Math.sin(v * 9 + n), fot = (X, Y, m = 0) => { const v = Math.atan2((Y - y) / b, (X - x) / a), r = Math.hypot((X - x) / (a - m), (Y - y) / (b - m * 0.6)); return r < bol(v); };
    form(u, (X, Y) => { for (let k = 0; k <= h; k += 2) if (fot(X, Y - k)) return true; return false; }, SINTER, { rund: 8, tekst: (X, Y) => { const d = Math.sin(X * 0.75 + Math.sin(X * 0.21 + n) * 2.5); return (d > 0.35 ? 0.12 : d < -0.55 ? -0.2 : -0.04) + (mykstoy(X / 9, Y / 14, 7 + n) > 0.58 ? -0.12 : 0); } });
    // okerstriper der det varme vannet renner over
    for (let X = 0; X < u.b; X++) for (let Y = 0; Y < u.h; Y++) if (fot(X, Y)) { const inn = fot(X, Y, 3.2), inn2 = fot(X, Y, 6), v = mykstoy(X / 10, Y / 4, 30 + n), dyp = 1 - Math.hypot((X - x) / a, (Y - y) / b); if (!inn) u.p(X, Y, SINTER[Y < y ? 4 : 6]); else if (!inn2) u.p(X, Y, TURKIS[Y < y ? 3 : 5]); else u.p(X, Y, TURKIS[Math.max(1, Math.min(6, Math.round(4.1 - dyp * 3.4 + (v > 0.68 ? 1 : 0))))]); }
    for (let q = 0; q < 5; q++) { const v = 0.5 + stoy(q, n, i + 3) * 2.2, X0 = Math.round(x + Math.cos(v) * a * bol(v)), Y0 = Math.round(y + Math.sin(v) * b * bol(v)), w = 2 + Math.floor(stoy(q, n, 5) * 4); for (let e = 0; e < w; e++) for (let k = 0; k < h * (0.7 + stoy(q, e, n) * 0.4); k++) if (u.a(X0 + e, Y0 + k)) u.p(X0 + e, Y0 + k, q % 2 ? TURKIS[e ? 5 : 4] : OKER[(k + e) % 5 ? 4 : 5]); }
    [[-0.3, -0.25, 0.3], [0.2, 0.2, 0.24]].forEach(([p, r, l]) => { for (let e = 0; e < a * l; e++) u.p(Math.round(x + p * a + e), Math.round(y + r * b), W); }); }); u.kontur(KANT); });
const geysir = ny(84, 136, u => { form(u, K([[8, 128], [24, 116], [32, 104], [52, 104], [60, 116], [76, 128], [42, 133]]), SINTER, { rund: 8, tekst: (x, y) => (Math.sin(y * 0.9 + Math.sin(x * 0.3)) > 0.5 ? -0.14 : 0) }); for (let x = 34; x < 51; x++) u.p(x, 105 + (x % 3 ? 0 : 1), TURKIS[4]); [[26, 118, 12], [54, 118, 12], [40, 112, 15]].forEach(([x, y, l], n) => { for (let k = 0; k < l; k++) for (let e = 0; e < 3; e++) u.p(x + e + (n - 0.5) * 0.1 * k, y + k, OKER[3 + (k + e) % 2]); }); });
const straale = ny(84, 136, u => { for (let k = 0; k < 90; k++) { const t = stoy(k, 2), v = (stoy(k, 3) - 0.5), y = 112 - t * 66; u.flate(Math.round(42 + v * (4 + t * 15)), Math.round(y), 2, 5, TURKIS[4 + Math.floor(stoy(k, 4) * 3)]); } form(u, S([[42, 112, 3.6], [42, 84, 3], [43, 58, 2.4]]), TURKIS, { rund: 4, lys: 0.25, kant: null }); });
// Døde trær i fem former. Hver gren er punkter med x, y og tykkelse, fra stammen og utover
const FORMER = [
  [[[33, 90, 6], [31, 66, 4.6], [34, 44, 3.4], [31, 12, 1.4]], [[32, 60, 2.8], [17, 46, 2], [10, 27, 1.1]], [[34, 48, 2.6], [48, 36, 1.8], [55, 17, 1]], [[18, 47, 1.6], [8, 46, 0.9]], [[33, 32, 1.7], [43, 20, 0.9]]], // rank, med greiner til begge sider
  [[[22, 90, 6.4], [25, 72, 5], [34, 54, 4], [47, 40, 2.8], [62, 34, 1.3]], [[28, 64, 2.8], [30, 44, 2], [42, 26, 1.1]], [[38, 50, 2.2], [55, 52, 1.5], [64, 47, 0.9]], [[46, 41, 1.8], [54, 27, 1], [63, 22, 0.8]], [[31, 42, 1.4], [27, 31, 0.8]]], // bøyd av vinden
  [[[34, 90, 8.4], [33, 70, 7], [35, 50, 5.8], [34, 42, 5.4]], [[37, 62, 3], [51, 53, 2.2], [56, 40, 1.2]], [[52, 52, 1.5], [62, 53, 0.8]], [[29, 70, 2.4], [19, 65, 1.5], [15, 57, 0.9]]], // en tykk, knekt stamme
  [[[31, 90, 6.6], [28, 74, 5], [18, 58, 3.6], [12, 38, 2.2], [15, 24, 1]], [[31, 78, 4.6], [42, 62, 3.4], [51, 44, 2.2], [50, 28, 1]], [[19, 58, 2.2], [29, 44, 1.6], [30, 28, 0.9]], [[13, 42, 1.6], [4, 33, 0.9]], [[50, 47, 1.7], [61, 38, 0.9]], [[43, 60, 1.8], [40, 48, 0.9]]], // to stammer fra samme rot
  [[[32, 90, 4.2], [34, 70, 3], [32, 50, 2.2], [35, 30, 1.1]], [[33, 62, 1.7], [44, 50, 0.9]], [[32, 54, 1.6], [21, 44, 0.9]], [[33, 42, 1.3], [41, 32, 0.8]]], // ung og tynn
];
const dodt = (i, salt, kull) => ny(68, 98, u => { const G = FORMER[i], x = G[0][0][0], T = kull ? KULL : BLEIK;
  form(u, [...G.map(q => S(q)), S([[x - 2, 88, 3], [x - 13, 92, 1.4]]), S([[x + 3, 88, 3], [x + 14, 92, 1.4]])], T, { rund: 5, lys: salt ? 0.06 : 0, tekst: (a, c) => (Math.sin(a * 1.5 + Math.sin(c * 0.2 + i) * 2) > 0.5 ? -0.16 : 0) + (c > 80 ? 0.1 : 0) });
  // kvister ytterst på hver gren, så trærne ikke ser ut som knagger
  G.forEach((q, n) => { if (i === 2 && !n) return; const [a, c] = q[q.length - 1], [d, e] = q[q.length - 2], l = Math.hypot(a - d, c - e) || 1, X = (a - d) / l, Y = (c - e) / l, t = 5 + Math.round(stoy(n, i, 4) * 4), v = stoy(n, i, 5) > 0.5 ? 0.6 : -0.6; for (const w of [v, -v * 0.5]) u.strek([[a, c], [a + (X - Y * w) * t, c + (Y + X * w) * t]].map(p => p.map(Math.round)), T[w === v ? 4 : 3]); });
  if (i === 2) { form(u, P([[29, 44], [28, 35], [31, 40], [33, 30], [36, 39], [39, 34], [40, 45]]), T, { rund: 3, lys: 0.12 }); u.strek([[33, 48], [34, 60]], T[1]); u.strek([[34, 48], [35, 57]], T[0]); }
  if (salt) { // saltet legger seg oppå greinene og rundt rota
    const k = kopi(u); for (let X = 0; X < u.b; X++) for (let Y = 1; Y < 86; Y++) if (k.a(X, Y) && !k.a(X, Y - 1) && mykstoy(X / 5, Y / 6, 11 + i) > 0.46) { const h = 1 + Math.round(stoy(X >> 1, Y >> 2, i) * 1.6); for (let e = 0; e < h + 1; e++) u.p(X, Y + e - 1, SALT[e ? 5 - (e === h ? 2 : 0) : 6]); }
    const h = [[15, 13], [10, 17], [16, 15], [17, 12], [9, 10]][i]; form(u, K([[x - h[0], 94], [x - h[0] * 0.6, 90 - i % 2], [x - 2, 92], [x + h[1] * 0.45, 89 + i % 3], [x + h[1], 94], [x, 96]]), SALT, { rund: 4, lys: 0.02, tekst: (a, c) => stoy(a >> 1, c >> 1) > 0.84 ? 0.14 : 0 });
  }
  if (kull) for (const [q, a, b] of i === 3 ? [[0, 66, 88], [1, 58, 72]] : [[0, 62, 88]]) for (let y = a; y < b; y++) { // litt glo igjen i sprekkene i barken
    const n = G[q].findIndex(p => p[1] <= y), [A, B] = [G[q][Math.max(0, n - 1)], G[q][Math.max(1, n)]], X = Math.round(A[0] + (B[0] - A[0]) * (y - A[1]) / (B[1] - A[1]) + Math.sin(y * 0.55 + i) * 1.8); if (!u.a(X, y)) continue; u.p(X, y, GLOD[1]); if (y % 3) u.p(X + 1, y, GLOD[y % 2 ? 2 : 0]); }
  u.kontur(KANT); });
const vindfall = ny(104, 44, u => { form(u, [S([[12, 32, 7], [40, 30, 5.4], [72, 27, 3.8], [98, 18, 1.4]]), S([[44, 29, 2.6], [54, 14, 1.8], [52, 5, 1]]), S([[66, 28, 2.2], [78, 36, 1.2]]), S([[12, 32, 4], [5, 22, 2], [3, 14, 1]]), S([[12, 32, 4], [4, 38, 1.6]])], BLEIK, { rund: 5, tekst: (x, y) => Math.sin(y * 1.6 + Math.sin(x * 0.15) * 2) > 0.5 ? -0.16 : 0 }); u.kontur(KANT); });
const svovel = ny(46, 32, u => { form(u, K([[4, 27], [8, 18], [20, 14], [36, 17], [42, 27], [24, 30]]), SINTER, { rund: 6 }); [[13, 22, 9, 4], [23, 24, 16, 5], [32, 23, 10, 4], [18, 25, 7, 3], [28, 26, 8, 3]].forEach(([x, y, h, b], k) => { form(u, P([[x - b, y], [x - b * 0.7, y - h * 0.7], [x + (k % 2 ? 1 : -1), y - h], [x + b * 0.8, y - h * 0.6], [x + b, y]]), SVOVEL, { rund: 3, tekst: X => X > x ? -0.14 : 0.08 }); }); u.kontur(KANT); });
const okergress = ny(44, 32, u => { for (let k = 0; k < 22; k++) { const x = 15 + stoy(k, 2) * 14, l = 14 + stoy(k, 3) * 13, h = (x - 22) * 1.3 + (stoy(k, 5) - 0.5) * 8; for (let q = 0; q < l; q++) { const t = q / l; s(u, x + h * t * t, 29 - q * (1 - t * 0.15), OKER[Math.min(6, Math.round(t * 4.4 + stoy(k, 7) * 1.4))]); } } u.kontur('#4c2414'); });

function kilder(legg) {
  // kalken er varm, så snøen blir bare liggende på trærne
  const to = (n, u, fx, fy, v) => { legg(n, u, fx, fy); legg(n + '_v', v ? hauger(topp(kopi(u), 3, n.length + fx), [[fx, fy + 1, u.b * 0.3, 3]], { ut: 1, fro: 3 }) : u, fx, fy); };
  for (const i of [0, 1]) { to('terrasse' + i, terrasse(i), 74, 104); }
  for (let i = 0; i < FORMER.length; i++) { to('bleiktre' + i, dodt(i), FORMER[i][0][0][0], 92, 1); { const u = dodt(i, 1); legg('salttre' + i, u, FORMER[i][0][0][0], 93); legg('salttre' + i + '_v', topp(kopi(u), 3, 9 + i), FORMER[i][0][0][0], 93); } }
  for (let i = 2; i < FORMER.length; i++) to('dodtre' + i, dodt(i, 0, 1), FORMER[i][0][0][0], 92, 1);
  to('basseng', terrasse(2), 74, 104); to('geysir', geysir, 42, 129); legg('geysirstraale', straale, 42, 112); to('vindfall', vindfall, 50, 38, 1); to('svovel', svovel, 23, 28); to('okergress', okergress, 22, 29);
}
module.exports = { kilder };
