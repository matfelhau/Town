// Musepekerne: ni ruter på 48 x 48 i Content/Bilder/pekere.png, i samme rekkefølge som EPeker i Source/Gardsspill/Peker.h.
// Hver er omtrent halvannen gang pekeren i Windows, 26 til 33 piksler uten kantene, for spillet viser dem uten å forstørre dem.
// Alle har den samme knallrosa fargen, for den er langt fra gress, snø, sand, vann og de mørke panelene. Utenpå er det en mørk kant, en hvit og en tynn mørk, så formen synes på både snø og natt. SPISS er pikselen som treffer, og må være lik tabellen i Peker.cpp.
// node Verktoy/pekere.js lager bildet. Med en sti bak lages også et ark til å se på, i seks ganger størrelse på lys og mørk bunn.
'use strict';
const fs = require('fs'), path = require('path');
const { Bilde, P, K, S, E, F, INK, W, ny, form, rampe } = require('./kunst.js');
const N = 48, LYS = '#ffffff', FARGE = rampe('#7a0a52', '#d81483', '#ff3fa8', '#ffa6d8');
const SPISS = { pil: [6, 6], haand: [16, 5], oks: [6, 12], hakke: [6, 16], stang: [10, 32], hammer: [6, 12], kryss: [21, 21], kikkert: [21, 18], grep: [21, 19] };

const G = 1.4, g = l => l.map(v => Array.isArray(v) ? g(v) : v * G); // redskapene er tegnet i den vanlige størrelsen til Windows, og forstørres som former så kantene blir rene
const tegn = (u, f, r = FARGE, o = {}) => form(u, f, r, { rund: 3, lys: 0.06, prikk: 0, kant: INK, ...o });
const skaft = (u, a, b, r = 1.5) => tegn(u, S(g([[...a, r], [...b, r]])), F.tre, { lys: 0.12 });
const glans = (u, ...l) => l.forEach(q => u.strek(g(q).map(p => p.map(Math.round)), W));
const finger = (u, x, y, til) => tegn(u, S([[x, y, 2.3], [x, til, 2.3]]));
const mansjett = u => tegn(u, P([[13, 31], [30, 31], [30, 35.5], [13, 35.5]]), F.hvit, { rund: 2 });

const TEGN = {
  pil: u => { tegn(u, P([[5, 4.5], [5, 28], [10.6, 23], [15, 32], [19.6, 29.8], [15.4, 21], [23, 21]]), FARGE, { rund: 4 }); glans(u, [[4.4, 6], [4.4, 16]]); },
  haand: u => { tegn(u, S([[8.5, 19.5, 2.4], [14, 26, 2.8]])); finger(u, 30, 17, 25); finger(u, 25.2, 15, 25); finger(u, 20.2, 14, 25); finger(u, 15.2, 6, 25); form(u, P([[13.2, 21], [32, 21], [32, 26], [29.5, 31], [15, 31], [11.5, 25]]), FARGE, { rund: 4, lys: 0.06, prikk: 0, kant: 0 }); mansjett(u); u.strek([[14, 6], [14, 18]], W); },
  grep: u => { tegn(u, S([[9.5, 23.5, 2.4], [14, 26, 2.8]])); [30, 25.2, 20.2, 15.2].forEach((x, i) => finger(u, x, i % 3 ? 15 : 16, 25)); form(u, P([[13.2, 22], [32, 22], [32, 26], [29.5, 31], [15, 31], [11.5, 25]]), FARGE, { rund: 4, lys: 0.06, prikk: 0, kant: 0 }); mansjett(u); },
  oks: u => { skaft(u, [10, 7], [20, 21]); tegn(u, K(g([[3.6, 8], [4.4, 4.4], [8, 2.6], [11, 4], [15, 5], [15, 8], [11, 10], [9, 14], [5, 13]]))); glans(u, [[5, 6.5], [5.6, 10.5]]); },
  hakke: u => { skaft(u, [12, 7], [20, 21]); tegn(u, K(g([[3.6, 12], [5, 6], [11, 3], [17, 4], [22, 8], [16, 7.4], [11, 8], [7, 9]]))); glans(u, [[5.6, 7], [8, 5.2], [12, 4.2]]); },
  hammer: u => { skaft(u, [10, 7], [20, 21]); tegn(u, P(g([[3.6, 7.4], [12, 2], [16, 7], [7, 12.5]]))); glans(u, [[5.4, 7.2], [11, 3.6]]); },
  stang: u => { tegn(u, S(g([[8, 3.5, 0.9], [16, 14, 1.2]])), F.tre, { lys: 0.15 }); tegn(u, S(g([[17, 15.5, 1.7], [21, 21, 1.7]]))); tegn(u, E(20.3, 23.8, 2.7), F.messing, { rund: 2 });
    tegn(u, S(g([[7, 3, 0.55], [4.5, 6, 0.55], [4.5, 19, 0.55]])), F.hvit, { rund: 1, lys: 0.4 }); tegn(u, S(g([[4.5, 19, 0.55], [6, 21, 0.55], [8, 19, 0.55]])), F.hvit, { rund: 1, lys: 0.4 }); tegn(u, E(6.3, 17.5, 3.2)); u.p(5, 16, W); u.p(6, 16, W); },
  kryss: u => tegn(u, [S(g([[8.5, 8.5, 2.3], [19.5, 19.5, 2.3]])), S(g([[19.5, 8.5, 2.3], [8.5, 19.5, 2.3]]))], rampe('#7a1620', '#d42a2a', '#ff4a3a', '#ffb0a0'), { lys: 0.1 }),
  kikkert: u => { tegn(u, P(g([[11, 7], [15, 7], [15, 13], [11, 13]])), F.messing, { rund: 2 });
    for (const x of [0, 10]) { tegn(u, P(g([[5.5 + x, 5], [10 + x, 5], [12 + x, 16], [3.5 + x, 16]]))); tegn(u, P(g([[5 + x, 3.5], [10.5 + x, 3.5], [10.5 + x, 5.5], [5 + x, 5.5]])), F.messing, { rund: 2 }); tegn(u, E(...g([8 + x, 17, 4.6, 3.8])), F.messing, { rund: 2 }); tegn(u, E(...g([8 + x, 17, 3, 2.3])), F.vann, { rund: 2, lys: 0.15 }); u.p(Math.round((7 + x) * G), 22, W); u.p(Math.round((6.4 + x) * G), 23, W); } },
};

function peker(navn) {
  const v = new Bilde(N, N), u = new Bilde(N, N); TEGN[navn](v);
  for (let i = 3; i < v.d.length; i += 4) v.d[i] = v.d[i] > 110 ? 255 : 0; // maskinvarepekeren skal ha helt skarpe kanter
  u.legg(v, 2, 2); u.kontur(LYS); u.kontur(LYS); u.kontur(INK); return u; // lys kant på mørk bunn, og en tynn mørk utenpå for snø og salt
}
const alle = Object.keys(SPISS).map(n => [n, peker(n)]);
for (const [n, u] of alle) { const er = (x, y) => u.d[(y * N + x) * 4 + 3] > 0; if (!er(...SPISS[n])) throw new Error(n + ': spissen treffer ikke figuren'); for (let i = 0; i < N; i++) if (er(i, 0) || er(0, i) || er(i, N - 1) || er(N - 1, i)) throw new Error(n + ' er kuttet i kanten'); }

const ark = new Bilde(N * alle.length, N); alle.forEach(([, u], i) => ark.legg(u, i * N, 0));
fs.writeFileSync(path.join(__dirname, '../Content/Bilder/pekere.png'), ark.png());
if (process.argv[2]) {
  const G = 6, v = new Bilde(alle.length * N * G, N * G * 2);
  alle.forEach(([n, u], i) => { ['#f4f7fa', '#10131f'].forEach((f, j) => { v.flate(i * N * G, j * N * G, N * G, N * G, f); v.legg(u, i * N * G, j * N * G, { skala: G }); }); const [x, y] = SPISS[n]; v.flate((i * N + x) * G + 2, y * G + 2, 2, 2, '#ff00ff'); });
  fs.writeFileSync(process.argv[2], v.png());
}
module.exports = { SPISS, alle, N };
