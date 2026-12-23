// Ansikter av løse lag: form, kinn, øyne, bryn, nese, munn og småting. deler.js kan legge dem i deler.bin, og Drakt setter dem sammen.
// Rekkefølge: ansikt, kinn, fregner, rynker, skjegg, munn, nese, øyne, bryn, småting. Lerret og plassering er som i ansikt() i figurer.js, og farger tas bare fra de samme blandingene, så deler.js kjenner dem igjen.
// Navn: ansikt_k_2, kinn_k, oye_k_3_aapne, oye_k_3_lukket, bryn_k_1, bryn_k_1_gammel, nese_k_4, munn_k_2, munn_k_2_tenner, munn_k_2_snakk. k kvinne, m mann, c barn. Nummer 0 er ansiktet alle har hatt til nå.
// Alle har fem av hver del, og samme nummer er samme trekk hos k, m og c, så det kan arves:
//   ansikt 0 ovalt, 1 rundt, 2 hjerteformet, 3 kantet, 4 langt.   oye 0 vanlige, 1 store og runde, 2 mandelformede, 3 tunge lokk, 4 rolige.   bryn 0 vanlige, 1 høy bue, 2 rette, 3 kraftige, 4 skrå
//   nese 0 vanlig, 1 liten, 2 lang og rett, 3 bred, 4 bøyd.   munn 0 vanlig, 1 bred, 2 fyldig, 3 skjevt smil, 4 liten
'use strict';
const { Bilde, E, K, F, INK, W, bland, form } = require('./kunst.js'), { HAAR } = require('./figurer.js');
const SVART = '#1b1222', ISSE = [[22, 10], [30, 6.5], [38, 10]], par = q => q.map(([x, y]) => [60 - x, y]).reverse();
// høyre side av ansiktet fra tinningen til haken. Tinning og isse er like for alle, så håret passer
const FORM = {
  k: [[[39.2, 17], [38, 23.5], [33.6, 28.6]], [[39.4, 17], [39, 24], [34.8, 28.8]], [[39.2, 16.5], [37.4, 22.5], [32.6, 28.4]], [[39.2, 17], [38.6, 24.6], [34.4, 29.4]], [[38.8, 17], [37.6, 24.4], [33, 30.2]]],
  m: [[[39.4, 17], [38.8, 24], [35, 29]], [[39.6, 17], [39.6, 24.4], [35.8, 29.2]], [[39.2, 17], [37.6, 23.6], [33.4, 29.4]], [[39.4, 17], [39.2, 25.4], [36, 30], [32.6, 31.2]], [[39.2, 17], [38.4, 25], [34.6, 30.6]]],
  c: [[[39.4, 18], [38, 25], [33.5, 29]], [[39.8, 18], [39.4, 25.2], [34.4, 29.2]], [[39.4, 18], [37.4, 24], [32.8, 28.8]], [[39.4, 18], [38.8, 25.4], [34.6, 29.4]], [[39, 18], [37.8, 25], [33.4, 29.8]]],
}, HAKE = { k: [30, 30, 30.6, 30, 31.6], m: [30.6, 30.4, 31, 31.4, 32.2], c: [29.6, 29.8, 29.8, 29.8, 30.6] };
// øynene leses utenfra og inn for venstre øye, og speiles for høyre. k vippe og kant, D mørk iris, i iris, l lys iris, w det hvite, s skygge i huden. Første tall er øverste rad
const OYE = {
  k: [[17, 'kkkk.', 'kDDDk', '.wDiw', '.wilw'], [17, '.kkk.', 'kDDDk', 'kwDiw', '.wilw', '..ww.'], [16, 'k....', 'kkkk.', '.DDDk', '.wilw', '..ww.'], [17, 'ssss.', 'kkkkk', '.wDDw', '.wilw'], [17, '.kkkk', 'kDDDk', 'kwDiw', '..ilw']],
  m: [[18, 'kkkk.', '.wDDw', '.wilw'], [17, '.kkk.', 'kwDDw', '.wDiw', '..lw.'], [17, 'k....', '.kkkk', '.wDDw', '..ilw'], [17, 'ssss.', 'kkkk.', '.wDDw', '.wilw'], [18, '.kkkk', 'kwDDw', '..il.']],
  c: [[18, '.kkk.', 'kDDDk', '.Dii.', '.wlw.'], [17, '.kkk.', 'kDDDk', 'wDDDw', 'wDiiw', '.wlw.'], [17, 'k....', 'kkkk.', '.DDDk', '.wilw'], [17, 'ssss.', 'kkkk.', '.DDDk', '.wiw.'], [18, '.kkkk', 'kDDDk', '..il.']],
};
// brynene for venstre side, og det samme speilet på høyre
const BRYN = {
  k: [[[[23, 15], [25, 14], [27, 14]]], [[[22, 15], [24, 13], [26, 13], [27, 14]]], [[[23, 14], [27, 14]]], [[[23, 15], [25, 14], [27, 14]], [[24, 15], [27, 15]]], [[[23, 14], [25, 14], [27, 15]]]],
  m: [[[[23, 16], [27, 16]], [[24, 15], [26, 15]]], [[[22, 16], [24, 15], [27, 15]], [[24, 14], [26, 14]]], [[[23, 15], [27, 15]]], [[[22, 16], [27, 16]], [[23, 15], [27, 15]], [[24, 14], [25, 14]]], [[[23, 15], [25, 15], [27, 16]], [[24, 14], [25, 14]]]],
  c: [[[[24, 15], [26, 15]]], [[[23, 15], [25, 14], [26, 14]]], [[[23, 15], [27, 15]]], [[[23, 15], [27, 15]], [[24, 14], [26, 14]]], [[[24, 14], [25, 14], [27, 15]]]],
};
// piksler som [x, y, tone], der m er den mørkeste kanten
const NESE = {
  v: [[[31, 21, 6], [32, 22, 2], [32, 23, 2], [31, 23, 'm']], [[31, 21, 5], [31, 22, 6], [30, 23, 'm'], [32, 23, 'm'], [31, 23, 3]], [[31, 18, 5], [31, 19, 5], [31, 20, 6], [31, 21, 6], [32, 19, 3], [32, 20, 3], [32, 21, 2], [32, 22, 2], [31, 23, 'm'], [32, 23, 2]], [[31, 20, 5], [31, 21, 6], [30, 22, 5], [29, 22, 3], [33, 22, 2], [29, 23, 2], [30, 23, 'm'], [31, 23, 3], [32, 23, 'm'], [33, 23, 2]], [[31, 18, 5], [32, 19, 6], [32, 20, 6], [33, 20, 2], [33, 21, 2], [33, 22, 2], [32, 23, 'm'], [31, 23, 'm']]],
  c: [[[30, 23, 2], [31, 23, 2]], [[31, 22, 6], [31, 23, 2]], [[31, 20, 5], [31, 21, 6], [31, 22, 6], [32, 22, 3], [31, 23, 2], [32, 23, 2]], [[30, 22, 6], [29, 23, 2], [30, 23, 3], [31, 23, 3], [32, 23, 2]], [[31, 20, 5], [32, 21, 6], [32, 22, 3], [31, 23, 2], [32, 23, 2]]],
};
const speil = q => q.map(([x, y]) => [61 - x, y]);
const oye = (o, a, n, lukk) => u => { const r = OYE[a][n], ey = r[0], h = F[o.hud], c = { k: SVART, D: bland(o.iris, SVART, 0.6), i: o.iris, l: bland(o.iris, '#ffffff', 0.35), w: '#eee4e2', s: h[3] };
  [[23, 1], [38, -1]].forEach(([x, v], s) => { if (lukk) { const y = a === 'k' ? 19 : 20; u.p(x, y, SVART); u.p(x + v * 4, y, SVART); u.strek([[x + v, y + 1], [x + v * 3, y + 1]], SVART); return; }
    r.slice(1).forEach((t, j) => [...t].forEach((e, i) => { if (e !== '.') u.p(x + v * i, ey + j, c[e]); })); const g = r.slice(1).findIndex(t => t.includes('D')); u.p(s ? 35 : 25, ey + g, W); if (a === 'k' && n < 2 && !o.gammel) u.p(x - v, ey, SVART); }); };
const bryn = (o, a, n, gammel) => u => { const r = HAAR[o.harf], f = gammel ? r[2] : bland(r[1], SVART, 0.25); BRYN[a][n].forEach(q => { u.strek(q, f); u.strek(speil(q), f); }); };
// munnen er bredde rundt midten, og hvor mye leppe det er. s er smilet, t når tennene vises, p når personen prater
const munn = (o, a, n, st) => u => { const h = F[o.hud], mork = bland(h[1], INK, 0.35), k = a === 'k', lep = k ? bland(o.leppe, h[3], 0.25) : bland(h[2], '#8a2f35', 0.4), over = bland(lep, mork, 0.45), f = (x, y, b, c) => u.flate(x, y, b, 1, c), hj = (x, X, y) => { u.p(x, y, mork); u.p(X, y, mork); };
  if (st === 'snakk') { const b = [6, 8, 6, 6, 4][n], x = 31 - b / 2, X = x + b - 1; f(x, 25, b, n === 2 ? W : '#4c1420'); f(x, 26, b, n === 2 ? '#4c1420' : W); f(x, 27, b, '#7a2230'); f(x + 1, 28, b - 2, k ? lep : '#d8605c'); if (n === 2) f(x, 24, b, k ? lep : h[2]); hj(x - 1, X + 1, 25); return; }
  if (st === 'tenner') { const [x, b, y] = [[28, 6, 25], [27, 8, 25], [28, 6, 25], [29, 5, 25], [29, 4, 25]][n]; f(x, y, b, W); hj(x - 1, x + b, n === 1 ? y - 1 : y); f(x + 1, y + 1, b - 2, k ? lep : mork); u.p(x, y + 1, mork); u.p(x + b - 1, y + 1, mork); if (n === 2) { f(29, 24, 4, k ? lep : h[2]); f(29, 27, 4, lep); } if (n === 3) { u.p(34, 24, mork); u.p(28, 25, mork); } return; }
  if (a === 'c') { [() => { hj(28, 33, 25); f(29, 26, 4, mork); }, () => { hj(27, 34, 24); hj(28, 33, 25); f(29, 26, 4, mork); }, () => { hj(28, 33, 25); f(29, 26, 4, mork); f(29, 27, 4, h[3]); }, () => { f(28, 26, 5, mork); u.p(33, 25, mork); u.p(34, 24, mork); }, () => { hj(29, 32, 25); f(30, 26, 2, mork); }][n](); return; }
  if (k) [() => { hj(28, 33, 25); f(29, 25, 4, over); f(29, 26, 4, lep); }, () => { hj(27, 34, 25); f(29, 25, 4, over); f(28, 26, 6, lep); }, () => { f(29, 25, 4, over); hj(28, 33, 26); f(29, 26, 4, lep); f(29, 27, 4, lep); }, () => { u.p(28, 26, mork); f(29, 26, 4, lep); f(29, 25, 3, over); u.p(33, 25, mork); u.p(34, 24, mork); }, () => { hj(29, 32, 25); f(30, 25, 2, over); f(30, 26, 2, lep); }][n]();
  else [() => { hj(27, 34, 25); f(28, 26, 5, mork); u.p(33, 26, mork); f(29, 28, 3, h[3]); }, () => { hj(26, 35, 24); hj(27, 34, 25); f(28, 26, 6, mork); f(29, 28, 4, h[3]); }, () => { f(29, 25, 4, h[2]); f(28, 26, 6, mork); f(29, 27, 4, lep); }, () => { f(28, 26, 5, mork); u.p(33, 25, mork); u.p(34, 24, mork); f(29, 28, 3, h[3]); }, () => { f(28, 26, 6, mork); f(29, 27, 4, h[3]); }][n]();
  if (k) u.p(30, n === 2 ? 27 : 26, bland(lep, '#ffffff', 0.4)); };
const hode = (o, a, n) => u => { const h = F[o.hud], q = FORM[a][n]; form(u, [E(20.2, 20, 1.9, 2.7), E(39.8, 20, 1.9, 2.7)], h, { rund: 2, prikk: 0.12, lys: 0.08 }); form(u, K([...ISSE, ...q, [30, HAKE[a][n]], ...par(q)]), h, { rund: 8, prikk: 0.12, lys: 0.12 }); if (a === 'm' && n === 3) u.flate(30, 29, 1, 2, h[3]); };
const kinn = (o, a) => u => { const f = bland(F[o.hud][4], '#f0506a', a === 'm' ? 0.18 : 0.36); u.flate(a === 'k' ? 23 : 22, 22, 3, 1, f); u.flate(35, 22, 3, 1, f); };

// Alle lagene som [navn, tegn(u)]. o har fargene: hud, harf, iris og leppe
function ansiktsdeler(o) { const ut = [];
  for (const a of ['k', 'm', 'c']) { ut.push(['kinn_' + a, kinn(o, a)]); const ta = (navn, n, f) => { for (let i = 0; i < n; i++) f(navn + '_' + a + '_' + i, i); };
    ta('ansikt', FORM[a].length, (s, i) => ut.push([s, hode(o, a, i)])); ta('oye', OYE[a].length, (s, i) => ut.push([s + '_aapne', oye(o, a, i)], [s + '_lukket', oye(o, a, i, 1)])); ta('bryn', BRYN[a].length, (s, i) => { ut.push([s, bryn(o, a, i)]); if (a !== 'c') ut.push([s + '_gammel', bryn(o, a, i, 1)]); });
    ta('nese', 5, (s, i) => ut.push([s, u => { const h = F[o.hud]; if (a === 'm' && i < 2) { u.p(30, 23, h[2]); u.p(32, 21, h[2]); } NESE[a === 'c' ? 'c' : 'v'][i].forEach(([x, y, t]) => u.p(x, y, t === 'm' ? bland(h[1], INK, 0.35) : h[t])); }]));
    ta('munn', 5, (s, i) => { for (const st of a === 'c' ? ['smil', 'snakk'] : ['smil', 'tenner', 'snakk']) ut.push([s + (st === 'smil' ? '' : '_' + st), munn(o, a, i, st)]); }); }
  ut.push(['foflekk', u => u.p(35, 24, F[o.hud][1])], ['smilehull', u => { u.p(26, 25, F[o.hud][2]); u.p(35, 25, F[o.hud][2]); }]); return ut; }
const ANTALL = 5;
module.exports = { ansiktsdeler, ANTALL };
if (require.main === module) { // prøveark med hodene: node Verktoy/ansiktsdeler.js <fil>. Hver rad bytter ut én del, og den siste blander dem
  const DEL = ['ansikt', 'oye', 'bryn', 'nese', 'munn', 'blandet'], c = new Bilde(15 * 34, DEL.length * 34), H = ['hudA', 'hudD', 'hudC', 'hudB', 'hudE']; c.flate(0, 0, c.b, c.h, '#2f7d4c');
  DEL.forEach((d, j) => ['k', 'm', 'c'].forEach((a, g) => { for (let i = 0; i < ANTALL; i++) { const u = new Bilde(60, 60), t = Object.fromEntries(ansiktsdeler({ hud: H[(i + g + j) % 5], harf: 'brun', iris: '#4a8a5a', leppe: '#c8404e' })), n = k => d === k ? i : d === 'blandet' ? (i * 2 + DEL.indexOf(k) * 3) % 5 : 0;
    t[`ansikt_${a}_${n('ansikt')}`](u); t['kinn_' + a](u); t[`munn_${a}_${n('munn')}`](u); t[`nese_${a}_${n('nese')}`](u); t[`oye_${a}_${n('oye')}_aapne`](u); t[`bryn_${a}_${n('bryn')}`](u); c.legg(u, (g * 5 + i) * 34 - 13, j * 34 - 2); } }));
  require('fs').writeFileSync(process.argv[2], c.skala(4).png()); }
