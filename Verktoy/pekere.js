// Musepekerne: ni ruter på 32 x 32 i Content/Bilder/pekere.png, i samme rekkefølge som EPeker i Source/Gardsspill/Peker.h.
// Hver har mørk kant og en lys kant utenpå, så den synes på både snø og natt. SPISS er pikselen som treffer, og må være lik tabellen i Peker.cpp.
// node Verktoy/pekere.js lager bildet. Med en sti bak lages også et ark til å se på, i to ganger størrelse på fire bakgrunner.
'use strict';
const fs = require('fs'), path = require('path');
const { Bilde, P, K, S, E, F, INK, W, ny, form, rampe } = require('./kunst.js');
const N = 32, LYS = '#fff6dc';
const SPISS = { pil: [3, 2], haand: [10, 2], oks: [3, 9], hakke: [3, 13], stang: [5, 27], hammer: [4, 7], kryss: [15, 15], kikkert: [15, 13], grep: [15, 12] };

const rader = (u, x, y, r, kart) => r.forEach((s, j) => [...s].forEach((t, i) => { if (kart[t]) u.p(x + i, y + j, kart[t]); }));
const skaft = (u, a, b, r = 1.7) => { form(u, S([[...a, r], [...b, r]]), F.tre, { rund: 2, lys: 0.1, prikk: 0, kant: INK }); };
const jern = (u, f, o = {}) => form(u, f, F.jern, { rund: 3, lys: 0.12, prikk: 0, kant: INK, ...o });
const HUD = { a: '#ffe6c4', b: '#f2b98c', c: '#c47a55', k: INK, g: '#ffc83d', o: '#cf8420' };

const TEGN = {
  pil: u => rader(u, 3, 2, [
    'k', 'kk', 'kgk', 'kygk', 'kyggk', 'kygggk', 'kyggggk', 'kygggggk', 'kyggggggk', 'kygggggggk', 'kyggggggggk', 'kygggggkkkkk', 'kyggoggk', 'kygkkggk', 'kgk.koggk', 'kk..kkggk', 'k....koggk', '.....kkook', '......kkk'],
    { k: INK, y: '#fff3a6', g: '#ffc83d', o: '#cf8420' }),
  haand: u => rader(u, 4, 2, [
    '.....kk', '....kaak', '....kabk', '....kabk', '....kabk', '....kabkkk', '....kabkabkkk', '....kabkabkabkk', '.kk.kabkabkabkak', 'kaakkabaabaabkabk', 'kabbkaaaaaaaababk', '.kabbaaaaaaaaabbk', '..kabaaaaaaaaabbk', '..kbbaaaaaaaaabck', '...kbbaaaaaaabbck', '...kcbbaaaaabbck', '....kcbbbbbbbck', '....kkkkkkkkkkk', '....kggggggggok', '....kooooooooook', '....kkkkkkkkkkk'], HUD),
  grep: u => rader(u, 6, 8, [
    '....kk.kk.kk', '...kaakaakaakkk', '...kabkabkabkabk', '..kkabkabkabkabk', '.kaabaabaabaabbk', 'kabbaaaaaaaaabbk', 'kabaaaaaaaaaabbk', 'kbbaaaaaaaaabbck', '.kbbaaaaaaaabck', '..kcbbaaaaabbck', '...kcbbbbbbbck', '...kkkkkkkkkkk', '...kggggggggok', '...kooooooooook', '...kkkkkkkkkkk'], HUD),
  oks: u => { skaft(u, [12, 8], [25, 27]); jern(u, K([[3, 9], [5, 4], [10, 2], [13, 5], [18, 6], [18, 10], [14, 12], [11, 17], [6, 16]])); u.strek([[4, 8], [6, 14]], W); u.strek([[5, 5], [8, 4]], W); },
  hakke: u => { skaft(u, [15, 9], [26, 27]); jern(u, K([[3, 14], [7, 6], [14, 3], [22, 4], [28, 9], [21, 8], [15, 9], [9, 10]])); u.strek([[5, 9], [9, 6], [15, 5]], W); },
  hammer: u => { skaft(u, [13, 9], [26, 27], 1.9); jern(u, P([[3.5, 8], [15, 1.5], [20, 8.5], [8, 15.5]])); u.strek([[6, 8], [14, 3.6]], W); u.strek([[5, 8], [9, 14]], F.jern[5]); },
  stang: u => { form(u, S([[9, 3.5, 0.9], [20, 18, 1.5]]), F.tre, { rund: 2, lys: 0.15, prikk: 0, kant: INK }); form(u, S([[21, 19.5, 1.7], [27, 27.5, 1.7]]), F.rod, { rund: 2, prikk: 0, kant: INK }); form(u, E(18.5, 21.5, 2.6), F.messing, { rund: 2, prikk: 0, kant: INK });
    form(u, S([[8, 3, 0.7], [4.5, 7, 0.7], [4.5, 25, 0.7]]), F.hvit, { rund: 1, lys: 0.4, prikk: 0, kant: INK }); form(u, S([[4.5, 25, 0.7], [6, 27.5, 0.7], [8.5, 25, 0.7]]), F.hvit, { rund: 1, lys: 0.4, prikk: 0, kant: INK }); form(u, E(4.5, 17, 2.4), F.rod, { rund: 2, prikk: 0, kant: INK }); u.p(3, 16, W); },
  kryss: u => form(u, [S([[7, 7, 3], [24, 24, 3]]), S([[24, 7, 3], [7, 24, 3]])], rampe('#7a1620', '#c42f34', '#f4554a', '#ffb0a0'), { rund: 3, prikk: 0, lys: 0.1, kant: INK }),
  kikkert: u => { const T = rampe('#2a1a22', '#5a3632', '#96623d', '#d9a766');
    form(u, P([[13, 8], [18, 8], [18, 16], [13, 16]]), F.messing, { rund: 2, prikk: 0, kant: INK });
    for (const x of [0, 13]) { form(u, P([[6 + x, 5], [12 + x, 5], [14.5 + x, 20], [3.5 + x, 20]]), T, { rund: 3, prikk: 0, kant: INK }); form(u, P([[5.5 + x, 3.5], [12.5 + x, 3.5], [12.5 + x, 6], [5.5 + x, 6]]), F.messing, { rund: 2, prikk: 0, kant: INK }); form(u, E(9 + x, 22, 6, 4.6), F.messing, { rund: 2, prikk: 0, kant: INK }); form(u, E(9 + x, 22, 4, 2.8), F.vann, { rund: 2, lys: 0.15, prikk: 0, kant: INK }); u.p(7 + x, 21, W); u.p(8 + x, 21, W); u.p(7 + x, 22, W); } },
};

function peker(navn) {
  const u = new Bilde(N, N); TEGN[navn](u);
  for (let i = 3; i < u.d.length; i += 4) u.d[i] = u.d[i] > 110 ? 255 : 0; // maskinvarepekeren skal ha helt skarpe kanter
  u.kontur(LYS); return u;
}
const alle = Object.keys(SPISS).map(n => [n, peker(n)]);

const ark = new Bilde(N * alle.length, N); alle.forEach(([, u], i) => ark.legg(u, i * N, 0));
fs.writeFileSync(path.join(__dirname, '../Content/Bilder/pekere.png'), ark.png());
if (process.argv[2]) {
  const G = 6, v = new Bilde(alle.length * N * G, N * G * 2);
  alle.forEach(([n, u], i) => { ['#f4f7fa', '#10131f'].forEach((f, j) => { v.flate(i * N * G, j * N * G, N * G, N * G, f); v.legg(u, i * N * G, j * N * G, { skala: G }); }); const [x, y] = SPISS[n]; v.flate((i * N + x) * G + 2, y * G + 2, 2, 2, '#ff00ff'); });
  fs.writeFileSync(process.argv[2], v.png());
}
module.exports = { SPISS, alle, N };
