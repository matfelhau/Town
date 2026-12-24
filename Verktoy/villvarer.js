// Varene fra landene langt ute, slik de vises i panelet, som i_0 til i_4. Navnet er iv_ og tallet i villvarer::Slag.
'use strict';
const { E, K, S, F, W, rampe, ny, form } = require('./kunst.js');
const KANT = '#0a0a1e', DADDEL = rampe('#2c0f1c', '#7a3420', '#b8622c', '#f4bc6c'), FEIKEN = rampe('#3a0a2a', '#a81c4c', '#e0446a', '#ffb0a8');
const VARE = [
  // en klase dadler på en gyllen stilk
  u => { u.strek([[11, 0], [11, 5]], F.gul[4]); u.strek([[12, 0], [12, 4]], F.gul[2]); u.strek([[11, 3], [4, 6]], F.gul[3]); u.strek([[12, 3], [19, 6]], F.gul[3]);
    [[3.6, 9.8], [18.4, 9.8], [8, 10.4], [14.4, 10.4], [11.2, 12.2]].forEach(([x, y], i) => { form(u, E(x, y, 2.3, 4.2), DADDEL, { rund: 3, lys: i === 4 ? 0.08 : -0.04 }); u.flate(Math.round(x) - 1, Math.round(y) - 2, 1, 3, DADDEL[DADDEL.length - 1]); }); },
  // to kaktusfrukter, den ene delt
  u => { form(u, K([[4, 4], [10, 4], [12, 9], [9, 16], [5, 16], [2, 9]]), FEIKEN, { rund: 4, lys: 0.06 }); [[5, 7], [8, 9], [5, 12], [9, 13]].forEach(([x, y]) => u.p(x, y, F.gul[5])); u.flate(4, 3, 7, 1, F.gronn[3]); [4, 7, 10].forEach(x => u.p(x, 2, F.gronn[5]));
    form(u, E(16.4, 11, 4.4, 5.4), FEIKEN, { rund: 3, lys: -0.05 }); u.mal(E(16.4, 11, 2.9, 3.9), FEIKEN[FEIKEN.length - 1]); [[15, 9], [17, 11], [15, 13]].forEach(([x, y]) => u.p(x, y, KANT)); },
];
function villvarer(legg) { VARE.forEach((f, i) => legg('iv_' + i, ny(22, 18, u => { f(u); u.kontur(KANT); }), 11, 16)); }
module.exports = { villvarer };
