// Gulrot, potet og rug i de samme sju stadiene som kålen: sådd, spire, halvvoksen, nesten moden, moden, stubb og frossen. aker.js legger dem på arket.
// Bare en moden plante har sin egen sterke farge: oransje røtter, hvite blomster med poteter i jorda, og gyllent korn.
//   gulrot<1-7>_<0-2>  potet<1-7>_<0-2>  rug<1-7>_<0-2>
// x, y er midt i planten nede ved jorda. f er hvilken av de tre variantene det er.
'use strict';
const { E, P, K, PI, W, rampe, stoy, form } = require('./kunst.js');
const DILL = rampe('#0d2c30', '#1c6440', '#4aa84c', '#c0ec7c'), OR = rampe('#5a1a1c', '#c04a1c', '#f58a28', '#ffd884'), LOV = rampe('#0c2634', '#1a5444', '#3c8c54', '#a4d87c'), KNOLL = rampe('#4a2a24', '#9a6a3c', '#d8aa64', '#fbe6ac'), KORN = rampe('#5a3018', '#b87420', '#f0b838', '#fff0a4'), GRO = rampe('#12363a', '#2c7a4c', '#74b850', '#d8f08c'), GUL = rampe('#3c4024', '#8c8c38', '#d0c450', '#fbf0a0'), JORD = rampe('#24141c', '#54302a', '#845038', '#b67a50'), DAU = rampe('#241822', '#6a4a40', '#a0805c', '#dcc49a'), SVART = rampe('#16121c', '#3c3230', '#6a5a48', '#a4946c');
const frø = (u, x, y, vin, frofarge, n = 3) => { for (let i = 0; i < n; i++) { const X = x + [-9, 0, 9][i], Y = y + [0, 1, 0][i]; u.mal(E(X, Y, 4.6, 2.8), '#2a1a20'); u.mal(E(X, Y - 0.8, 3.8, 2), '#7a5238'); u.flate(X - 2, Y - 2, 3, 1, vin ? W : '#b98a5a'); u.flate(X - 1, Y - 1, 2, 1, frofarge); } };
// en stilk som bøyer seg: fra x, y til x + dx, y - h
const stilk = (u, x, y, dx, h, r, tykk = 1, mork = 1) => { for (let j = 0; j <= h; j++) { const t = j / h, X = Math.round(x + dx * t * t); u.flate(X, Math.round(y - j), tykk, 1, r[Math.min(5, mork + 1 + Math.round(t * 2))]); } return [x + dx, y - h]; };

// ---------------------------------------------------------------- gulrot
// et fjærete blad: en bøyd stilk med korte, delte flik på begge sider
const dill = (u, x, y, a, l, r, bred = 4.2, heng = 0) => { let px = x, py = y; const n = Math.round(l); for (let j = 0; j <= n; j++) { const t = j / n, X = x + Math.cos(a) * l * t, Y = y + Math.sin(a) * l * t + heng * t * t; u.flate(Math.round(X), Math.round(Y), 1, 1, r[3]);
    if (t > 0.22 && j % 2 === 0) { const w = Math.sin(PI * Math.min(1, (t - 0.12) * 1.06)) * bred + 1; for (const s of [-1, 1]) for (let i = 1; i <= w; i++) { const Xf = Math.round(X - Math.sin(a) * i * s + Math.cos(a) * i * 0.6), Yf = Math.round(Y + Math.cos(a) * i * s + Math.sin(a) * i * 0.6), lys = s * Math.cos(a) < 0 ? 1 : 0; u.p(Xf, Yf, r[Math.min(6, (i > w - 1.4 ? 5 : 3) + lys - (t < 0.4 ? 1 : 0))]); u.p(Xf, Yf + 1, r[lys ? 3 : 2]); } } px = X; py = Y; } return [px, py]; };
const rot = (u, x, y, s) => { u.mal(E(x, y + 1, 5.4 * s, 3), '#24141c'); form(u, K([[x - 4 * s, y - 4 * s], [x, y - 5.6 * s], [x + 4 * s, y - 4 * s], [x + 4.2 * s, y], [x, y + 2], [x - 4.2 * s, y]]), OR, { rund: 4, lys: 0.1, kant: OR[0] }); u.flate(Math.round(x - 2 * s), Math.round(y - 3 * s), 2, 1, OR[6]); u.flate(Math.round(x), Math.round(y - 1 * s), 3, 1, OR[2]); };
function gulrot(u, x, y, t, f, vin) {
  if (t === 1) return frø(u, x, y, vin, '#e8c890');
  if (t === 2) { for (const [a, b] of [[-8, -1], [1, 1], [9, -1]]) for (const s of [-1, 0, 1]) dill(u, x + a, y + b, -PI / 2 + s * 0.6 + (f - 1) * 0.12, s ? 5 : 7, DILL, 1.2); return; }
  const v = (f - 1) * 0.1, plass = [[-8, -1], [8, -1], [0, 2]];
  if (t === 6) { for (const [a, b] of plass) { u.mal(E(x + a, y + b, 5, 3), '#24141c'); u.mal(E(x + a, y + b + 0.6, 3.4, 1.7), '#120a14'); u.flate(x + a - 4, y + b - 3, 3, 1, JORD[5]); } [[-3, -4, 0.3], [7, 3, 2.7], [-11, 3, -0.2]].forEach(([a, b, q], i) => i !== f && dill(u, x + a, y + b, q, 8, i % 2 ? DAU : DILL, 2)); if (f !== 1) { form(u, K([[x + 9, y + 1], [x + 12, y - 1], [x + 14, y + 1], [x + 6, y + 5]]), OR, { rund: 2, lys: 0.1 }); } return; }
  if (t === 7) { for (const [a, b] of plass) { for (const [q, r] of [[-2.5, SVART], [-0.7, DAU], [-1.9, DAU], [-1.2, SVART]]) dill(u, x + a, y + b - 2, q + v, 9, r, 1.4, 7); u.flate(x + a - 2, y + b - 2, 4, 2, OR[2]); u.flate(x + a - 2, y + b - 2, 2, 1, OR[3]); } return; }
  const L = [0, 0, 0, 8, 14, 16][t]; for (const [a, b] of plass) { if (t === 5) rot(u, x + a, y + b, 1); const Y = y + b - (t === 5 ? 5 : 0); for (const [q, l] of [[-2.5, 0.8], [-0.64, 0.8], [-2.05, 0.95], [-1.1, 0.95], [-1.57, 1.05]]) dill(u, x + a, Y, q + v, L * l, DILL, t === 3 ? 1.6 : 3.4, t > 3 ? 2 : 0); if (t === 4) { u.flate(x + a - 2, Y - 1, 5, 2, OR[3]); u.flate(x + a - 1, Y - 1, 2, 1, OR[5]); } }
}

// ---------------------------------------------------------------- potet
const lauv = (u, x, y, r, lys) => { form(u, K([[x - r, y], [x - r * 0.6, y - r * 0.7], [x, y - r * 0.9], [x + r * 0.7, y - r * 0.6], [x + r, y], [x + r * 0.5, y + r * 0.6], [x - r * 0.5, y + r * 0.6]]), LOV, { rund: r * 0.8, lys, kant: LOV[0] }); u.strek([[x - r * 0.5, y + r * 0.2], [x + r * 0.4, y - r * 0.3]], LOV[5]); };
const knoll = (u, x, y, b, h, fro) => { form(u, E(x, y, b, h), KNOLL, { rund: 3, lys: 0.08, kant: KNOLL[0] }); u.p(x - 1, y - 1, KNOLL[6]); if (fro % 2) u.p(x + 1, y, KNOLL[1]); };
const blomst = (u, x, y) => { u.flate(x - 2, y - 1, 5, 3, '#c8b0e8'); u.flate(x - 1, y - 2, 3, 5, '#e6d8fa'); u.flate(x - 1, y - 1, 3, 2, W); u.p(x, y, '#ffb43c'); u.p(x, y - 1, '#ffd870'); };
const haug = (u, x, y, b, h, vin) => { form(u, E(x, y - h * 0.3, b, h), JORD, { rund: 4, lys: vin ? -0.04 : 0.02, kant: null, tekst: (p, q) => (stoy(p >> 1, q >> 1, 5) - 0.5) * 0.3 }); };
function potet(u, x, y, t, f, vin) {
  if (t === 1) return frø(u, x, y, vin, KNOLL[5]);
  if (t === 2) { for (const [a, b] of [[-8, 0], [7, 1]]) { for (const [p, q, r] of [[-3, -5, 3], [3, -5, 3], [0, -8, 3.2]]) lauv(u, x + a + p + (f - 1), y + b + q, r, 0.1); } return; }
  if (t === 6) { u.mal(E(x - 4 + f * 3, y - 2, 6, 2.6), '#24141c'); [[-10, 0, 3.4, 2.6], [8, 1, 3, 2.4], [1, 2, 2.6, 2]].forEach(([a, b, c, d], i) => i !== f && knoll(u, x + a, y + b, c, d, i)); [[-6, -4, 5], [6, -3, -4]].forEach(([a, b, c]) => u.strek([[x + a, y + b], [x + a + c, y + b - 1]], DAU[3])); lauv(u, x + [11, -12, 3][f], y - 2, 3, -0.12); return; }
  if (t === 7) { for (const [i, [a, dx, h]] of [[-5, -8, 8], [-2, -3, 13], [2, 5, 14], [6, 9, 8]].entries()) { const [X, Y] = stilk(u, x + a, y - 1, dx + (f - 1) * 2, h, DAU, 2, 0), s = dx < 0 ? -1 : 1; u.strek([[X, Y], [X + s * 3, Y + 1], [X + s * 4, Y + 5]], DAU[3]); for (const [p, q] of [[s * 4, 5], [s, 2], [-s, 6]]) { u.flate(X + p - 1, Y + q, 3, 3, SVART[(i + q) % 2 ? 3 : 2]); u.flate(X + p, Y + q + 3, 1, 2, SVART[2]); u.flate(X + p - 1, Y + q, 2, 1, DAU[4]); } } return; }
  const G = [0, 0, 0, [[-7, -6, 4.4], [7, -6, 4.4], [0, -10, 5], [-4, -4, 4], [5, -3, 4]], [[-10, -7, 5], [10, -7, 5], [-5, -14, 5.4], [6, -14, 5.4], [0, -9, 6], [-8, -3, 4.6], [8, -3, 4.6], [0, -3, 4.6]], [[-11, -8, 5.2], [11, -8, 5.2], [-6, -16, 5.6], [6, -16, 5.6], [0, -20, 5], [0, -11, 6.4], [-8, -5, 4.6], [8, -5, 4.6]]][t];
  for (const [i, [a, b, r]] of G.entries()) lauv(u, x + a + ((i + f) % 3 - 1), y + b, r, (b < -12 ? 0.12 : b < -6 ? 0.02 : -0.08));
  if (t === 5) { for (const [a, b] of [[-7, -18], [1, -23], [8, -17], [-1, -14]].map(([p, q], i) => [p + (i + f) % 3 - 1, q])) blomst(u, x + a, y + b); for (const [i, [a, b]] of [[-9, 1], [0, 2.5], [8, 1.5]].entries()) knoll(u, x + a + (f - 1), y + b, 3.8, 2.9, i); }
}

potet.under = (u, x, y, t, vin) => { if (t === 2) { haug(u, x - 8, y, 7, 3, vin); haug(u, x + 7, y + 1, 7, 3, vin); } else if (t > 2) haug(u, x, y, 15, 5, vin); };

// ---------------------------------------------------------------- rug
// et aks: korn i par oppover, litt på skrå, med mørk kant så det skiller seg fra dem bak, og snerp som stikker opp på begge sider
const aks = (u, x, y, l, r, s) => { const X = j => Math.round(x + s * (j / l) * (j / l) * 3); for (let j = -1; j <= l; j++) u.flate(X(Math.max(0, j)) - 2, y - j, 5, 1, r[0]);
  for (let j = 0; j < l; j++) { const q = X(j); if (j % 3 === 2) { u.p(q, y - j, r[2]); u.p(q - 2, y - j - 1, r[5]); u.p(q + 2, y - j - 1, r[4]); } else { u.flate(q - 1, y - j, 3, 1, r[4]); u.p(q - 1, y - j, r[j % 3 ? 6 : 5]); u.p(q, y - j, r[3]); } } const q = X(l); u.flate(q, y - l - 2, 1, 3, r[5]); u.p(q - 2, y - l - 1, r[5]); u.p(q + 2, y - l - 1, r[4]); };
const STRAA = [[-14, -2], [-8, -3], [-2, -2], [5, -3], [11, -2], [-11, 1], [-5, 2], [2, 1], [8, 2], [14, 1]];
function rug(u, x, y, t, f, vin) {
  if (t === 1) return frø(u, x, y, vin, '#f8dc80');
  if (t === 6) { for (const [i, [a, b]] of STRAA.entries()) { const h = 5 + (i * 7 + f * 3) % 4; u.flate(x + a, y + b - h, 2, h, KORN[2]); u.flate(x + a, y + b - h, 1, h, KORN[4]); u.flate(x + a, y + b - h, 2, 1, KORN[6]); u.p(x + a + 1, y + b - h, KORN[5]); } [[-9, 4, 9, -1], [2, 0, 8, 2], [-2, 5, 10, 1]].forEach(([a, b, c, d], i) => i !== f && u.strek([[x + a, y + b], [x + a + c, y + b + d]], KORN[5])); return; }
  if (t === 7) { for (const [i, [a, b]] of STRAA.entries()) { const s = (i + f) % 3 ? 1 : -1, l = 11 + i % 4, h = 4 + (i * 5 + f) % 6; for (let j = 0; j <= l; j++) { const q = j / l, Y = y + b - Math.sin(q * PI * 0.62) * h * 1.5; u.flate(Math.round(x + a * 0.75 + s * j), Math.round(Y), 1, 2, DAU[2 + (i + j) % 3]); } if (i % 2) u.strek([[x + a * 0.75 + s * l, y + b - h], [x + a * 0.75 + s * (l + 3), y + b - h + 4]], DAU[4]); } return; }
  const H = [0, 0, 7, 17, 27, 30][t], r = [0, 0, GRO, GRO, GUL, KORN][t]; // de bakerste først
  for (const [i, [a, b]] of STRAA.entries()) { const q = stoy(i, f, 3), h = Math.round(H * ((i < 5 ? 0.92 : 0.58) + q * 0.16)), dx = Math.round((stoy(i, f, 8) - 0.5) * (t < 4 ? 5 : 3)), [X, Y] = stilk(u, x + a, y + b, dx, h, r, t > 2 ? 2 : 1, i < 5 ? 0 : 1);
    if (t === 2) { stilk(u, x + a, y + b, -3, h * 0.7, r, 1, 1); stilk(u, x + a, y + b, 3, h * 0.8, r, 1, 2); continue; }
    if (t === 3 || i % 2) for (const [s, k] of [[-1, 0.45], [1, 0.65]]) for (let j = 0; j < 7; j++) u.p(Math.round(x + a + dx * k * k + s * j * 0.8), Math.round(y + b - h * k - j * 0.9 + j * j * 0.12), r[4 - (j < 2 ? 1 : 0)]);
    if (t > 3) aks(u, X, Y, t === 4 ? 8 : 11, r, (i + f) % 4 ? 1 : -1); }
}

// ---------------------------------------------------------------- ikonene på skjermen, like store som v_kal
const IKON = {
  gulrot: u => { for (const a of [-2.3, -0.85, -1.95, -1.2, -1.57]) dill(u, 19, 22, a, a === -1.57 ? 17 : 15, DILL, 4); form(u, K([[12, 22], [19, 19], [26, 22], [26, 28], [22, 37], [19, 43], [16, 37], [12, 28]]), OR, { rund: 6, lys: 0.06 }); for (const [x, y, b] of [[14, 26, 5], [20, 30, 4], [17, 35, 3]]) u.flate(x, y, b, 1, OR[2]); u.flate(15, 23, 3, 2, OR[6]); },
  potet: u => { for (const [x, y, b, h] of [[12, 34, 9, 7], [27, 35, 8.4, 6.4], [19, 26, 10, 7.4]]) { form(u, E(x, y, b, h), KNOLL, { rund: 7, lys: 0.06 }); u.flate(x - 5, y - 3, 3, 2, KNOLL[6]); for (const [p, q] of [[2, -2], [-1, 2], [5, 1]]) { u.flate(x + p, y + q, 2, 1, KNOLL[1]); u.p(x + p, y + q + 1, KNOLL[5]); } } },
  rug: u => { for (const [x, dx] of [[16, -8], [19, 0], [22, 8]]) { const [X, Y] = stilk(u, x, 43, dx, 22, KORN, 2, 1); for (let j = 0; j < 6; j++) for (const s of [-1, 1]) { const a = -PI / 2 + dx * 0.04, cx = X + 1 + Math.cos(a) * j * 2.7 + s * 2.2, cy = Y + Math.sin(a) * j * 2.7; u.strek([[cx, cy], [cx + s * 3 + dx * 0.2, cy - 6]], KORN[5]); form(u, E(cx, cy, 2.3, 2), KORN, { rund: 2, lys: s < 0 ? 0.14 : -0.04, kant: KORN[1] }); } } form(u, P([[14, 33], [25, 33], [25, 37], [14, 37]]), OR, { rund: 2 }); }
};
module.exports = { AVLINGER: { gulrot, potet, rug }, IKON };
