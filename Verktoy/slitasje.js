// Slitte hus: små bilder som legges oppå husdelene. Tak og vegger slites av været til noen lapper dem.
// Fotpunktet er midt i bildet, så skjermen kan legge dem hvor som helst på taket eller veggen
'use strict';
const { Bilde, E, P, F, INK, rampe, tone, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js');
const MOSE = rampe('#12302c', '#2c5a38', '#5c8a3c', '#a8c050'), MORK = '#120e20', SPERRE = rampe('#160f24', '#33222e', '#5a3c38', '#8a6448');
// takstein som har falt av: mørkt bord under, med lys kant på steinen nedenfor
const tegl = u => { for (const [x, y] of [[3, 2], [13, 2], [8, 8], [27, 8], [22, 14], [36, 14], [32, 2]]) { u.flate(x, y, 9, 5, SPERRE[2]); u.flate(x, y, 9, 1, MORK); u.flate(x, y + 3, 9, 1, SPERRE[1]); u.p(x + 4, y + 2, SPERRE[4]); u.flate(x, y + 5, 9, 1, '#00000050'.slice(0, 7), 90); } };
// hull i taket: man ser rett inn mellom sperrene
const hull = u => { const inne = (x, y, k) => ((x - 24) / (21 - k)) ** 2 + ((y - 15) / (12 - k)) ** 2 < 0.72 + mykstoy(Math.floor(x / 5) * 1.3, Math.floor(y / 6) * 1.7, 4) * 0.5; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (inne(x, y, 0)) u.p(x, y, inne(x, y, 2) ? (x % 11 < 3 ? SPERRE[x % 11 === 0 ? 3 : 2] : MORK) : SPERRE[1]); for (const [x, y, l] of [[7, 18, 12], [28, 9, 10]]) planke(u, x, y, l, 4, F.tre, x, { lys: -0.1 }); };
const lapp = u => { [[2, 3, 26], [4, 9, 25], [1, 15, 27]].forEach(([x, y, l], i) => { u.flate(x - 1, y - 1, l + 2, 8, INK); planke(u, x, y, l, 6, F.tre, i + 12, { lys: 0.1, spiker: 1 }); }); };
const sprekk = u => { let x = 9; for (let y = 1; y < 30; y++) { x += Math.round((stoy(y, 3, 9) - 0.5) * 2.6); x = Math.max(4, Math.min(14, x)); u.p(x, y, MORK); if (y > 6 && y < 22) u.p(x + 1, y, SPERRE[1]); u.p(x - 1, y, '#ffffff', 60); if (y === 11 || y === 19) for (let k = 1; k < 5; k++) u.p(x + (y === 11 ? k : -k), y + k, MORK); } };
const mose = u => lov(u, [[10, 8, 9, 4], [24, 6, 11, 4], [36, 9, 8, 3]], MOSE, 5);
const skodde = u => { for (const [x0, y0, x1, y1] of [[2, 5, 27, 19], [3, 20, 26, 6]]) { const n = 26; for (let i = 0; i <= n; i++) { const x = Math.round(x0 + (x1 - x0) * i / n), y = Math.round(y0 + (y1 - y0) * i / n); u.flate(x, y - 1, 1, 7, INK); u.flate(x, y, 1, 5, F.tre[3 + (stoy(i, 2, x0) > 0.7 ? 1 : 0)]); u.p(x, y, F.tre[5]); } } [[4, 7], [25, 18], [5, 21], [24, 9]].forEach(([x, y]) => u.p(x, y, F.jern[5])); };
const BILDER = { h_slitt_tegl: [48, 21, tegl], h_slitt_hull: [48, 30, hull], h_slitt_lapp: [31, 23, lapp], h_slitt_sprekk: [19, 31, sprekk], h_slitt_mose: [46, 15, mose], h_slitt_skodde: [30, 27, skodde] };
function slitasje(legg) { for (const [n, [b, h, f]] of Object.entries(BILDER)) legg(n, ny(b, h, f), Math.floor(b / 2), Math.floor(h / 2)); }
module.exports = { slitasje };
if (require.main === module) { // prøveark: node Verktoy/slitasje.js <fil>
  const { ark } = require('./arkles.js'), c = new Bilde(520, 190), b = {}; slitasje((n, u, fx, fy) => { b[n] = { u, fx, fy }; }); const s = (n, x, y) => { const q = b[n] || ark(n); if (!q) throw Error(n); c.legg(q.u, x - q.fx, y - q.fy); };
  c.flate(0, 0, 520, 190, '#2f7d4c'); [['tommer', 'rod'], ['puss', 'gul'], ['stein', 'bla']].forEach(([v, t], i) => { const X = 85 + i * 172, G = 172; s('h_pipe', X, G); s('h_vegg_' + v, X, G); s('h_dor_gront', X, G); s('h_vindu', X - 39, G - 18); s('h_vindu', X + 40, G - 18); s('h_tak_' + t, X, G);
    s('h_slitt_mose', X - 28, G - 78); s('h_slitt_tegl', X + 18, G - 104); if (i > 0) { s('h_slitt_lapp', X - 30, G - 104); s('h_slitt_sprekk', X - 22, G - 40); } if (i > 1) { s('h_slitt_hull', X + 32, G - 84); s('h_slitt_skodde', X + 40, G - 32); } });
  require('fs').writeFileSync(process.argv[2], c.skala(2).png()); }
