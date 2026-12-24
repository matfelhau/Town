// Åkeren: jord som henger sammen over rutene, gresskant og kål i fem stadier. Brukes av skog.js, og Aakertegn.cpp velger bitene.
// Jorda er malt på en flate på 4 x 2 ruter som går rundt i alle retninger, og er delt i åtte ruter. Derfor passer enhver form og størrelse.
//   jord_<t|n|v><0-7>            tørr, nypløyd eller våt rute. Nummeret er x % 4 + 4 * (y % 2)
//   jordover_<n|v><nsvo><0-7>    den våtere jorda i naboruten siger inn fra den kanten
//   jordkant_<t|n|v><nsvo><0-3>  kanten mot gresset, tegnet på gresset utenfor. Nummeret er x % 4 oppe og nede, y % 2 på sidene
//   jordhj_<t|n|v><0-3>          hjørnet utenfor: nordvest, nordøst, sørvest, sørøst
//   kaal<1-5>_<0-2>              sådd, spire, halvvoksen, nesten moden og moden. Bare moden kål har rosa hode
//   kaal<6-7>_<0-2>              stubben etter innhøstingen, og planten frosten tok
// Alt finnes også med _v for vinteren. Alle jordbitene har fotpunkt midt i ruten.
'use strict';
const { Bilde, E, P, K, F, PI, INK, W, bland, rampe, tone, stoy, mykstoy, ny, form } = require('./kunst.js'); // de andre avlingene er tegnet i avlinger.js
const { AVLINGER, IKON } = require('./avlinger.js');
const T = 32, BR = 128, HO = 64, rund = (a, n) => ((a % n) + n) % n;
const GRESS = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), GRONN = rampe('#0f3040', '#1f6a5c', '#4fae72', '#c8ee9c'), LILLA = rampe('#1c1444', '#54308a', '#b04cae', '#f58cb4', '#ffe2dc'), HALM = rampe('#4a3a3c', '#8a7050', '#c4a870', '#f0e2b4'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), SNO = rampe('#5870b4', '#93abdc', '#cfdef5', '#ffffff');
const farge = (u, x, y) => { const k = (y * u.b + x) * 4; return '#' + [0, 1, 2].map(e => u.d[k + e].toString(16).padStart(2, '0')).join(''); };
const JORD = { t: rampe('#5a322a', '#94593a', '#c98c5a', '#eabf8a'), n: rampe('#24141c', '#54302a', '#845038', '#b67a50'), v: rampe('#140d1c', '#2c1a28', '#4a2e30', '#70493c') };
// støy som går rundt: rutenettet har c x d piksler, og må gå opp i flaten
const ring = (x, y, c, d, fro) => { const n = BR / c, m = HO / d, a = Math.floor(x / c), b = Math.floor(y / d), f = t => t * t * (3 - 2 * t), i = f(x / c - a), j = f(y / d - b), s = (p, q) => stoy(rund(p, n), rund(q, m), fro); return (s(a, b) * (1 - i) + s(a + 1, b) * i) * (1 - j) + (s(a, b + 1) * (1 - i) + s(a + 1, b + 1) * i) * j; };
const grov = (x, y, c, d, fro) => ring(x, y, c, d, fro) * 0.6 + ring(x, y, c / 2, d / 2, fro + 1) * 0.4;

function flate(slag, vin) {
  const u = new Bilde(BR, HO), r = JORD[slag], prikk = (x, y, f) => u.p(rund(Math.round(x), BR), rund(Math.round(y), HO), f), rad = (x, y, b, f) => { for (let i = 0; i < b; i++) prikk(x + i, y, f); };
  for (let y = 0; y < HO; y++) for (let x = 0; x < BR; x++) {
    const s = rund((y + Math.sin(x * 2 * PI / BR) * 1.6 + (grov(x, y, 8, 8, 3) - 0.5) * 5) / (T / 3), 1); // tre furer i hver rute: ryggen øverst, skyggen nederst
    const L = [0.72, 0.8, 0.7, 0.58, 0.48, 0.4, 0.3, 0.16, 0.12, 0.36][Math.floor(s * 10)] + (stoy(x >> 1, y >> 1, 6) - 0.5) * (slag === 'n' ? 0.34 : 0.24); let c = tone(r, L, x, y, 0.3);
    if (vin) { const n = grov(x, y, 8, 4, 21); c = L > 0.74 - n * 0.42 ? tone(SNO, 0.3 + L * 0.72 + (n - 0.5) * 0.3, x, y, 0.2) : bland(c, '#27305e', 0.14); }
    else if (slag === 'v' && L < 0.3) { const g = stoy(x >> 2, y, 12); if (g > 0.84) c = g > 0.96 ? '#a8d4ec' : '#5a7fa8'; }
    u.p(x, y, c);
  }
  if (vin) return u;
  for (let i = 0; i < (slag === 'n' ? 110 : 62); i++) { const x = stoy(i, 31) * BR, y = stoy(i, 32) * HO, b = 2 + i % 3 + (slag === 'n' && i % 4 === 0 ? 1 : 0); rad(x, y, b, r[5]); if (slag === 'n' && i % 4 === 0) rad(x, y - 1, b - 1, r[6]); rad(x, y + 1, b, r[3]); rad(x, y + 2, b, r[1]); if (i % 23 === 0) { rad(x, y, 3, STEIN[4]); rad(x, y + 1, 3, STEIN[3]); prikk(x, y, STEIN[6]); rad(x, y + 2, 3, r[0]); } }
  if (slag === 't') for (let i = 0; i < 17; i++) { let a = stoy(i + 5, 1) * 2 * PI, x = stoy(i, 41) * BR, y = stoy(i, 42) * HO; for (let j = 0; j < 8 + stoy(i, 43) * 9; j++) { x += Math.cos(a); y += Math.sin(a) * 0.8; a += (stoy(j, i + 5, 9) - 0.5) * 1.5; prikk(x, y + 1, r[6]); prikk(x, y, r[0]); } }
  return u;
}

// gresstust med roten i x, y
const tust = (u, x, y, fro, vin) => { if (vin && stoy(fro, 8) > 0.55) return; for (let i = 0; i < 5; i++) { const l = 3 + stoy(i, fro, 2) * 5, h = (stoy(i, fro, 4) - 0.5) * 5; for (let j = 0; j < l; j++) u.p(Math.round(x + (i - 2) * 1.4 + h * (j / l) ** 2), Math.round(y - j), vin ? (j < 2 ? SNO[4] : HALM[Math.min(5, 1 + (j >> 1))]) : GRESS[Math.min(5, 1 + Math.round(j / l * 4))]); } };
const SIDER = { n: [0, -1], s: [0, 1], v: [-1, 0], o: [1, 0] };
// hvor langt jorda når ut over kanten, og hvor langt våt jord siger inn til naboen
const ut = (langs, side) => 1 + 4.4 * ring(langs, side.charCodeAt(0) % 7 * 8, 8, 8, 51), inn = (langs, side) => 1 + 3 * ring(langs, side.charCodeAt(0) % 7 * 8, 16, 8, 61) + 4 * ring(langs, side.charCodeAt(0) % 7 * 8, 4, 8, 62);

function kant(jord, slag, side, i, vin) {
  const [dx, dy] = SIDER[side], M = 10, X = dx ? 0 : i * T, Y = dx ? i * T : 0;
  return ny(T + 2 * M, T + 2 * M, u => {
    for (let l = 0; l < T; l++) { const h = ut((dx ? Y : X) + l, side); for (let d = 0; d < h; d++) { if (d > h - 1 && stoy(l, d, 14 + i) > 0.6) continue; const x = dx ? (dx < 0 ? -1 - d : T + d) : l, y = dx ? l : (dy < 0 ? -1 - d : T + d), c = farge(jord, rund(X + x, BR), rund(Y + y, HO)); u.p(x + M, y + M, d > h - 2 ? (vin ? '#7f93c8' : '#30302a') : vin ? c : bland(c, JORD[slag][0], 0.3)); } }
    for (let q = 0; q < 4; q++) { const t = 1 + stoy(i * 9 + q, 3, 51) * 30, fro = i * 37 + q * 11 + side.charCodeAt(0); if (dx) tust(u, (dx < 0 ? -1 : T + 1) + M, t + M, fro, vin); else tust(u, t + M, (dy < 0 ? 2 : T + 3 + stoy(q, i) * 2) + M, fro, vin); }
  });
}
const hjorne = (jord, slag, i, vin) => ny(T + 12, T + 12, u => { for (let b = 0; b < 5; b++) for (let a = 0; a < 5; a++) { const h = Math.hypot(a + 0.5, b + 0.5); if (h > 3.6 + stoy(a, b, i) * 0.8) continue; const x = i % 2 ? T + a : -1 - a, y = i > 1 ? T + b : -1 - b, c = farge(jord, rund(x, BR), rund(y, HO)); u.p(x + 6, y + 6, h > 2.6 ? (vin ? '#7f93c8' : '#30302a') : vin ? c : bland(c, JORD[slag][0], 0.3)); } });
const over = (jord, side, i) => ny(T, T, u => { const [dx, dy] = SIDER[side], X = i % 4 * T, Y = (i >> 2) * T; for (let l = 0; l < T; l++) { const h = inn((dx ? Y : X) + l, side); for (let d = 0; d < h; d++) { if (d > h - 1.4 && stoy(l, d, 15) > 0.6) continue; const x = dx ? (dx < 0 ? d : T - 1 - d) : l, y = dx ? l : (dy < 0 ? d : T - 1 - d); u.p(x, y, farge(jord, X + x, Y + y)); } } });

// et kålblad: mørk kant bak, krøllete rand, lys midtnerve og to sidenerver
const blad = (u, x, y, a, l, b, lys = 0, KAL = GRONN) => {
  const n = 12, pkt = f => { const q = []; for (let i = 0; i <= n * 2; i++) { const s = i <= n ? 1 : -1, t = (i <= n ? i : n * 2 - i) / n, w = Math.pow(Math.sin(PI * Math.pow(t, 0.62)), 0.75) * b * f * (1 + (i % 2) * 0.16), L = t * l * (f > 1 ? 1.08 : 1); q.push([x + Math.cos(a) * L - Math.sin(a) * w * s, y + (Math.sin(a) * L + Math.cos(a) * w * s) * 0.78]); } return q; }, e = t => [x + Math.cos(a) * l * t, y + Math.sin(a) * l * t * 0.78];
  u.mal(P(pkt(1.22)), KAL[0]); form(u, P(pkt(1)), KAL, { rund: 3, lys, kant: null }); u.strek([e(0.15), e(0.82)], KAL[6]);
  if (b > 4) for (const s of [-1, 1]) { const q = e(0.68); u.strek([e(0.45), [q[0] - Math.sin(a) * b * 0.55 * s, q[1] + Math.cos(a) * b * 0.45 * s]], KAL[4]); }
};
const spirer = (u, x, y, G, visne, f) => [[-7, -1], [8, 1]].forEach(([a, b]) => { const X = x + a + (f === 1 ? 1 : 0), Y = y + b - (f === 2 ? b : 0); u.flate(X - 1, Y - 1, 3, 1, '#4a3028'); u.flate(X, Y - 6, 1, 6, G[4]); for (const e of [-1, 1]) { const Z = Y - 7 - (e > 0 ? 1 : 0) + visne; form(u, K([[X, Z + 2], [X + e * 3, Z - 2], [X + e * 6, Z - 1], [X + e * 3, Z + 2]]), G, { rund: 2, lys: 0.2, kant: null }); u.p(X + e * 3, Z, G[6]); } });
const GUSTEN = rampe('#2a2a2c', '#6a6434', '#a89a4c', '#dccf86'), VISSEN = rampe('#241822', '#6e4c40', '#a8825c', '#e4c898'), STILK = rampe('#2c3428', '#6c8450', '#b4c484', '#f0f0c4');
// kuttet: stubben med de ytterste bladene igjen, og et blad som ble liggende. Frossen: brune og gustne blader som har lagt seg, uten hode
const stubb = (u, x, y, f) => {
  const cy = y - 3, v = [0, 0.3, -0.25][f]; [[-2.75, 9, 2.8], [-0.4, 10, 2.8], [2.75, 11, 3.2], [0.4, 10, 3.2], [1.57, 7, 3]].forEach(([a, l, b], i) => i !== [1, 0, 2][f] && i !== 4 - f && blad(u, x, cy, a + v * 0.5, l, b, -0.04, (i + f) % 3 ? GUSTEN : GRONN));
  u.mal(E(x, cy - 2, 4.6, 4.4), '#16281e'); u.flate(x - 3, cy - 3, 6, 4, STILK[2]); u.flate(x - 3, cy - 3, 2, 4, STILK[3]); u.mal(E(x - 0.5, cy - 3, 3.6, 2.1), STILK[5]); u.mal(E(x - 0.5, cy - 3, 1.8, 1), STILK[3]); };
const frossen = (u, x, y, f) => { const cy = y - 6, v = [-0.2, 0.05, 0.25][f];
  [[-2.3, 0.75, -0.1], [-0.8, 0.8, -0.1], [-1.57, 0.6, 0], [3.0, 1.15, 0], [0.12, 1.2, 0], [2.4, 1.1, 0.12], [0.75, 1.05, 0.12], [1.57, 0.85, 0.22]].forEach(([a, l, h], i) => i !== f && blad(u, x, cy, a + v, 11.5 * l, 3.6, h, (i * 2 + f) % 3 ? VISSEN : GUSTEN)); u.p(x, cy - 1, VISSEN[0]); u.flate(x - 1, cy, 3, 1, VISSEN[1]); };
function kaal(u, x, y, trinn, f, vin) {
  if (trinn > 5) return (trinn === 6 ? stubb : frossen)(u, x, y, f);
  if (trinn === 1) { for (const [a, b] of [[-8, 0], [1, 1], [10, 0]]) { const X = x + a, Y = y + b; u.mal(E(X, Y, 4.6, 2.8), '#2a1a20'); u.mal(E(X, Y - 0.8, 3.8, 2), '#7a5238'); u.flate(X - 2, Y - 2, 3, 1, vin ? W : '#b98a5a'); u.flate(X - 1, Y - 1, 2, 1, '#fff0b8'); } return; }
  if (trinn === 2) return spirer(u, x, y, vin ? HALM : GRESS, vin ? 2 : 0, f);
  const R = [11, 14.5, 16.5][trinn - 3], B = R * (trinn === 3 ? 0.36 : 0.42), cy = y - R * 0.62, v = [-0.16, 0.05, 0.22][f];
  if (trinn === 3) { [[-2.4, 0.95, -0.12], [-0.75, 0.95, -0.12], [-1.57, 1.05, -0.05], [3.05, 1, 0], [0.1, 1, 0], [2.2, 0.85, 0.1], [0.95, 0.85, 0.1], [1.57, 0.7, 0.2]].forEach(([a, l, h]) => blad(u, x, cy + 1, a + v * 1.6, R * l, B, h)); return; }
  [[-2.5, 1, -0.16], [-0.64, 1, -0.16], [3.05, 1.08, -0.05], [0.1, 1.08, -0.05]].forEach(([a, l, h]) => blad(u, x, cy, a + v * 0.5, R * l, B * 1.1, h));
  const h = trinn === 4 ? 6 : 10, ky = cy - h * (trinn === 4 ? 0.25 : 0.42); u.mal(E(x, ky, h + 1, h * 0.94 + 1), trinn === 4 ? GRONN[0] : LILLA[0]);
  form(u, E(x, ky, h, h * 0.94), trinn === 4 ? rampe('#1f4a50', '#3f8a6c', '#94cf88', '#e6f6b4') : LILLA, { rund: h * 0.9, lys: trinn === 5 ? 0.1 : 0, kant: null, tekst: (a, b) => { const X = a - x, Y = b - ky, s = [Math.hypot(X + h * 0.9, Y - h * 0.2) - h * 1.15, Math.hypot(X - h, Y + h * 0.1) - h * 0.95, Math.hypot(X - h * 0.1, Y - h * 1.1) - h].map(Math.abs); return Math.min(...s) < 0.6 ? -0.34 : Math.min(...s.map(q => Math.abs(q - 1.4))) < 0.5 ? 0.12 : 0; } }); // blader som er lagt rundt hverandre
  if (trinn === 5) { u.flate(Math.round(x - h * 0.5), Math.round(ky - h * 0.62), 3, 2, W); u.p(Math.round(x - h * 0.62), Math.round(ky - h * 0.36), LILLA[6]); }
  [[2.45, 0.92, 0.06], [0.7, 0.92, 0.04], [1.57, 0.78, 0.16]].forEach(([a, l, q]) => blad(u, x + Math.cos(a) * R * 0.12, cy + h * 0.24, a + v * 0.4, R * l, B * 0.95, q));
}
// snø på toppen av alt som vender opp, og blekere farger under
const nedsnodd = (u, blek = 0.4) => { const v = new Bilde(u.b, u.h); v.d.set(u.d); for (let x = 0; x < u.b; x++) { let n = 0; for (let y = 1; y < u.h; y++) if (u.a(x, y)) { if (!u.a(x, y - 1)) n = 3 + Math.round(mykstoy(x / 3, 1, 4) * 3); if (n > 0) { v.p(x, y, SNO[n > 1 ? 6 : 4]); n--; continue; } const k = (y * u.b + x) * 4, q = (u.d[k] + u.d[k + 1] + u.d[k + 2]) / 3; [26, 34, 52].forEach((p, e) => { v.d[k + e] = Math.min(255, u.d[k + e] * (0.85 - blek) + q * blek + p); }); } } return v; };

// sommer- og vinterbildet klippes likt, så de har samme mål og fotpunkt. Lufta rundt tas ikke med på arket
const par = (legg, navn, a, b, fx, fy) => { let x0 = a.b, y0 = a.h, x1 = 0, y1 = 0; for (let y = 0; y < a.h; y++) for (let x = 0; x < a.b; x++) if (a.a(x, y) || b.a(x, y)) { x0 = Math.min(x0, x); x1 = Math.max(x1, x + 1); y0 = Math.min(y0, y); y1 = Math.max(y1, y + 1); } for (const [u, s] of [[a, ''], [b, '_v']]) legg(navn + s, ny(x1 - x0, y1 - y0, c => c.legg(u, -x0, -y0)), fx - x0, fy - y0); };
function aker(legg) {
  for (const slag of 'tnv') {
    const jord = [flate(slag, false), flate(slag, true)], begge = (navn, f, fx, fy) => par(legg, navn, f(jord[0], false), f(jord[1], true), fx, fy);
    for (let i = 0; i < 8; i++) begge(`jord_${slag}${i}`, j => ny(T, T, u => { for (let y = 0; y < T; y++) for (let x = 0; x < T; x++) u.p(x, y, farge(j, i % 4 * T + x, (i >> 2) * T + y)); }), 16, 16);
    for (const side of 'nsvo') { for (let i = 0; i < ('ns'.includes(side) ? 4 : 2); i++) begge(`jordkant_${slag}${side}${i}`, (j, vin) => kant(j, slag, side, i, vin), 26, 26); if (slag !== 't') for (let i = 0; i < 8; i++) begge(`jordover_${slag}${side}${i}`, j => over(j, side, i), 16, 16); }
    for (let i = 0; i < 4; i++) begge(`jordhj_${slag}${i}`, (j, vin) => hjorne(j, slag, i, vin), 22, 22);
  }
  const plante = (t, f, vin) => { const u = ny(44, 48, c => { kaal(c, 22, 38, t, f, vin); if (t > 1) c.kontur('#0a1424'); }); return vin && t > 2 ? nedsnodd(u, t === 7 ? 0.05 : 0.4) : u; };
  for (let t = 1; t < 8; t++) for (let f = 0; f < 3; f++) par(legg, `kaal${t}_${f}`, plante(t, f, false), plante(t, f, true), 22, 44);
  const annen = (tegn, t, f, vin) => { const u = ny(56, 64, c => { tegn(c, 28, 54, t, f, vin); if (t > 1) c.kontur('#0a1424'); if (tegn.under) { const p = new Bilde(56, 64); tegn.under(p, 28, 54, t, vin); p.legg(c, 0, 0); c.legg(p, 0, 0); } }); return vin && t > 1 ? nedsnodd(u, t === 7 ? 0.05 : 0.4) : u; };
  for (const [navn, tegn] of Object.entries(AVLINGER)) for (let t = 1; t < 8; t++) for (let f = 0; f < 3; f++) par(legg, `${navn}${t}_${f}`, annen(tegn, t, f, false), annen(tegn, t, f, true), 28, 60);
  for (const [navn, tegn] of Object.entries(IKON)) legg('v_' + navn, ny(38, 46, u => { tegn(u); u.kontur(INK); }), 19, 42);
}
module.exports = { aker };
