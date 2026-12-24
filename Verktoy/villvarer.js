// Varene fra landene langt ute, slik de vises i panelet, som i_0 til i_4. Navnet er iv_ og tallet i villvarer::Slag.
'use strict';
const { E, K, S, F, W, rampe, ny, form } = require('./kunst.js');
const KANT = '#0a0a1e', DADDEL = rampe('#2c0f1c', '#7a3420', '#b8622c', '#f4bc6c'), FEIKEN = rampe('#3a0a2a', '#a81c4c', '#e0446a', '#ffb0a8');
const BANAN = rampe('#5a3208', '#c07a14', '#f4c430', '#fff2a0'), BLAD = rampe('#0c2c22', '#1f6a3a', '#3fa64a', '#a4e070'), AKS = rampe('#34105a', '#7a34b4', '#b06ae6', '#f0c8ff'), SVOVEL = rampe('#5a4a08', '#c0a010', '#f2dc30', '#fffbb0'), SALT = rampe('#5a5488', '#a8a4d0', '#e4e4f6', '#ffffff'), SEKK = rampe('#3c2412', '#8a5a30', '#c08c50', '#ecc88c'), STEIN = rampe('#262838', '#5a5c70', '#8c90a4', '#c4c8d8');
const VARE = [
  // en klase dadler på en gyllen stilk
  u => { u.strek([[11, 0], [11, 5]], F.gul[4]); u.strek([[12, 0], [12, 4]], F.gul[2]); u.strek([[11, 3], [4, 6]], F.gul[3]); u.strek([[12, 3], [19, 6]], F.gul[3]);
    [[3.6, 9.8], [18.4, 9.8], [8, 10.4], [14.4, 10.4], [11.2, 12.2]].forEach(([x, y], i) => { form(u, E(x, y, 2.3, 4.2), DADDEL, { rund: 3, lys: i === 4 ? 0.08 : -0.04 }); u.flate(Math.round(x) - 1, Math.round(y) - 2, 1, 3, DADDEL[DADDEL.length - 1]); }); },
  // to kaktusfrukter, den ene delt
  u => { form(u, K([[4, 4], [10, 4], [12, 9], [9, 16], [5, 16], [2, 9]]), FEIKEN, { rund: 4, lys: 0.06 }); [[5, 7], [8, 9], [5, 12], [9, 13]].forEach(([x, y]) => u.p(x, y, F.gul[5])); u.flate(4, 3, 7, 1, F.gronn[3]); [4, 7, 10].forEach(x => u.p(x, 2, F.gronn[5]));
    form(u, E(16.4, 11, 4.4, 5.4), FEIKEN, { rund: 3, lys: -0.05 }); u.mal(E(16.4, 11, 2.9, 3.9), FEIKEN[FEIKEN.length - 1]); [[15, 9], [17, 11], [15, 13]].forEach(([x, y]) => u.p(x, y, KANT)); },
  // tre bananer i en klase, med mørke tupper
  u => { [[[13, 2], [17, 5], [19, 10], [16, 15], [13, 16], [15, 11], [14, 7], [11, 4]], [[12, 2], [13, 6], [12, 11], [8, 15], [5, 15], [9, 11], [10, 7], [10, 3]], [[11, 2], [9, 7], [6, 10], [2, 11], [1, 9], [5, 7], [8, 4], [10, 2]]].forEach((p, i) => form(u, K(p), BANAN, { rund: 3, lys: [-0.08, 0.02, 0.1][i] }));
    u.mal(E(12, 2, 1.8, 1.6), BANAN[0]); [[14, 15], [6, 15], [1, 10]].forEach(([x, y]) => u.mal(E(x, y, 0.9, 0.9), BANAN[0])); },
  // tre kvister av legeplanten med spisse blad og fiolette blomsteraks, bundet med hyssing
  u => { [[[11, 16], [4, 5]], [[11, 16], [18, 5]], [[11, 16], [11, 4]]].forEach(p => { u.strek(p, BLAD[1]); });
    [[[10, 13], [4, 13], [1, 10], [6, 10]], [[12, 13], [18, 13], [21, 10], [16, 10]], [[9, 11], [5, 9], [4, 7], [8, 8]], [[13, 11], [17, 9], [18, 7], [14, 8]], [[11, 11], [9, 9], [11, 6], [13, 9]]].forEach((p, i) => form(u, K(p), BLAD, { rund: 2, lys: i === 4 ? 0.12 : i > 1 ? 0.05 : -0.05 }));
    [[4, 4, 1.9, 3], [18, 4, 1.9, 3], [11, 3.6, 2.1, 3.6]].forEach(([x, y, a, b]) => { form(u, E(x, y, a, b), AKS, { rund: 2, lys: 0.06 }); });
    u.strek([[9, 14], [13, 14]], F.gul[4]); u.strek([[9, 15], [13, 15]], F.gul[2]); },
  // spisse krystaller av svovel på en grå stein, med en lys og en mørk side hver
  u => { form(u, K([[1, 16], [3, 13], [18, 13], [21, 16]]), STEIN, { rund: 2, lys: -0.02 });
    [[5, 6, 2.6, 14], [17, 7, 2.6, 14], [11, 1, 3.4, 15]].forEach(([x, y, b, bunn]) => { u.mal(K([[x, y], [x, bunn], [x - b, bunn], [x - b, y + 4]]), SVOVEL[4]); u.mal(K([[x, y], [x + b, y + 4], [x + b, bunn], [x, bunn]]), SVOVEL[2]); u.strek([[x - b + 1, y + 4], [x - 1, y + 1]], SVOVEL[SVOVEL.length - 1]); u.strek([[x + Math.floor(b), y + 5], [x + Math.floor(b), bunn - 1]], SVOVEL[1]); }); },
  // en åpen sekk full av salt
  u => { form(u, K([[4, 8], [18, 8], [20, 13], [18, 17], [4, 17], [2, 13]]), SEKK, { rund: 4, lys: 0 }); form(u, K([[4, 8], [7, 4], [11, 2], [15, 4], [18, 8]]), SALT, { rund: 3, lys: 0.08 });
    u.strek([[4, 8], [18, 8]], SEKK[SEKK.length - 1]); u.strek([[4, 9], [18, 9]], SEKK[1]); [[9, 5], [12, 4], [14, 6], [7, 7], [11, 7]].forEach(([x, y], k) => u.strek([[x, y], [x, y]], k % 2 ? '#ffffff' : SALT[2])); u.strek([[8, 11], [7, 15]], SEKK[1]); u.strek([[14, 11], [15, 15]], SEKK[1]); },
];
function villvarer(legg) { VARE.forEach((f, i) => legg('iv_' + i, ny(22, 18, u => { f(u); u.kontur(KANT); }), 11, 16)); }
module.exports = { villvarer };
