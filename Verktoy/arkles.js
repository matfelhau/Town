// Henter ett bilde fra det ferdige arket, så prøvearkene kan vise nye ting sammen med det som finnes: ark('hus') gir { u, fx, fy }
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib'), { Bilde } = require('./kunst.js'), MAPPE = path.join(__dirname, '..', 'Content', 'Bilder');
const LEST = {};
// De ferdige figurene (f_) har sitt eget ark
function les(navn) {
  if (LEST[navn]) return LEST[navn]; let A;
  const d = fs.readFileSync(path.join(MAPPE, navn + '.png')), b = d.readUInt32BE(16), h = d.readUInt32BE(20), k = d[25] === 6 ? 4 : 3, z = []; for (let i = 8; i < d.length;) { const n = d.readUInt32BE(i); if (d.toString('latin1', i + 4, i + 8) === 'IDAT') z.push(d.subarray(i + 8, i + 8 + n)); i += n + 12; }
  const r = zlib.inflateSync(Buffer.concat(z)), l = b * k; A = { b, k, d: Buffer.alloc(l * h) }; for (let y = 0; y < h; y++) { const t = r[y * (l + 1)]; for (let x = 0; x < l; x++) { const a = x >= k ? A.d[y * l + x - k] : 0, o = y ? A.d[(y - 1) * l + x] : 0, e = y && x >= k ? A.d[(y - 1) * l + x - k] : 0, p = a + o - e, q = [a, o, e].sort((m, n) => Math.abs(p - m) - Math.abs(p - n))[0]; A.d[y * l + x] = r[y * (l + 1) + 1 + x] + [0, a, o, (a + o) >> 1, q][t]; } }
  return LEST[navn] = { A, R: new Map(fs.readFileSync(path.join(MAPPE, navn + '.txt'), 'utf8').split('\n').map(s => s.split(' ')).map(([n, ...t]) => [n, t.map(Number)])) };
}
function ark(n) { const { A, R } = les(n.startsWith('f_') ? 'folkeark' : 'ark'), q = R.get(n); if (!q) return; const [X, Y, b, h, fx, fy] = q, u = new Bilde(b, h); for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) for (let e = 0; e < 4; e++) u.d[(y * b + x) * 4 + e] = e < A.k ? A.d[((Y + y) * A.b + X + x) * A.k + e] : 255; return { u, fx, fy }; }
module.exports = { ark };
