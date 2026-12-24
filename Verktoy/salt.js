// Saltsletta: søyler av salt, salthauger, røde urter og flamingoer. skog.js legger dem på arket
//   berg: saltstein0-2   smått: salthaug, urt0-1   fugler: flamingo0-2
'use strict';
const { Bilde, E, K, P, S, rampe, stoy, ny, form } = require('./kunst.js');
const KANT = '#0a0a1e', BLEIK = rampe('#544858', '#948488', '#ccc0b4', '#f8f0e0');
const SALT = rampe('#7c78a4', '#b8b0d0', '#e8e0ec', '#fcfafc', '#ffffff'), SALTR = rampe('#94588c', '#d090b4', '#f4c8d4', '#fff0f0', '#ffffff'), URT = rampe('#4c1438', '#982c50', '#dc505c', '#fc9c84'), FLAM = rampe('#8c2c54', '#e05c80', '#fc98a4', '#ffd4d0', '#fff4f0');
const s = (u, x, y, f) => u.p(Math.round(x), Math.round(y), f);

// saltsletta. Hvite haller av salt, røde urter og flamingoer
const saltstein = i => ny(108, 104, u => { const q = [[[78, 92, 44, 13, 9], [30, 92, 54, 14, -8], [54, 95, 82, 17, 2], [38, 98, 28, 10, -6], [72, 98, 26, 10, 7], [16, 97, 15, 7, -5], [92, 97, 16, 7, 6]], [[34, 94, 38, 15, -9], [72, 95, 60, 15, 7], [52, 97, 42, 12, -2], [86, 98, 20, 9, 8], [22, 98, 14, 8, -5]], [[32, 97, 20, 11, -6], [56, 96, 32, 14, 3], [76, 98, 15, 9, 6]]][i];
  form(u, K([[6, 99], [18, 91], [54, 87], [90, 91], [102, 99], [54, 102]]), SALT, { rund: 7, lys: -0.05, tekst: (x, y) => stoy(x >> 1, y >> 1) > 0.86 ? 0.14 : 0 });
  q.forEach(([x, y, h, b, l], n) => { const R = (n + i) % 3 === 1 ? SALTR : SALT, T = [x + l, y - h], v = h * 0.2, hel = [[x - b * 0.75, y], [x - b + l * 0.8, y - h + v * 1.3], T, [x + b * 0.85 + l * 0.8, y - h + v * 1.7], [x + b * 0.75, y]]; const f = P(hel); // venstre side er lys, midten hvit og høyre side i skygge
    form(u, f, R, { rund: 2, tekst: 0 }); for (let Y = y - h; Y <= y; Y++) for (let X = x - b - 12; X <= x + b + 12; X++) if (f(X, Y)) { const t = (y - Y) / h, m = l * Math.min(0.8, t), a = x - b * 0.32 + m, c = x + b * 0.34 + m, tak = Y < y - h + v * 1.5 + Math.abs(X - x - l) * 0.15; let L = X < a ? 4 : X < c ? 5.4 : 2; if (tak) L = X < x + l ? 6 : 3.2; L -= Math.max(0, 0.28 - t) * 5; if (Math.abs(X - a) < 0.8 || Math.abs(X - c) < 0.8) L = 6; const r = stoy(Math.round((Y + X * 0.5) / 7), n, 5); if (r > 0.76 && Math.abs((Y + X * 0.5) % 7) < 1 && X > a) L -= 1; if (stoy(X >> 1, Y >> 1, 8) > 0.965) L = 6; s(u, X, Y, R[Math.max(0, Math.min(6, Math.round(L)))]); }
    const k = new Bilde(u.b, u.h); for (let Y = 0; Y < u.h; Y++) for (let X = 0; X < u.b; X++) if (!f(X, Y) && (f(X + 1, Y) || f(X - 1, Y) || f(X, Y + 1)) && Y <= y) k.p(X, Y, '#5c5488'); u.legg(k, 0, 0); }); u.kontur('#2c2450'); });
const salthaug = ny(48, 28, u => { form(u, K([[3, 24], [12, 12], [20, 5], [28, 10], [40, 17], [45, 24], [24, 26]]), SALT, { rund: 7, tekst: (x, y) => stoy(x >> 1, y >> 1) > 0.82 ? 0.16 : Math.sin(x * 0.6 + y) > 0.7 ? -0.08 : 0 }); u.kontur('#4c4474'); });
const urt = i => ny(48, 34, u => { for (let k = 0; k < 30; k++) { const a = -Math.PI * (0.08 + stoy(k, i, 1) * 0.84), l = 11 + stoy(k, i, 2) * 15; for (let q = 0; q < l; q++) { const t = q / l, x = 24 + Math.cos(a) * q, y = 31 + Math.sin(a) * q - Math.sin(t * 2) * 2; s(u, x + 1, y, URT[0]); s(u, x, y, URT[Math.min(6, 1 + Math.round(t * 3 + stoy(k, 4) * 1.5))]); if (q % 4 === 3 && t > 0.3) { s(u, x - 1, y - 1, URT[5]); s(u, x + 1, y - 2, URT[4]); } } } u.kontur(KANT); });
const flamingo = i => ny(54, 72, u => { const B = 62; [[25, 0], [30, i === 1 ? 1 : 0]].forEach(([x, loft]) => { for (let y = 38; y < B - loft * 13; y++) { u.flate(x + (y > 50 ? 1 : 0), y, 2, 1, FLAM[y > 48 && y < 52 ? 1 : 2]); } if (loft) u.strek([[x + 1, 49], [x - 6, 53]], FLAM[2]); else u.flate(x - 1, B, 5, 1, FLAM[1]); });
  form(u, K([[8, 30], [14, 22], [28, 19], [39, 25], [38, 36], [26, 42], [14, 38]]), FLAM, { rund: 8, tekst: (x, y) => Math.sin(x * 0.7 + y * 0.9) > 0.55 && x < 32 ? -0.12 : 0 }); form(u, K([[4, 33], [12, 27], [24, 26], [30, 31], [20, 37], [10, 37]]), FLAM, { rund: 5, lys: -0.12, tekst: (x, y) => Math.sin(x * 1.1) > 0.4 ? -0.14 : 0 });
  if (i !== 2) { form(u, S([[36, 28, 4], [43, 24, 2.6], [41, 15, 2.3], [36, 9, 2.4], [40, 5, 2.6]]), FLAM, { rund: 3 }); form(u, E(42, 6, 4.4, 3.6), FLAM, { rund: 4, lys: 0.06 }); u.flate(45, 6, 4, 3, BLEIK[6]); u.flate(47, 8, 3, 4, KANT); u.p(43, 5, KANT); } else { form(u, S([[36, 29, 4], [44, 32, 2.6], [46, 44, 2.3], [42, 54, 2.4]]), FLAM, { rund: 3 }); form(u, E(41, 57, 3.8, 4), FLAM, { rund: 4, lys: 0.06 }); u.flate(37, 59, 4, 3, BLEIK[6]); u.flate(35, 60, 3, 3, KANT); u.p(41, 56, KANT); } u.kontur(KANT); });

function salt(legg) {
  const to = (n, u, fx, fy) => { legg(n, u, fx, fy); legg(n + '_v', u, fx, fy); }; // saltet er like hvitt om vinteren
  for (const i of [0, 1, 2]) { to('saltstein' + i, saltstein(i), 54, 98); to('flamingo' + i, flamingo(i), 28, 62); }
  for (const i of [0, 1]) to('urt' + i, urt(i), 24, 31); to('salthaug', salthaug, 24, 24);
}
module.exports = { salt };
