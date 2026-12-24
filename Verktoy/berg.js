// Berg som regnes ut av rutene det står på: én sammenhengende formasjon med bratte sider, avsatser, sprekker, årer av malm, gress på toppen og ras ved foten.
// Ingen størrelser er tegnet på forhånd. Tas en rute bort, regnes berget ut på nytt, og bare steinblokkene ved den ruten endrer seg.
// Slik virker det: bakken deles i kantete blokker som alltid ligger på samme sted. Hver blokk får en høyde i trinn, og naboer på samme trinn blir én flate. Så ses høydene skrått ovenfra, som resten av spillet.
'use strict';
const { Bilde, E, P, K, F, INK, W, rampe, tone, stoy, mykstoy, form } = require('./kunst.js');
const R = 32, TRINN = 17, KANT = '#0a0a1e';
const STEIN = rampe('#141731', '#39425f', '#7a879f', '#dce5dc'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c');
// malmen: farge på åren, hvor bred den er, og om den glitrer
const AARE = { jern: [rampe('#3a1420', '#8a3a24', '#d8742c', '#ffc878'), 0.085], kull: [rampe('#05050c', '#0c0d18', '#1a1d30', '#5a688c'), 0.13], krystall: [rampe('#0e3a5c', '#1f86a8', '#5ad8dc', '#e8fffa'), 0.12], gull: [F.messing, 0.03] };
const BLOKK = 17; // så langt er det mellom midten av blokkene
const blokk = (i, j) => [(i + 0.5 + (stoy(i, j, 31) - 0.5) * 0.62 + (j & 1) * 0.3) * BLOKK, (j + 0.5 + (stoy(i, j, 32) - 0.5) * 0.58) * BLOKK * 0.86];

// Med o.klippe blir det i stedet en klippe med den høyden: ruter med berg er landet oppå, og der er bildet gjennomsiktig et stykke inn, så vanlig bakke kan ligge der.
// er(x, y) sier om ruten er berg, og malm(x, y) hvilken malm den har. Svarer med bildet, hvor det ligger, og for hver piksel hvor langt sør den hører til (så folk kan stå foran og bak)
function berg(x0, y0, x1, y1, er, malm = () => 0, o = {}) {
  const ramp = o.stein || STEIN, rest = o.rest || (() => 1), // hvor mye som er igjen i ruten, fra 1 til 0
     HOY = o.hoy || 84, B = (x1 - x0 + 3) * R, H = (y1 - y0 + 3) * R, OX = (x0 - 1) * R, OY = (y0 - 1) * R, u = new Bilde(B, H + HOY), dyp = new Int32Array(B * (H + HOY)).fill(-9999), rad = new Int32Array(B * (H + HOY)).fill(-9999);
  // avstanden inn til nærmeste rute uten berg, og hvor mye berg det er rundt: det første gir trinnene, det andre runder hjørnene
  const inn = (x, y) => { const a = Math.floor(x / R), b = Math.floor(y / R); if (!er(a, b)) return -1; let d = 99; for (let j = -3; j <= 3; j++) for (let i = -3; i <= 3; i++) if (!er(a + i, b + j)) { const X = Math.max((a + i) * R - x, 0, x - (a + i + 1) * R), Y = Math.max((b + j) * R - y, 0, y - (b + j + 1) * R); d = Math.min(d, Math.hypot(X, Y)); } return d; };
  const rundt = (x, y) => { let s = 0, n = 0; for (let k = 0; k < 16; k++) for (const r of [9, 17]) { n++; s += er(Math.floor((x + Math.cos(k * 0.3927) * r) / R), Math.floor((y + Math.sin(k * 0.3927) * r) / R)) ? 1 : 0; } return s / n; };
  const naboer = (a, b) => { let n = 0; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) n += er(a + i, b + j) ? 1 : 0; return n; }; // en enslig stein blir lav
  // en blokk er med når den ligger i en rute med berg og har nok berg rundt seg. Tynne tagger tas bort, og hakk fylles, så foten blir jevn
  const i_ = new Map(), raa = (i, j) => { const n = i * 4096 + j; if (!i_.has(n)) { const [x, y] = blokk(i, j), d = inn(x, y); i_.set(n, d < 0 ? 0 : rundt(x, y)); } return i_.get(n); }, NABO = [[-1, 0], [1, 0], [0, -1], [0, 1], [-1, -1], [1, 1], [1, -1], [-1, 1]];
  const med = (i, j) => { let n = 0; for (const [a, b] of NABO) n += raa(i + a, j + b) > 0.38 ? 1 : 0; return raa(i, j) > 0.38 ? n > 2 || naboer(...blokk(i, j).map(v => Math.floor(v / R))) < 3 : raa(i, j) > 0.2 && n > 4; };
  const minne = new Map(), hoyde = (i, j) => { const n = i * 4096 + j; if (minne.has(n)) return minne.get(n); const [x, y] = blokk(i, j), d = inn(x, y); let h = 0;
    const rom = raa(i, j); if (med(i, j)) { const stor = mykstoy(x / 64, y / 50, 41), v = stoy(i, j, 33); h = 21 + Math.min(d, 80) * 0.8 * (0.35 + stor * 1.1) + (v - 0.5) * 8; h *= Math.min(1.08, 0.4 + rom * 0.85); const m = rest(Math.floor(x / R), Math.floor(y / R)); h *= 0.4 + 0.6 * m; if (naboer(Math.floor(x / R), Math.floor(y / R)) < 3) h = Math.min(h, 25); h = Math.max(m > 0.3 ? 1 : 0, Math.round(h / TRINN)) * TRINN + 7 + Math.round((stoy(i, j, 37) - 0.5) * 5); h = Math.min(h, HOY - 4); if (o.klippe) h = d > 15 + stor * 16 ? o.klippe : Math.round(o.klippe * (0.4 + v * 0.3)); }
    minne.set(n, h); return h; };
  const id = new Int32Array(B * (H + 2)).fill(-1), hh = new Float32Array(B * (H + 2)), bl = [];
  for (let y = 0; y < H; y++) for (let x = 0; x < B; x++) { const X = x + OX + (mykstoy((x + OX) / 5, (y + OY) / 5, 3) - 0.5) * 3, Y = y + OY + (mykstoy((x + OX) / 5, (y + OY) / 5, 4) - 0.5) * 3, j0 = Math.floor(Y / BLOKK / 0.86), i0 = Math.floor(X / BLOKK); let m = 1e9, a = 0, b = 0;
    for (let j = j0 - 2; j <= j0 + 2; j++) for (let i = i0 - 2; i <= i0 + 2; i++) { const [p, q] = blokk(i, j), d = (p - X) ** 2 + ((q - Y) * 1.16) ** 2; if (d < m) { m = d; a = i; b = j; } }
    const h = hoyde(a, b), k = y * B + x; if (!h) continue; id[k] = (a + 2048) * 4096 + b + 2048; const [p, q] = blokk(a, b);
    hh[k] = Math.max(3, h + Math.round((X - p) * (stoy(a, b, 35) - 0.5) * 0.22 + (Y - q) * (stoy(a, b, 36) - 0.65) * 0.3)); } // hver flate heller litt
  const hv = (x, y) => x < 0 || y < 0 || x >= B || y >= H ? 0 : hh[y * B + x], L = new Float32Array(u.b * u.h), farge = new Array(u.b * u.h);
  const sett = (x, s, y, l, r) => { const k = s * B + x, x_ = x + OX; L[k] = l; farge[k] = r; dyp[k] = y; rad[k] = Math.floor(y / R) - (er(Math.floor(x_ / R), Math.floor(y / R)) ? 0 : er(Math.floor(x_ / R), Math.floor(y / R) - 1) ? 1 : 0); }; // rad er raden den tegnes sammen med: det som stikker ut foran ruten sin, hører til den
  const tue = (X, Y) => mykstoy(X / 3.4, Y / 2.6, 23) + mykstoy(X / 1.6, Y / 1.4, 27) * 0.35; // gresset er små tuer med lys fra venstre
  // sprekker og lag i steinen går tvers over blokkene
  const lag = (X, s) => { const t = s + mykstoy(X / 19, s / 30, 7) * 13 + X * 0.16, n = Math.floor(t / 11); return (t - n * 11 < 1.2 && mykstoy(X / 12, n, 8) > 0.38 ? -0.24 : t - n * 11 < 2.4 && mykstoy(X / 12, n, 8) > 0.38 ? 0.1 : 0) + (stoy(n, 3, 9) - 0.5) * 0.1; };
  const aare = (X, Y) => { const m = malm(Math.floor(X / R), Math.floor(Y / R)); if (!m) return null; let n = 0; for (const [a, b] of [[-8, 0], [8, 0], [0, -8], [0, 8]]) n += malm(Math.floor((X + a) / R), Math.floor((Y + b) / R)) === m ? 0.25 : 0; // åren smalner av ut mot vanlig stein
    const v = Math.abs(mykstoy((X * 0.55 + Y) / 15 + 7, (X - Y * 0.55) / 46, 12) * 0.76 + mykstoy(X / 9, Y / 8, 13) * 0.24 - 0.5); const br = AARE[m][1] * n * n; return v < br ? [AARE[m][0], v / br] : null; };
  for (let x = 0; x < B; x++) for (let y = 0; y < H; y++) { const h = hv(x, y); if (!h) continue; const X = x + OX, Y = y + OY, n = hv(x, y + 1), s0 = Math.round(y - h) + HOY, i = id[y * B + x], v = stoy(i >> 12, i & 4095, 34);
    // oversiden: lys mot venstre, mørk inntil det som er høyere, og en lys kant der den ender
 if (o.klippe && h - n < 9 && inn(X, Y) > 23 + mykstoy(X / 9, Y / 7, 29) * 18) continue; // oppå en klippe ligger vanlig bakke
    { const bak = Math.max(hv(x, y - 1), hv(x, y - 3) - 2) - h, vest = hv(x - 2, y) - h, ost = hv(x + 2, y) - h, kant = h - n > 4; let l = 0.7 + (v - 0.5) * 0.16 + (mykstoy(X / 6, Y / 4, 5) - 0.5) * 0.2 + (bak > 4 ? -0.26 : 0) + (vest > 4 ? -0.2 : vest < -4 ? 0.12 : 0) + (ost < -4 ? -0.08 : 0) + (kant ? 0.16 : 0), r = ramp;
      const g = mykstoy(X / 24, Y / 17, 21) * 0.72 + mykstoy(X / 6, Y / 5, 22) * 0.28 + Math.min(h, 60) / 330 - (kant ? 0.05 : 0); if (!o.snau && g > 0.655) { r = EIK; l = 0.5 + (tue(X, Y) - tue(X + 1.6, Y + 1.6)) * 0.62 + (stoy(X, Y, 26) > 0.95 ? 0.18 : 0) + (g < 0.68 ? -0.14 : 0) + (bak > 4 ? -0.22 : 0) + (kant ? 0.12 : 0) + (vest < -4 ? 0.1 : 0); }
      else { const a = aare(X, Y - h); if (a) { r = a[0]; l = 0.85 - a[1] * 0.35; } }
      sett(x, s0, Y, l, r); if (hv(x, y - 1) < h && y - 1 - hv(x, y - 1) > y - h) for (let s = s0 + 1; s < Math.round(y - 1 - hv(x, y - 1)) + HOY; s++) sett(x, s, Y, l, r); }
    if (n >= h) continue;
    // siden: hvor den vender avgjør lyset. Kanten bøyer seg mot venstre eller høyre, og det er rett over hele blokken
    const fall = a => { for (let k = -7; k <= 7; k++) if (hv(x + a, y + k) >= h - 3 && hv(x + a, y + k + 1) < h - 3) return k; return a < 0 === hv(x + a, y) > h - 3 ? 7 : -7; }, sk = (fall(4) - fall(-4)) / 8, vend = Math.max(-1, Math.min(1, sk * 1.5)), lengde = h - n, gress = farge[s0 * B + x] === EIK ? 2 + stoy(X, 5, 24) * 4 : 0;
    for (let k = 1; k <= Math.ceil(lengde); k++) { const s = s0 + k, a = aare(X, Y - h + k); let l = 0.5 + vend * 0.25 + (v - 0.5) * 0.1 + lag(X, Y - h + k) + (k < 2 ? 0.16 : 0) - Math.min(0.24, k / 105) + (mykstoy(X / 4, (Y - h + k) / 9, 6) - 0.5) * 0.16, r = ramp;
      if (id[y * B + x - 1] !== i && id[y * B + x - 1] > 0) l -= stoy(id[y * B + x - 1] + i, 2, 28) > 0.45 ? 0.2 : 0.04; // sprekken mellom to blokker
      if (n < 1 && lengde - k < 4) l -= 0.1; if (k <= gress && lengde > 5) { r = EIK; l = 0.5 - k * 0.07 + (stoy(X, k, 25) - 0.5) * 0.2; } else if (k === Math.ceil(gress) + 1 && gress) l -= 0.2; if (r === ramp && a) { r = a[0]; l = 0.72 + vend * 0.14 - a[1] * 0.32; }
      if (s < u.h) sett(x, s, Y, l, r); } }
  for (let y = 0; y < u.h; y++) for (let x = 0; x < B; x++) if (farge[y * B + x]) u.p(x, y, tone(farge[y * B + x], Math.max(0.04, Math.min(0.98, L[y * B + x])), x + OX, y + OY, 0.4));
  // glimt i malmen
  for (let y = 1; y < u.h - 1; y++) for (let x = 1; x < B - 1; x++) { const f = farge[y * B + x]; if (f && f !== ramp && f !== EIK && stoy(x + OX, y + OY, 44) > (f === AARE.kull[0] ? 0.99 : 0.97)) u.p(x, y, W); }
  // mørk strek der berget skiller seg fra det som ligger bak, også inne i berget når det er langt ned
  const strek = []; for (let y = 1; y < u.h; y++) for (let x = 1; x < B - 1; x++) { const k = y * B + x; if (dyp[k] > -9999 && dyp[k - B] > -9999 && dyp[k] - dyp[k - B] > 13) strek.push([x, y]); } strek.forEach(([x, y]) => u.p(x, y, ramp[0]));
  u.kontur(KANT);
  if (o.klippe) for (let y = 0; y < u.h; y++) for (let x = 0; x < B; x++) if (!farge[y * B + x] && inn(x + OX, y + OY - HOY + o.klippe + 3) > 12) u.d[(y * B + x) * 4 + 3] = 0; // ingen strek der klippen går over i bakken oppå
  return { u, x: OX, y: OY - HOY, dyp, rad, fot: (x, y) => hv(x - OX, y - OY) > 0 };
}
// løse steiner og grus ved foten
function ras(er, x0, y0, x1, y1) { const ut = []; for (let y = y0 - 1; y <= y1 + 1; y++) for (let x = x0 - 1; x <= x1 + 1; x++) { if (er(x, y)) continue; const ved = er(x, y - 1) ? 1 : er(x - 1, y) || er(x + 1, y) ? 0.6 : 0; if (!ved) continue; const n = Math.floor(stoy(x, y, 51) * 4.4 * ved); for (let k = 0; k < n; k++) { const v = stoy(x * 7 + k, y, 52), X = x * R + (er(x - 1, y) && !er(x, y - 1) ? 2 + v * 13 : er(x + 1, y) && !er(x, y - 1) ? 17 + v * 13 : v * R), Y = y * R + 4 + stoy(x, y * 5 + k, 53) * (er(x, y - 1) ? 14 : 26), r = 1.6 + stoy(x + k, y, 54) ** 3 * 8; ut.push([X, Y, r, k]); } } return ut.sort((a, b) => a[1] - b[1]); }
const stein = (r, fro, ramp = STEIN) => { const b = Math.ceil(r * 2.6) + 4, h = Math.ceil(r * 2) + 4, u = new Bilde(b, h), m = b / 2, q = Array.from({ length: 7 }, (_, i) => { const a = i / 7 * Math.PI * 2, s = 0.78 + stoy(i, fro, 55) * 0.4; return [m + Math.cos(a) * r * 1.2 * s, h - 2 - r * 0.8 + Math.sin(a) * r * 0.8 * s]; }); form(u, P(q), ramp, { rund: Math.max(2, r * 0.7), lys: 0.04 }); u.kontur(KANT); return u; };
module.exports = { berg, ras, stein, AARE, STEIN };
