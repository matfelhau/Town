// Regnskogen: høye trær på brettrøtter med lianer og blomster i kronen, bananplanter og de brede plantene på bunnen. skog.js legger dem på arket
//   trær: jungel0-3, bregnetre0-1, banan0-1 (hele)   store planter: monstera, helikonia
'use strict';
const { E, P, S, F, rampe, mykstoy, ny, form, lov } = require('./kunst.js');
const KANT = '#0a0a1e', JUNGEL = rampe('#06222c', '#0f4840', '#208048', '#70bc44', '#e4f484'), LYSJ = rampe('#0a3030', '#1c6c3c', '#4ca838', '#b0dc48', '#fcfca0'), BARK = rampe('#241824', '#54403c', '#94705c', '#ccac88', '#f0dcb8'), LIAN = rampe('#0a2c2c', '#24643c', '#5ca444', '#b4dc60'), MOSE = rampe('#10382c', '#2c7038', '#70ac3c', '#c8e464'), ORK = rampe('#7c1c5c', '#d43c84', '#fc84b0', '#ffdce8'), ILD = rampe('#7c1420', '#d83024', '#fc7428', '#ffd850'), LYSBARK = rampe('#2c2a34', '#5c5850', '#948c74', '#c4b894', '#e8dcb4');
const s = (u, x, y, f) => u.p(Math.round(x), Math.round(y), f);

// et bredt blad med midtnerve og sidenerver, sett skrått ovenfra. hakk gir flikete kant
const storblad = (u, x0, y0, a, l, b, fall, r, lys, hakk = 0) => { const p = q => { const t = q / l; return [x0 + Math.cos(a) * q, y0 + Math.sin(a) * q + fall * t * t * l]; };
  for (const kant of [0]) for (let q = 0; q <= l; q += 0.5) { const t = q / l, [x, y] = p(q), [x2, y2] = p(q + 1), n = Math.hypot(x2 - x, y2 - y), nx = -(y2 - y) / n, ny_ = (x2 - x) / n, w = b * Math.pow(Math.sin(Math.PI * Math.min(1, 0.08 + t * 0.92)), 0.7) + 0.5;
    for (let k = -w - kant; k <= w + kant; k += 0.5) { const v = Math.abs(k) / w; if (hakk && t > 0.2 && t < 0.86 && v > 0.5 && ((q + v * 5) % hakk) < 1.5) continue; const X = x + nx * k + Math.cos(a) * v * v * b * 0.35, Y = y + ny_ * k; if (kant) { s(u, X, Y, r[0]); continue; }
      const side = ny_ * k < 0 ? 0.9 : -0.6, nerve = ((q * 0.9 - v * 4) % 4 + 4) % 4 < 0.9 ? -0.6 : 0; s(u, X, Y, r[Math.max(0, Math.min(6, Math.round(lys + side + nerve - v * 0.5 + (k * k < 0.7 ? 1.7 : 0))))]); } } };

const jungel = (klase, i) => ny(176, 218, u => { const m = i ? x => 176 - x : x => x, q = a => S(a.map(([x, y, r]) => [m(x), y, r])), TX = 88;
  // stammen står på brettrøtter som går ut som finner
  form(u, [P([[TX - 7, 150], [TX - 10, 178], [TX - 34, 208], [TX - 30, 211], [TX - 4, 200]].map(([x, y]) => [m(x), y])), P([[TX + 7, 146], [TX + 11, 176], [TX + 38, 206], [TX + 33, 211], [TX + 4, 200]].map(([x, y]) => [m(x), y]))], BARK, { rund: 6, lys: -0.12, tekst: (x, y) => Math.sin((x - TX) * 0.9 + y * 0.35 * (x < TX ? 1 : -1)) > 0.6 ? -0.14 : 0 });
  form(u, [q([[TX, 204, 11], [TX - 1, 160, 9], [TX + 2, 110, 8], [TX, 62, 6]]), q([[TX + 1, 112, 5], [TX + 24, 84, 4], [TX + 42, 66, 2.6]]), q([[TX, 98, 5], [TX - 26, 76, 4], [TX - 44, 62, 2.6]]), q([[TX - 2, 206, 7], [TX - 9, 212, 4]])], BARK, { rund: 9, tekst: (x, y) => (Math.sin(x * 1.1 + Math.sin(y * 0.09) * 3) > 0.55 ? -0.15 : 0) + (y < 104 ? -0.2 : 0) + (mykstoy(x / 5, y / 7, 3) > 0.72 ? 0.1 : 0) });
  lov(u, [[m(TX - 6), 186, 7, 6], [m(TX + 5), 136, 5, 7], [m(TX - 26), 203, 8, 4]], MOSE, 5 + i); u.kontur(KANT);
  const krone = [[40, 74, 62, 34, 0], [134, 70, 64, 36, 0], [88, 76, 60, 32, 0], [62, 48, 72, 42, 1], [114, 44, 72, 44, 1], [86, 26, 72, 40, 2]];
  krone.forEach(([x, y, w, h, n], k) => { const l = klase(n > 1 || k === 4 ? LYSJ : JUNGEL, w, h, 301 + k * 9 + i * 17); u.legg(l, m(x) - l.b / 2, y - l.h / 2); });
  // lianer med blad, de henger fra undersiden av kronen
  [[26, 84, 52], [46, 88, 74], [66, 90, 38], [108, 88, 60], [128, 84, 84], [150, 82, 46]].forEach(([x, y, l], k) => { for (let j = 0; j < l; j++) { const X = m(x) + Math.sin(j * 0.07 + k) * 3.4 * (j / l + 0.3), Y = y + j; u.flate(Math.round(X), Y, 2, 1, LIAN[1]); s(u, X, Y, LIAN[3]); if (j % 5 === k % 5) { const d = j % 10 < 5 ? 1 : -1; for (let e = 1; e < 5; e++) { s(u, X + d * e + (d > 0 ? 1 : 0), Y + e * 0.6, LIAN[e < 4 ? 5 : 6]); s(u, X + d * e + (d > 0 ? 1 : 0), Y + e * 0.6 + 1, LIAN[2]); } } } const bx = Math.round(m(x)), by = y + l; if (k % 2) { u.flate(bx - 2, by - 1, 5, 4, ORK[1]); u.flate(bx - 2, by - 2, 4, 3, ORK[4]); u.p(bx, by - 1, F.gul[6]); } });
  [[34, 62], [58, 36], [98, 20], [122, 56], [142, 62], [80, 64]].forEach(([x, y], k) => { const X = Math.round(m(x)); u.flate(X - 2, y, 6, 4, ORK[1]); u.flate(X - 2, y - 1, 5, 3, ORK[3 + k % 2]); u.flate(X, y - 2, 2, 1, ORK[6]); u.p(X, y, F.gul[6]); }); });
// det høyeste treet: slank, lys stamme, og kronen i flate etasjer som en paraply
const paraply = klase => ny(176, 218, u => { const X = 86;
  form(u, [P([[X - 5, 170], [X - 9, 190], [X - 24, 209], [X - 19, 212], [X, 204]]), P([[X + 5, 166], [X + 9, 188], [X + 27, 208], [X + 22, 212], [X, 204]])], LYSBARK, { rund: 5, lys: -0.1 });
  form(u, [S([[X, 206, 8], [X - 1, 160, 6], [X + 2, 100, 5.4], [X + 1, 40, 4]]), S([[X + 1, 100, 3.6], [X + 22, 84, 2.8], [X + 46, 78, 1.8]]), S([[X + 1, 84, 3.4], [X - 24, 68, 2.6], [X - 48, 62, 1.6]]), S([[X + 1, 60, 3], [X + 24, 46, 2.2], [X + 44, 42, 1.4]])], LYSBARK, { rund: 7, tekst: (x, y) => (Math.round(y + Math.sin(x * 0.5) * 1.5) % 13 < 1.5 ? -0.16 : 0) + (mykstoy(x / 4, y / 9, 8) > 0.7 ? -0.12 : 0) });
  lov(u, [[X - 3, 192, 6, 5], [X + 3, 150, 4, 6]], MOSE, 9); u.kontur(KANT);
  [[X + 46, 76, 62, 20, 0], [X - 46, 60, 66, 22, 0], [X + 42, 41, 64, 22, 1], [X - 26, 32, 70, 24, 1], [X + 8, 18, 74, 26, 2]].forEach(([x, y, w, h, n], k) => { const l = klase(n > 1 || k === 2 ? LYSJ : JUNGEL, w, h, 411 + k * 13); u.legg(l, x - l.b / 2, y - l.h / 2); });
  hengende(u, [[X - 66, 68, 24], [X - 34, 72, 40], [X + 30, 84, 34], [X + 62, 84, 22]]); });
// kveleren: et tre som står på mange luftrøtter, med lav og bred krone
const kveler = klase => ny(176, 176, u => { const R = [[-3, 0, 9], [-22, 6, 4.4], [18, 5, 5], [-39, 1, 3], [36, 0, 3.2], [8, 8, 4], [-11, 9, 3.6], [51, -4, 2]], X = 88;
  R.forEach(([d, y, r], n) => { const f = 154 + y; form(u, [S([[X + d * 1.12, f, r * 1.15], [X + d * 0.95 + Math.sin(n * 2) * 2, 120, r * 0.8], [X + d * 0.55, 84, r], [X + d * 0.2, 68, r * 1.1]]), S([[X + d * 1.12, f - 1, r * 0.9], [X + d * 1.12 + (d < 0 ? -1 : 1) * (r + 4), f + 3, r * 0.35]])], BARK, { rund: 5, lys: y > 4 ? 0.05 : -0.16, tekst: (x, yy) => Math.sin(x * 1.3 + Math.sin(yy * 0.12 + n) * 3) > 0.55 ? -0.15 : 0 }); });
  lov(u, [[X - 8, 92, 7, 6], [X + 18, 104, 5, 6], [X - 23, 148, 6, 4]], MOSE, 12); u.kontur(KANT);
  [[34, 66, 60, 36, 0], [142, 64, 60, 36, 0], [88, 70, 72, 34, 0], [58, 42, 74, 40, 1], [120, 40, 74, 40, 1], [90, 24, 76, 38, 2]].forEach(([x, y, w, h, n], k) => { const l = klase(n > 1 || k === 3 ? LYSJ : JUNGEL, w, h, 517 + k * 11); u.legg(l, x - l.b / 2, y - l.h / 2); });
  hengende(u, [[20, 76, 40], [40, 80, 58], [136, 80, 52], [156, 74, 34]]);
  [[50, 34], [104, 18], [132, 48], [76, 54], [28, 62]].forEach(([x, y], k) => { u.flate(x - 2, y, 6, 4, ILD[1]); u.flate(x - 2, y - 1, 5, 3, ILD[3 + k % 2]); u.p(x, y - 1, ILD[6]); }); });
const hengende = (u, L) => L.forEach(([x, y, l], k) => { for (let j = 0; j < l; j++) { const X = x + Math.sin(j * 0.07 + k) * 3.4 * (j / l + 0.3), Y = y + j; u.flate(Math.round(X), Y, 2, 1, LIAN[1]); s(u, X, Y, LIAN[3]); if (j % 5 === k % 5) { const d = j % 10 < 5 ? 1 : -1; for (let e = 1; e < 5; e++) { s(u, X + d * e + (d > 0 ? 1 : 0), Y + e * 0.6, LIAN[e < 4 ? 5 : 6]); s(u, X + d * e + (d > 0 ? 1 : 0), Y + e * 0.6 + 1, LIAN[2]); } } } });
// bregnetre: lodden, mørk stamme og en rosett av fjærblad som bøyer seg ned
const bregnetre = i => ny(132, i ? 98 : 126, u => { const X = 66, B = u.h - 8, H = i ? 44 : 46, fjaer = (a, l, fall, L) => { const p = q => { const t = q / l; return [X + Math.cos(a) * q, H + Math.sin(a) * q + fall * t * t * l]; };
    for (let q = 2; q <= l; q += 2) { const t = q / l, [x, y] = p(q), [x2, y2] = p(q + 1), n = Math.hypot(x2 - x, y2 - y), dx = (x2 - x) / n, dy = (y2 - y) / n, w = 7 * Math.pow(Math.sin(Math.PI * Math.min(1, 0.12 + t * 0.86)), 0.8) + 1; for (const d of [-1, 1]) for (let k = 0; k < w; k += 0.5) { const v = k / w; s(u, x - dy * d * k + dx * k * 0.55, y + dx * d * k + dy * k * 0.55 + v * v * 2.5, JUNGEL[Math.max(0, Math.min(6, Math.round(L + (dx * d < 0 ? 0.8 : -0.5) - v * 0.8 + ((q >> 1) % 2 ? 0.5 : -0.3))))]); } }
    for (let q = 0; q < l; q += 0.5) { const [x, y] = p(q); s(u, x, y, LYSJ[5]); } };
  [[-2.9, 50, 0.7, 1.2], [-0.24, 50, 0.7, 1.1]].forEach(b => fjaer(...b)); form(u, S([[X, B, 7], [X - 1, (B + H) / 2, 4.6], [X, H, 4]]), rampe('#1c1420', '#443028', '#7c5838', '#b48c58'), { rund: 5, tekst: (x, y) => (Math.round(y + Math.abs(x - X) * 0.8) % 6 < 2 ? -0.22 : 0.04) });
  [[-2.55, 54, 0.62, 2], [-0.6, 54, 0.62, 1.8], [-2.15, 50, 0.34, 2.8], [-0.98, 50, 0.34, 2.6], [2.8, 38, 0.8, 1.8], [0.34, 38, 0.8, 1.6], [-1.57, 40, 0.05, 3.4]].forEach(b => fjaer(...b)); lov(u, [[X - 6, B - 1, 7, 4], [X + 7, B, 6, 3]], MOSE, 21 + i); u.kontur(KANT); });
const banan = i => ny(150, 134, u => { const B = 126, X = 75, k = i ? 0.8 : 1, H = i ? 80 : 66; form(u, S([[X, B, 6], [X + 1, (B + H) / 2, 5], [X, H, 3.6]]), rampe('#2c3c24', '#687c38', '#acb450', '#e8e494'), { rund: 5, tekst: (x, y) => Math.sin(x * 1.4 + y * 0.1) > 0.5 ? -0.13 : (Math.round(y) % 17 < 2 ? -0.2 : 0) }); u.kontur(KANT);
  [[-2.7, 46, 9, 0.55, 2], [-0.4, 47, 9, 0.6, 2], [-1.95, 44, 9, 0.12, 2.6], [-1.1, 46, 9, 0.14, 2.8], [-2.95, 40, 9, 1, 2.4], [-0.1, 42, 9, 0.95, 2.6], [-1.57, 38, 8, -0.1, 3.6]].forEach(([a, l, b, f, L]) => storblad(u, X, H + 2, a, l * k, b * k, f, LYSJ, L, 11));
  if (!i) { for (let r = 0; r < 4; r++) for (let q = -2; q < 3; q++) { const x = X + 14 + q * 3 + r * 0.5, y = H + 14 + r * 6 + Math.abs(q); u.flate(Math.round(x), Math.round(y), 3, 6, F.gul[1]); u.flate(Math.round(x), Math.round(y), 2, 5, F.gul[4]); u.p(Math.round(x), Math.round(y) + 1, F.gul[6]); } form(u, E(X + 15, H + 42, 4, 6), ORK, { rund: 4, lys: -0.15 }); } [[-2.6, 15, 4, 0.5, 1.6], [-0.5, 17, 4, 0.5, 1.4], [-2.0, 19, 4, 0.1, 2.2], [-1.05, 14, 4, 0.1, 2.4]].forEach(([a, l, b, f, L]) => storblad(u, X, B + 3, a, l, b, f, JUNGEL, L, 0)); u.kontur(KANT); });
const monstera = ny(96, 66, u => { [[-2.85, 34, 11, 0.5, 1.4], [-0.29, 34, 11, 0.5, 1.4], [-2.35, 38, 12, 0.18, 2.2], [-0.79, 38, 12, 0.18, 2.2], [-1.9, 40, 12, 0, 2.8], [-1.24, 40, 12, 0, 3], [-1.57, 27, 11, 0.15, 3.8]].forEach(([a, l, b, f, L]) => storblad(u, 48, 50, a, l, b, f, JUNGEL, L, 8)); u.kontur(KANT); });
// helikonia: brede blad, og røde skjell annenhver gang til hver side
const helikonia = ny(72, 84, u => { [[-2.7, 30, 7, 0.4, 2], [-0.44, 30, 7, 0.4, 2], [-2.05, 36, 7.5, 0.05, 2.6], [-1.1, 36, 7.5, 0.05, 2.8]].forEach(([a, l, b, f, L]) => storblad(u, 36, 76, a, l, b, f, LYSJ, L, 0));
  [[25, 16, -1], [46, 8, 1]].forEach(([x, y, d], n) => { u.strek([[36, 74], [x, y + 36]], LIAN[2]); u.strek([[37, 74], [x + 1, y + 36]], LIAN[4]); u.strek([[x, y + 38], [x, y + 4]], ILD[1]); for (let k = 0; k < 5; k++) { const D = (k % 2 ? 1 : -1) * d, Y = y + 34 - k * 6.4, l = 14 - k * 1.7; form(u, P([[x, Y + 3], [x + D * l, Y - 7 + k * 0.4], [x + D * l * 0.55, Y - 4.5], [x, Y - 3]]), ILD, { rund: 3, lys: 0.06 }); s(u, x + D * l, Y - 7 + k * 0.4, F.gul[6]); s(u, x + D * (l - 1), Y - 6 + k * 0.4, F.gul[5]); } }); u.kontur(KANT); });

function regnskog(legg, klase) {
  // det er varmt i regnskogen, så trærne er grønne også når snøen ligger i flekker på bakken
  const to = (n, u, fx, fy) => { legg(n, u, fx, fy); legg(n + '_v', u, fx, fy); };
  for (const i of [0, 1]) { to('jungel' + i, jungel(klase, i), 88, 206); to('banan' + i, banan(i), 75, 128); }
  to('jungel2', paraply(klase), 86, 206); to('jungel3', kveler(klase), 88, 160); to('bregnetre0', bregnetre(0), 66, 119); to('bregnetre1', bregnetre(1), 66, 91);
  to('monstera', monstera, 48, 56); to('helikonia', helikonia, 36, 78);
}
module.exports = { regnskog };
