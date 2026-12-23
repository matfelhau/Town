// Tegneverktøy: palett, former og skrift. Kopiert fra Card Wardens (Kortvakten/Verktoy/lag_bilder.js), uten kortene
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib');

// ---------------------------------------------------------------- palett
const BLEKK = '#15121c';
const R = { // ramper fra mørk til lys
  ild: ['#6e1a2a', '#b52f2c', '#e8562f', '#f8913d'],
  glo: ['#e8562f', '#f8913d', '#fcc24e', '#fff0a6'],
  kull: ['#2a1c2b', '#46293a', '#6e3b48', '#9c5a5a'],
  vann: ['#1b2f6b', '#2a57a8', '#3f8ed8', '#7fcbee'],
  dyp: ['#1a1f4a', '#2b3479', '#4553ad', '#7480d6'],
  skum: ['#5f9fce', '#9ad6ea', '#d3f2f2', '#ffffff'],
  jord: ['#3d2a2c', '#6b4838', '#9c704a', '#cda068'],
  stein: ['#353a48', '#565f70', '#828d99', '#b7c1bf'],
  mose: ['#23432f', '#3f7038', '#74a33f', '#bcd35c'],
  gull: ['#8a4a1c', '#cf8420', '#f5bd30', '#fde66a'],
  lilla: ['#261a42', '#452f75', '#6c4da6', '#a083d2'],
  papir: ['#a58868', '#d2b98f', '#f1e4c3', '#fffaea'],
  rosa: ['#8c2f50', '#cf5571', '#f08d99', '#fcc7bf'],
  stal: ['#3b4356', '#69758a', '#a3b1bd', '#e3ecea'],
  petro: ['#0c2229', '#143840', '#1f525a', '#357a78'],
  tre: ['#2a1a22', '#40262a', '#5a3632', '#75493a'],
  kaffe: ['#2b1720', '#4a2826', '#74432f', '#a86f45'],
  krystall: ['#1f5c66', '#2f9c93', '#6fdcb8', '#dcffe6'],
};
const TYPER = ['ild', 'vann', 'jord', 'lyn'];

// ---------------------------------------------------------------- lerret og former
const rgb = h => [parseInt(h.slice(1, 3), 16), parseInt(h.slice(3, 5), 16), parseInt(h.slice(5, 7), 16)];
class Bilde {
  constructor(b, h) { this.b = b; this.h = h; this.d = new Uint8Array(b * h * 4); }
  inne(x, y) { return x >= 0 && y >= 0 && x < this.b && y < this.h; }
  a(x, y) { return this.inne(x, y) ? this.d[(y * this.b + x) * 4 + 3] : 0; }
  p(x, y, f, a = 255) {
    x = Math.round(x); y = Math.round(y);
    if (!this.inne(x, y)) return;
    const c = rgb(f), i = (y * this.b + x) * 4;
    this.d[i] = c[0]; this.d[i + 1] = c[1]; this.d[i + 2] = c[2]; this.d[i + 3] = a;
  }
  blott(x, y) { if (this.inne(x, y)) this.d.fill(0, (y * this.b + x) * 4, (y * this.b + x) * 4 + 4); }
  flate(x, y, b, h, f, a) { for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) this.p(x + i, y + j, f, a); }
  // tekstrutenett: hvert tegn slås opp i kart, punktum og mellomrom er tomt
  stemp(x, y, rader, kart) {
    rader.forEach((r, j) => [...r].forEach((t, i) => { if (t !== '.' && t !== ' ') this.p(x + i, y + j, kart[t] || STD[t]); }));
  }
  // legger et annet bilde oppå, med gjennomsiktighet
  legg(k, x, y, o = {}) {
    const s = o.skala || 1, rx = o.rx || 0, rb = o.rb || k.b, tone = o.tone ? rgb(o.tone) : null, dek = o.dek === undefined ? 1 : o.dek;
    for (let j = 0; j < k.h * s; j++) for (let i = 0; i < rb * s; i++) {
      const sx = rx + Math.floor(i / s), sy = Math.floor(j / s), q = (sy * k.b + sx) * 4, al = k.d[q + 3] / 255 * dek;
      const X = Math.round(x) + i, Y = Math.round(y) + j;
      if (!al || !this.inne(X, Y)) continue;
      const m = (Y * this.b + X) * 4, un = this.d[m + 3] / 255, ut = al + un * (1 - al);
      for (let c = 0; c < 3; c++) {
        const v = tone ? k.d[q + c] * tone[c] / 255 : k.d[q + c];
        this.d[m + c] = Math.round((v * al + this.d[m + c] * un * (1 - al)) / ut);
      }
      this.d[m + 3] = Math.round(ut * 255);
    }
  }
  // Rastrerer en form (funksjon eller liste av funksjoner) til en maske
  maske(form, bare) {
    const f = Array.isArray(form) ? form : [form], m = new Uint8Array(this.b * this.h);
    for (let y = 0; y < this.h; y++) for (let x = 0; x < this.b; x++)
      if ((!bare || bare[y * this.b + x]) && f.some(g => g(x + 0.5, y + 0.5))) m[y * this.b + x] = 1;
    return m;
  }
  // En kroppsdel: rundet lys ovenfra til venstre i rampens toner, og mørk kant mot det som ligger under
  del(form, ramp, o = {}) {
    const m = this.maske(form, o.bare), { b, h } = this, r = o.rund || 6, H = new Float32Array(b * h);
    const til = (x, y) => x >= 0 && y >= 0 && x < b && y < h && m[y * b + x];
    for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (m[y * b + x]) {
      let d = r;
      const n = Math.ceil(r);
      for (let j = -n; j <= n; j++) for (let i = -n; i <= n; i++) { const e = Math.hypot(i, j); if (e < d && !til(x + i, y + j)) d = e; }
      const q = 1 - d / r; H[y * b + x] = Math.sqrt(1 - q * q) * r;
    }
    let G = H;
    for (let k = 0; k < 2; k++) {
      const N = new Float32Array(b * h);
      for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) {
        let s = 0; for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) { const X = x + i, Y = y + j; if (X >= 0 && Y >= 0 && X < b && Y < h) s += G[Y * b + X]; }
        N[y * b + x] = s / 9;
      }
      G = N;
    }
    const v = (x, y) => x >= 0 && y >= 0 && x < b && y < h ? G[y * b + x] : 0;
    const T = new Int8Array(b * h).fill(-1), g = o.lys || 0;
    for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (m[y * b + x]) {
      const nx = -(v(x + 1, y) - v(x - 1, y)) / 2, ny = -(v(x, y + 1) - v(x, y - 1)) / 2, l = Math.hypot(nx, ny, 1);
      const L = (-0.5 * nx - 0.68 * ny + 0.55) / l + g;
      T[y * b + x] = L < -0.12 ? 0 : L < 0.36 ? 1 : L < 0.84 ? 2 : 3;
    }
    // fjerner enslige piksler så flatene blir rene
    for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) if (T[y * b + x] >= 0) {
      const n = [[1, 0], [-1, 0], [0, 1], [0, -1]].filter(([i, j]) => til(x + i, y + j)).map(([i, j]) => T[(y + j) * b + x + i]);
      if (n.length > 2 && !n.includes(T[y * b + x])) T[y * b + x] = n.sort()[1];
    }
    const kant = o.kant === undefined ? BLEKK : o.kant;
    for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) {
      if (m[y * b + x]) this.p(x, y, ramp[T[y * b + x]]);
      else if (kant && (til(x + 1, y) || til(x - 1, y) || til(x, y + 1) || til(x, y - 1))) this.p(x, y, kant);
    }
    return m;
  }
  mal(form, f, bare, a) { const m = this.maske(form, bare); for (let i = 0; i < m.length; i++) if (m[i]) this.p(i % this.b, Math.floor(i / this.b), f, a); return m; }
  strek(pkt, f, bare) {
    for (let k = 0; k + 1 < pkt.length; k++) {
      const [x0, y0] = pkt[k], [x1, y1] = pkt[k + 1], n = Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0), 1);
      for (let i = 0; i <= n; i++) { const x = Math.round(x0 + (x1 - x0) * i / n), y = Math.round(y0 + (y1 - y0) * i / n); if (!bare || bare[y * this.b + x]) this.p(x, y, f); }
    }
  }
  kontur(f = BLEKK) { // omriss rundt alt som er tegnet
    const n = [];
    for (let y = 0; y < this.h; y++) for (let x = 0; x < this.b; x++) if (!this.a(x, y)) {
      let t = 0; for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) if (this.a(x + i, y + j)) t = 1;
      if (t) n.push([x, y]);
    }
    n.forEach(([x, y]) => this.p(x, y, f));
  }
  skala(s) { const u = new Bilde(this.b * s, this.h * s); u.legg(this, 0, 0, { skala: s }); return u; }
  png() {
    const rå = Buffer.alloc((this.b * 4 + 1) * this.h);
    for (let y = 0; y < this.h; y++) Buffer.from(this.d.buffer, y * this.b * 4, this.b * 4).copy(rå, y * (this.b * 4 + 1) + 1);
    const bit = (n, d) => { const l = Buffer.alloc(4), t = Buffer.concat([Buffer.from(n, 'latin1'), d]), c = Buffer.alloc(4); l.writeUInt32BE(d.length); c.writeUInt32BE(zlib.crc32(t)); return Buffer.concat([l, t, c]); };
    const hode = Buffer.alloc(13); hode.writeUInt32BE(this.b, 0); hode.writeUInt32BE(this.h, 4); hode[8] = 8; hode[9] = 6;
    return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), bit('IHDR', hode), bit('IDAT', zlib.deflateSync(rå, { level: 9 })), bit('IEND', Buffer.alloc(0))]);
  }
}
const STD = { k: BLEKK, w: '#ffffff', r: '#e8562f', y: '#fde66a', o: '#f8913d', p: '#f08d99', b: '#3f8ed8', g: '#74a33f', d: '#46293a', m: '#8c2f50', c: '#7fcbee', v: '#6c4da6' };

// Former. E ellipse, P mangekant, K myk lukket kurve, S myk strek med egen tykkelse i hvert punkt
const E = (cx, cy, rx, ry = rx, v = 0) => { const c = Math.cos(v), s = Math.sin(v); return (x, y) => { const a = x - cx, b = y - cy; return ((a * c + b * s) / rx) ** 2 + ((b * c - a * s) / ry) ** 2 <= 1; }; };
const P = q => (x, y) => { let i = 0, t = false; for (let j = q.length - 1; i < q.length; j = i++) { const [a, b] = q[i], [c, d] = q[j]; if ((b > y) !== (d > y) && x < (c - a) * (y - b) / (d - b) + a) t = !t; } return t; };
const cr = (a, b, c, d, t) => 0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
const K = q => { const u = [], n = q.length; for (let i = 0; i < n; i++) for (let s = 0; s < 8; s++) u.push([0, 1].map(k => cr(q[(i + n - 1) % n][k], q[i][k], q[(i + 1) % n][k], q[(i + 2) % n][k], s / 8))); return P(u); };
const S = q => { const u = [], n = q.length, v = i => q[Math.max(0, Math.min(n - 1, i))]; for (let i = 0; i < n - 1; i++) for (let s = 0; s <= 12; s++) u.push([0, 1, 2].map(k => cr(v(i - 1)[k], v(i)[k], v(i + 1)[k], v(i + 2)[k], s / 12))); return (x, y) => u.some(([a, b, r]) => (x - a) ** 2 + (y - b) ** 2 <= r * r); };
const flytt = (f, dx, dy) => (x, y) => f(x - dx, y - dy);
function stripe(b, h, n, tegn) { const u = new Bilde(b * n, h); for (let t = 0; t < n; t++) { const c = new Bilde(b, h); tegn(c, t); u.legg(c, t * b, 0); } return u; }
function tilfeldig(fro) { return () => { fro = (fro * 1664525 + 1013904223) >>> 0; return fro / 4294967296; }; }

// ---------------------------------------------------------------- skrift 8x12
// Store bokstaver og tall står på rad 3-9, små på 5-9, underheng på 10-11. Grunnlinjen er rad 9 for alle.
const G = {};
const gl = (s, topp = 3) => s.trim().split('\n').forEach(l => { const [t, ...r] = l.trim().split(/\s+/); G[t] = { r, topp }; });
gl(`
A .###. #...# #...# ##### #...# #...# #...#
B ####. #...# #...# ####. #...# #...# ####.
C .###. #...# #.... #.... #.... #...# .###.
D ####. #...# #...# #...# #...# #...# ####.
E ##### #.... #.... ####. #.... #.... #####
F ##### #.... #.... ####. #.... #.... #....
G .###. #...# #.... #.### #...# #...# .###.
H #...# #...# #...# ##### #...# #...# #...#
I ### .#. .#. .#. .#. .#. ###
J ..### ...#. ...#. ...#. ...#. #..#. .##..
K #...# #..#. #.#.. ##... #.#.. #..#. #...#
L #.... #.... #.... #.... #.... #.... #####
M #...# ##.## #.#.# #.#.# #...# #...# #...#
N #...# ##..# ##..# #.#.# #..## #..## #...#
O .###. #...# #...# #...# #...# #...# .###.
P ####. #...# #...# ####. #.... #.... #....
Q .###. #...# #...# #...# #.#.# #..#. .##.#
R ####. #...# #...# ####. #.#.. #..#. #...#
S .#### #.... #.... .###. ....# ....# ####.
T ##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#..
U #...# #...# #...# #...# #...# #...# .###.
V #...# #...# #...# #...# #...# .#.#. ..#..
W #...# #...# #...# #.#.# #.#.# ##.## #...#
X #...# #...# .#.#. ..#.. .#.#. #...# #...#
Y #...# #...# .#.#. ..#.. ..#.. ..#.. ..#..
Z ##### ....# ...#. ..#.. .#... #.... #####
Æ .###### #..#... #..#... ######. #..#... #..#... #..####
Ø .###.# #...#. #..##. #.#.#. ##..#. #...#. #.###..
0 .###. #...# #...# #...# #...# #...# .###.
1 .#. ##. .#. .#. .#. .#. ###
2 .###. #...# ....# ...#. ..#.. .#... #####
3 .###. #...# ....# ..##. ....# #...# .###.
4 ...#. ..##. .#.#. #..#. ##### ...#. ...#.
5 ##### #.... ####. ....# ....# #...# .###.
6 .###. #.... #.... ####. #...# #...# .###.
7 ##### ....# ...#. ..#.. ..#.. .#... .#...
8 .###. #...# #...# .###. #...# #...# .###.
9 .###. #...# #...# .#### ....# ....# .###.
b #.... #.... ####. #...# #...# #...# ####.
d ....# ....# .#### #...# #...# #...# .####
f ..## .#.. #### .#.. .#.. .#.. .#..
h #.... #.... ####. #...# #...# #...# #...#
i # . # # # # #
k #... #... #..# #.#. ##.. #.#. #..#
l #. #. #. #. #. #. .#
t .#.. .#.. #### .#.. .#.. .#.. ..##
ß .##. #..# #..# #.#. #..# #..# #.#.
! # # # # # . #
? .###. #...# ....# ..##. ..#.. ..... ..#..
/ ....# ....# ...#. ..#.. .#... #.... #....
\\ #.... #.... .#... ..#.. ...#. ....# ....#
( .# #. #. #. #. #. .#
) #. .# .# .# .# .# #.
[ ## #. #. #. #. #. ##
] ## .# .# .# .# .# ##
{ ..# .#. .#. #.. .#. .#. ..#
} #.. .#. .#. ..# .#. .#. #..
| # # # # # # #
% ##..# ##..# ...#. ..#.. .#... #..## #..##
& .##.. #..#. #..#. .##.. #.#.# #..#. .##.#
# .#.#. .#.#. ##### .#.#. ##### .#.#. .#.#.
$ ..#.. .#### #.#.. .###. ..#.# ####. ..#..
@ .###. #...# #.### #.#.# #.### #.... .###.
* ..... ..#.. #.#.# .###. #.#.# ..#.. .....
+ ..... ..#.. ..#.. ##### ..#.. ..#.. .....
- .... .... .... #### .... .... ....
= .... .... #### .... #### .... ....
< ...# ..#. .#.. #... .#.. ..#. ...#
> #... .#.. ..#. ...# ..#. .#.. #...
^ ..#.. .#.#. #...# ..... ..... ..... .....
~ ..... ..... .#..# #.#.# #..#. ..... .....
' # # . . . . .
" #.# #.# ... ... ... ... ...
\` #. .# .. .. .. .. ..
: . . # . . . #
. . . . . . . #
× ..... ..... #...# .#.#. ..#.. .#.#. #...#
÷ ..... ..#.. ..... ##### ..... ..#.. .....
« ..... ..#.# .#.#. #.#.. .#.#. ..#.# .....
» ..... #.#.. .#.#. ..#.# .#.#. #.#.. .....
° .#. #.# .#. ... ... ... ...
· . . . # . . .
± ..#.. ..#.. ##### ..#.. ..#.. ..... #####
£ ..##. .#..# .#... ###.. .#... .#... #####
§ .### #... .##. #..# .##. ...# ###.
© .###. #...# #.### #.#.. #.### #...# .###.
® .###. #...# ###.# ##.## ###.# #...# .###.
¡ # . # # # # #
¿ ..#.. ..... ..#.. .##.. #.... #...# .###.
¢ ..#.. .###. #.#.. #.#.. #.#.. .###. ..#..
¤ ..... #...# .###. .#.#. .###. #...# .....
¥ #...# .#.#. ##### ..#.. ##### ..#.. ..#..
¦ # # # . # # #
ª .## #.# .## ... ### ... ...
º .#. #.# .#. ... ### ... ...
¬ ..... ..... ..... ##### ....# ..... .....
¯ #### .... .... .... .... .... ....
² ##. ..# .#. ### ... ... ...
³ ### .## ..# ##. ... ... ...
¹ .# ## .# .# .. .. ..
¼ #...# #..#. #.#.. .#.#. #..## ..### ....#
½ #...# #..#. #.#.. .###. #...# ..##. ..###
¾ ##..# .##.. ##.#. ..#.# .#.## #..## ....#
´ .# #. .. .. .. .. ..
¨ #.# ... ... ... ... ... ...
Þ #.... ####. #...# #...# ####. #.... #....
Ð .###. .#..# .#..# ###.# .#..# .#..# .###.
ð .#.#. ..#.. .#.#. .#### #...# #...# .###.
`);
gl(`
a .###. ....# .#### #...# .####
c .### #... #... #... .###
e .###. #...# ##### #.... .###.
g .#### #...# #...# #...# .#### ....# .###.
m ####. #.#.# #.#.# #.#.# #.#.#
n ####. #...# #...# #...# #...#
o .###. #...# #...# #...# .###.
p ####. #...# #...# #...# ####. #.... #....
q .#### #...# #...# #...# .#### ....# ....#
r #.## ##.. #... #... #...
s .### #... .##. ...# ###.
u #...# #...# #...# #...# .####
v #...# #...# #...# .#.#. ..#..
w #...# #.#.# #.#.# #.#.# .#.#.
x #...# .#.#. ..#.. .#.#. #...#
y #...# #...# #...# #...# .#### ....# .###.
z ##### ...#. ..#.. .#... #####
æ ##.##. ..#..# .##### #.#... .##.##
ø .####. #..##. #.#.#. ##..#. ####..
, .. .. .. .# .# #.
; .# .. .. .# .# #.
_ ..... ..... ..... ..... ..... #####
µ #..# #..# #..# #..# ###. #... #...
þ #.... ####. #...# #...# ####. #.... #....
ı # # # # #
`, 5);
G['j'] = { topp: 3, r: ['..#', '...', '..#', '..#', '..#', '..#', '..#', '#.#', '.#.'] };
G['ø'].r = ['..###.#', '.#..##.', '.#.#.#.', '.##..#.', '#.###..'];
G['Ø'].r = ['..###.#', '.#...#.', '.#..##.', '.#.#.#.', '.##..#.', '.#...#.', '#.###..'];
const AKS = { '`': ['.#...', '..#..'], "'": ['...#.', '..#..'], '^': ['..#..', '.#.#.'], '~': ['.##.#', '#.##.'], ':': ['.....', '.#.#.'], o: ['..#..', '.#.#.', '..#..'], O: ['..#..', '.#.#.'] };
const SAMMEN = 'À`AÁ\'AÂ^AÃ~AÄ:AÅOAÈ`EÉ\'EÊ^EË:EÌ`IÍ\'IÎ^IÏ:IÑ~NÒ`OÓ\'OÔ^OÕ~OÖ:OÙ`UÚ\'UÛ^UÜ:UÝ\'Yà`aá\'aâ^aã~aä:aåoaè`eé\'eê^eë:eì`ıí\'ıî^ıï:ıñ~nò`oó\'oô^oõ~oö:où`uú\'uû^uü:uý\'yÿ:y';
function lagSkrift() {
  const u = new Bilde(128, 192), tegn = (kode, r, topp, dx = 0) => r.forEach((l, j) => [...l].forEach((t, i) => { if (t === '#') u.p((kode % 16) * 8 + i + dx, (kode >> 4) * 12 + topp + j, '#ffffff'); }));
  for (const [t, g] of Object.entries(G)) if (t !== 'ı') tegn(t.charCodeAt(0), g.r, g.topp);
  const s = [...SAMMEN];
  for (let i = 0; i < s.length; i += 3) {
    const kode = s[i].charCodeAt(0), g = G[s[i + 2]], ak = AKS[s[i + 1]], smal = g.r[0].length < 5 ? 1 : 0;
    tegn(kode, g.r, g.topp, smal); tegn(kode, ak, g.topp - ak.length - (g.topp > 3 ? 1 : 0), smal && g.r[0].length === 1 ? -1 : 0);
  }
  for (const [stor, liten] of [['Ç', 'C'], ['ç', 'c']]) { const k = stor.charCodeAt(0); tegn(k, G[liten].r, G[liten].topp); tegn(k, ['..#', '.#.'], 10); }
  return u;
}
let SKRIFT;
const bredde = t => { const k = t.charCodeAt(0); let m = 0; for (let y = 0; y < 12; y++) for (let x = 0; x < 8; x++) if (SKRIFT.a((k % 16) * 8 + x, (k >> 4) * 12 + y)) m = Math.max(m, x + 1); return t === ' ' ? 3 : m || 5; };
const tekstbredde = s => [...s].reduce((n, t) => n + bredde(t) + 1, -1);
function skriv(c, s, x, y, f, o = {}) {
  const k = o.skala || 1; x = Math.round(x - tekstbredde(s) * k * (o.just || 0));
  for (const t of s) {
    const q = t.charCodeAt(0);
    for (let j = 0; j < 12; j++) for (let i = 0; i < 8; i++) if (SKRIFT.a((q % 16) * 8 + i, (q >> 4) * 12 + j)) {
      if (o.skygge) c.flate(x + i * k, y + (j + 1) * k, k, k, o.skygge);
    }
    for (let j = 0; j < 12; j++) for (let i = 0; i < 8; i++) if (SKRIFT.a((q % 16) * 8 + i, (q >> 4) * 12 + j)) c.flate(x + i * k, y + j * k, k, k, f);
    x += (bredde(t) + 1) * k;
  }
}

SKRIFT = lagSkrift();
module.exports = { Bilde, R, BLEKK, E, P, K, S, tilfeldig, rgb, skriv, tekstbredde };
