// Musepekerne: ni ruter på 32 x 32 i Content/Bilder/pekere.png, i samme rekkefølge som EPeker i Source/Gardsspill/Peker.h.
// Hver er omtrent like stor som pekeren i Windows, 19 til 23 piksler, for spillet viser dem uten å forstørre dem.
// Hver har mørk kant og en lys kant utenpå, så den synes på både snø og natt. SPISS er pikselen som treffer, og må være lik tabellen i Peker.cpp.
// node Verktoy/pekere.js lager bildet. Med en sti bak lages også et ark til å se på, i to ganger størrelse på fire bakgrunner.
'use strict';
const fs = require('fs'), path = require('path');
const { Bilde, P, K, S, E, F, INK, W, ny, form, rampe } = require('./kunst.js');
const N = 32, LYS = '#fff6dc';
const SPISS = { pil: [3, 2], haand: [10, 2], oks: [3, 8], hakke: [3, 11], stang: [6, 21], hammer: [3, 7], kryss: [13, 13], kikkert: [13, 11], grep: [15, 12] };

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
  oks: u => { skaft(u, [10, 7], [20, 21], 1.4); jern(u, K([[3, 8], [4, 4], [8, 2], [11, 4], [15, 5], [15, 8], [11, 10], [9, 14], [5, 13]])); u.strek([[4, 7], [5, 11]], W); u.p(5, 4, W); u.p(6, 4, W); },
  hakke: u => { skaft(u, [12, 7], [20, 21], 1.4); jern(u, K([[3, 12], [5, 6], [11, 3], [17, 4], [22, 8], [16, 7], [11, 8], [7, 9]])); u.strek([[5, 7], [8, 5], [12, 4]], W); },
  hammer: u => { skaft(u, [10, 7], [20, 21], 1.4); jern(u, P([[3, 7], [12, 1.8], [16, 7], [7, 12.5]])); u.strek([[5, 7], [11, 3]], W); u.strek([[4, 7], [7, 11]], F.jern[5]); },
  stang: u => { form(u, S([[8, 3.5, 0.8], [16, 14, 1.1]]), F.tre, { rund: 2, lys: 0.15, prikk: 0, kant: INK }); form(u, S([[17, 15.5, 1.4], [21, 21, 1.4]]), F.rod, { rund: 2, prikk: 0, kant: INK }); form(u, E(14.5, 17, 1.9), F.messing, { rund: 2, prikk: 0, kant: INK });
    form(u, S([[7, 3, 0.5], [4.5, 6, 0.5], [4.5, 19, 0.5]]), F.hvit, { rund: 1, lys: 0.4, prikk: 0, kant: INK }); form(u, S([[4.5, 19, 0.5], [6, 21, 0.5], [8, 19, 0.5]]), F.hvit, { rund: 1, lys: 0.4, prikk: 0, kant: INK }); form(u, E(4.5, 12.5, 1.9), F.rod, { rund: 2, prikk: 0, kant: INK }); u.p(4, 12, W); },
  kryss: u => form(u, [S([[8, 8, 2.1], [19, 19, 2.1]]), S([[19, 8, 2.1], [8, 19, 2.1]])], rampe('#7a1620', '#c42f34', '#f4554a', '#ffb0a0'), { rund: 3, prikk: 0, lys: 0.1, kant: INK }),
  kikkert: u => { const T = rampe('#2a1a22', '#5a3632', '#96623d', '#d9a766');
    form(u, P([[11, 7], [15, 7], [15, 13], [11, 13]]), F.messing, { rund: 2, prikk: 0, kant: INK });
    for (const x of [0, 10]) { form(u, P([[5.5 + x, 5], [10 + x, 5], [12 + x, 16], [3.5 + x, 16]]), T, { rund: 3, prikk: 0, kant: INK }); form(u, P([[5 + x, 3.5], [10.5 + x, 3.5], [10.5 + x, 5.5], [5 + x, 5.5]]), F.messing, { rund: 2, prikk: 0, kant: INK }); form(u, E(8 + x, 17, 4.6, 3.8), F.messing, { rund: 2, prikk: 0, kant: INK }); form(u, E(8 + x, 17, 2.9, 2.2), F.vann, { rund: 2, lys: 0.15, prikk: 0, kant: INK }); u.p(7 + x, 16, W); u.p(6 + x, 16, W); } },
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
