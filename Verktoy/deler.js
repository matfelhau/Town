// Lager Content/Bilder/deler.bin: hår, ansikt, klær og bein som løse lag, uten farger. Kjerne/Drakt.cpp setter dem sammen til en figur. Kjør: node Verktoy/deler.js
// Hver piksel er ett tall. 0 er tom, 1 til 128 er en plass (8 for hver: sju toner og kanten), 129 til 253 er faste farger, og 254 er skjeggstubb over det som ligger under.
// Lagene tegnes med de samme funksjonene som figurene i figurer.js, men med merkefarger som etterpå blir til plasser.
'use strict';
const fs = require('fs'), path = require('path'), { Bilde, E, P, K, S, F, INK, W, bland, rampe, form } = require('./kunst.js'), f = require('./figurer.js'), { T, HAAR, BAK, FORAN, HATT, lokk, krus, tvinn, FOLD } = f, nytt = require('./klesdeler.js');
// samme rekkefølge som Plass i Drakt.h
const PLASS = ['HUD', 'HAAR', 'TOPP', 'ARM', 'LAG', 'BUNN', 'SKO', 'HATT', 'SKJERF', 'HAAND', 'PYNT', 'HUDX', 'OYE', 'LEPPE', 'HAARX', 'EKSTRA'], kode = new Map(), hx = v => v.toString(16).padStart(2, '0');
const merk = (farge, k) => { if (kode.has(farge) && kode.get(farge) !== k) throw Error('to plasser har samme merkefarge ' + farge); kode.set(farge, k); };
// farger som får stå som de er: rampene, kantene deres og noen få enkeltfarger
const ekte = new Set([INK, W, '#1b1222', '#eee4e2', '#4c1420', '#7a2230', '#d8605c', '#8a3a38', '#7a3030', '#1d1220', '#8a5a1c', ...[...Object.values(F), ...Object.values(T), ...Object.values(HAAR)].flatMap(r => [...r, bland(r[0], INK, 0.55)])]);
const M = {}; PLASS.forEach((n, s) => { M[n] = Array.from({ length: 7 }, (_, i) => '#' + hx(10 + s * 14) + hx(20 + i * 30) + 'fb'); M[n].forEach((c, i) => merk(c, 1 + s * 8 + i)); merk(bland(M[n][0], INK, 0.55), 1 + s * 8 + 7); T[n] = F[n] = HAAR[n] = M[n]; });
nytt.merkefarger(M); const X = (n, i, farge) => merk(farge, 1 + PLASS.indexOf(n) * 8 + i), h = M.HUD, lep = bland(M.LEPPE[0], h[3], 0.25);
X('HUDX', 0, bland(h[1], INK, 0.35)); X('HUDX', 1, bland(h[4], '#f0506a', 0.36)); X('HUDX', 2, bland(h[4], '#f0506a', 0.18)); X('HUDX', 3, bland(h[2], '#8a2f35', 0.4));
X('OYE', 1, M.OYE[1]); X('OYE', 0, bland(M.OYE[1], '#1b1222', 0.6)); X('OYE', 2, bland(M.OYE[1], '#ffffff', 0.35));
X('LEPPE', 1, lep); X('LEPPE', 2, bland(lep, bland(h[1], INK, 0.35), 0.45)); X('LEPPE', 3, bland(lep, '#ffffff', 0.4)); X('HAARX', 0, bland(M.HAAR[1], '#1b1222', 0.25));
const fast = [], STUBB = 254;
const tall = c => { if (kode.has(c)) return kode.get(c); if (!ekte.has(c)) throw Error('ukjent blanding av merkefarger ' + c); fast.push(c); const k = 128 + fast.length; if (k > 253) throw Error('for mange faste farger'); kode.set(c, k); return k; };
const deler = [];
// navn er det Drakt.cpp slår opp
function del(navn, tegn, bare) { const u = new Bilde(76, 76); tegn(u); let x0 = 99, y0 = 99, x1 = -1, y1 = -1; const d = new Uint8Array(76 * 76);
  for (let y = 0; y < 76; y++) for (let x = 0; x < 76; x++) { const q = (y * 76 + x) * 4; if (!u.d[q + 3]) continue; const c = '#' + hx(u.d[q]) + hx(u.d[q + 1]) + hx(u.d[q + 2]), k = c === '#010203' ? STUBB : tall(c); if (bare && !bare(k, x, y)) continue; d[y * 76 + x] = k; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
  if (x1 < 0) throw Error('tomt lag ' + navn); if (deler.some(e => e.navn === navn)) throw Error('to lag heter ' + navn); const b = x1 - x0 + 1, hh = y1 - y0 + 1, p = Buffer.alloc(b * hh); for (let y = 0; y < hh; y++) for (let x = 0; x < b; x++) p[y * b + x] = d[(y0 + y) * 76 + x0 + x]; deler.push({ navn, x: x0, y: y0, b, h: hh, p }); }
// det som er annerledes når noe legges til
const forskjell = (navn, for_, etter) => { const a = new Bilde(76, 76), b = new Bilde(76, 76); for_(a); etter(b); del(navn, u => { for (let i = 0; i < a.d.length; i += 4) if (a.d[i] !== b.d[i] || a.d[i + 1] !== b.d[i + 1] || a.d[i + 2] !== b.d[i + 2] || a.d[i + 3] !== b.d[i + 3]) u.d.set(b.d.subarray(i, i + 4), i); }); };

// ---------------------------------------------------------------- kropper: k kvinne, l slank kvinne, f fyldig kvinne, m mann, b bred mann, t slank mann, r rund mann, c barn. Målene er forklart ved kropp() i figurer.js
const KROPP = { k: { kvinne: 1 }, m: {}, b: { bred: 1.15 }, c: { barn: 1 },
  l: { kvinne: 1, maal: { skuldre: 6.6, bryst: 6.3, liv: 4.2, hofter: 5.9, r: 2.1, w: 2.6, d: 3.2, skjort: 9.2 } }, f: { kvinne: 1, maal: { skuldre: 8.8, bryst: 9.9, liv: 8.4, hofter: 10.5, r: 3.3, w: 4.2, d: 4.9, skjort: 13.8 } },
  t: { maal: { skuldre: 8.2, bryst: 7.4, liv: 6.4, hofter: 5.9, r: 2.8, w: 3.2, d: 3.7 } }, r: { maal: { skuldre: 10.6, bryst: 13.2, liv: 13.6, hofter: 10.6, r: 3.7, w: 4.4, d: 5.3 } } }, felles = { hud: 'HUD', harf: 'HAAR', topp: 'TOPP', lag: 'LAG', bukse: 'BUNN', sko: 'SKO', baand: 'PYNT', bord: 'PYNT', belte: 'PYNT', vott: 'HAAND', iris: M.OYE[1], leppe: M.LEPPE[0] };
const q0 = { k: 0, m: 2, b: 3.4, c: 1, l: -0.9, f: 2.1, t: 0.6, r: 4.8 };
for (const [n, K_] of Object.entries(KROPP)) {
  const barn = n === 'c', o = { ...felles, ...K_, belte: undefined }, q = q0[n], s = ([x, y], v) => [v < 0 ? x - q : 60 - x + q, y + (barn ? 1 : 0)], tegnliv = barn ? barnekropp : voksenkropp;
  del('hals_' + n, u => f.hals(u, o));
  // armene, med ermer i egen plass, så de kan ha en annen farge enn livet
  const sving = [0, 2.5, -2.5], gaar = (p, v, g) => p.map((e, i) => { const [x, y] = s(e, v); return [x + g * i * 0.5, y - Math.abs(g) * i * 0.2]; });
  for (const [e, E_] of Object.entries({ l: {}, k: { kort: 1 }, t: { tykk: 1 } })) { const a = { ...o, ...E_, topp: 'ARM' };
    for (const [st, A] of Object.entries(barn ? { ned: { v: [[24, 34], [21, 38], [20.5, 42]] } } : f.ARMER)) for (const g of [0, 1, 2]) { del(`arm_${n}_${st}_v${g}_${e}`, u => f.arm(u, a, gaar(A.v, -1, sving[g]))); del(`arm_${n}_${st}_h${g}_${e}`, u => f.arm(u, a, gaar(A.v, 1, -sving[g]))); }
    const r = s(barn ? [24, 34] : [22.5, 37], 1); del(`arm_${n}_frem_${e}`, u => f.arm(u, a, barn ? [r, [41, 38], [45, 37]] : [r, [(r[0] + 51) / 2, (r[1] + 43) / 2 + 2.5], [49.4, 43.4]])); del(`arm_${n}_opp_${e}`, u => f.arm(u, a, barn ? [r, [41, 32], [43, 25]] : [r, [Math.max(r[0] + 4, 46), 35], [47, 25.8]]));
    del(`arm_${n}_skvett_${e}`, u => f.arm(u, a, [[37.5, 37], [46, 34], [46, 25]].map(([x, y]) => [60 - x, y]))); }
  // livet. ks, ls og fs er kvinner med skjørt eller kjole
  const liv = (navn, ekstra) => { const o1 = { ...o, ...ekstra }, tegn = tegnliv; del('liv_' + navn, u => tegn(u, o1)); const pluss = (p, e) => forskjell(`${p}_${navn}`, u => tegn(u, o1), u => tegn(u, { ...o1, ...e }));
    pluss('v', { krage: 'v' }); pluss('skjorte', { krage: 'skjorte' }); for (const p of ['vest', 'jakke', 'overall', 'seler', 'forkle', 'spenner']) pluss(p, { plagg: p }); pluss('belte', { belte: 'PYNT' });
    pluss('hoyhals', { hoyhals: 1 }); pluss('kaape', { kaape: 1 }); pluss('baerer', { baerer: 1 }); pluss('verktoy', { verktoy: 1 }); for (const p of Object.keys(nytt.LIV2)) pluss(p, { nytt: p }); };
  liv(n, {}); if (K_.kvinne) liv(n + 's', { skjort: 'BUNN' });
  // beina: gang 0 til 2, og sittende
  for (const [sn, sko] of Object.entries({ sko: {}, stovel: { stovel: 1 } })) for (const g of [0, 1, 2, 3]) { const st = { gang: g }, id = `${g === 3 ? 's' : g}_${sn}`, stov = u => { if (sko.stovel) stovler(u, n, g); };
    del(`bukse_${n}_${id}`, u => { g === 3 ? f.lar(u, o) : f.beina(u, o, st); stov(u); }); if (g < 3) del(`kne_${n}_${id}`, u => { f.beina(u, { ...o, kne: 1 }, st); stov(u); });
    if (K_.kvinne || barn) for (const [ln, L] of Object.entries({ kort: {}, lang: { langt: 1 } })) if (!(barn && L.langt) && !(g === 3 && L.langt)) { const a = { ...o, bukse: undefined, skjort: 'BUNN', ...L }; del(`skjort_${n}_${ln}_${id}`, u => { if (g === 3) { f.lar(u, a); stov(u); } else { const b = new Bilde(76, 76); f.beina(b, a, st); stov(b); const c = new Bilde(76, 76); f.beina(c, a, st); // støvlene skal ligge bak skjørtet
        for (let i = 0; i < b.d.length; i += 4) { const w = c.d.subarray(i, i + 4), foran = w[3] && (() => { const k = kode.get('#' + hx(w[0]) + hx(w[1]) + hx(w[2])); return k > 40 && k <= 48; })(); u.d.set(foran ? w : b.d.subarray(i, i + 4), i); } } }); } }
  for (const g of [0, 1, 2]) if (K_.kvinne || barn) for (const L of barn ? ['kort'] : ['kort', 'lang']) { const a = { ...o, bukse: undefined, skjort: 'BUNN', bord: undefined, langt: L === 'lang' }; forskjell(`bord_${n}_${L}_${g}`, u => f.beina(u, a, { gang: g }), u => f.beina(u, { ...a, bord: 'PYNT' }, { gang: g })); forskjell(`forklened_${n}_${L}_${g}`, u => f.beina(u, a, { gang: g }), u => f.beina(u, { ...a, plagg: 'forkle' }, { gang: g })); }
  const w = barn ? 8 : K_.maal ? Math.max(K_.maal.hofter + 2.6, K_.maal.liv + 0.8) : n === 'k' ? 9.4 : 10 * (K_.bred || 1), y0 = barn ? 42 : 48, y1 = barn ? 50 : 61; // skjøtet på kåper, og forkle over bukser
  del('skjot_' + n, u => form(u, K([[30 - w + 3, y0], [30 + w - 3, y0], [30 + w, y1 - 1], [30, y1 + 0.5], [30 - w, y1 - 1]]), M.LAG, { rund: 7, tekst: (x, y) => Math.abs(x - 30) < 0.8 ? -0.4 : FOLD(x, y) }));
  del('tunika_' + n, u => form(u, K([[30 - w + 3, y0], [30 + w - 3, y0], [30 + w - 0.6, y1 - 4], [30, y1 - 2.5], [30 - w + 0.6, y1 - 4]]), M.TOPP, { rund: 7, tekst: FOLD }));
  del('forklened_' + n, u => form(u, barn ? P([[25, 44], [35, 44], [36, 51], [24, 51]]) : P([[24, 48], [36, 48], [37, 60], [23, 60]]), M.LAG, { rund: 4, tekst: FOLD }));
  // det som henger over skuldrene
  const z = barn ? -2.4 : 0, Y = q => q.map(([x, y, ...r]) => [barn ? 30 + (x - 30) * 0.84 : x, y + z, ...r]);
  del('skjerf_' + n, u => { form(u, S(Y([[23, 32.4, 2.2], [30, 34.6, 2.6], [37, 32.4, 2.2]])), M.SKJERF, { rund: 3, tekst: x => (x >> 2) % 2 ? -0.16 : 0 }); form(u, S(Y([[34, 35, 2.2], [35, 40, 2.2], [34, barn ? 43 : 45, 2]])), M.SKJERF, { rund: 3, tekst: (x, y) => (y >> 2) % 2 ? -0.16 : 0 }); });
  del('sjal_' + n, u => form(u, K(Y([[20.5, 37], [24, 32], [30, 34.4], [36, 32], [39.5, 37], [36, 40], [30, 44], [24, 40]])), M.SKJERF, { rund: 4, tekst: tvinn }));
  del('torkle_' + n, u => { form(u, K(Y([[23, 32], [30, 34], [37, 32], [35, 36.4], [30, 40], [25, 36.4]])), M.SKJERF, { rund: 3 }); });
  del('pels_' + n, u => form(u, K(Y([[19, 36], [24, 31.6], [30, 34], [36, 31.6], [41, 36], [37, 39], [30, 37.4], [23, 39]])), T.graatre, { rund: 3, lys: 0.12, tekst: krus }));
  for (const [p, t] of Object.entries(nytt.HALS2)) del(`${p}_${n}`, u => t(u, M.SKJERF, M.PYNT, Y));
  del('kappe_' + n, u => form(u, barn ? K([[24, 32], [36, 32], [40, 42], [40.5, 50], [30, 52], [19.5, 50], [20, 42]]) : K([[22, 34], [38, 34], [43, 46], [44.5, 60], [30, 62], [15.5, 60], [17, 46]]), M.LAG, { rund: 7, lys: -0.1, tekst: FOLD }));
  del('kappekrage_' + n, u => { form(u, K(Y([[20, 38], [22.6, 33], [30, 35], [37.4, 33], [40, 38], [35, 38.4], [30, 40], [25, 38.4]])), M.LAG, { rund: 4 }); const y = barn ? 36 : 38; u.flate(29, y, 2, 2, F.messing[5]); u.p(29, y, F.messing[6]); });
}
// barnas overkropp, med plagg som på de voksne
function barnekropp(u, o = {}) { const t = M.TOPP, m = form(u, K([[24, 33], [30, 31.6], [36, 33], [36.4, 40], [36, 46], [24, 46], [23.6, 40]]), t, { rund: 6 }), L = M.LAG, B = { bare: m, rund: 4 };
  if (o.krage === 'v') { u.mal(P([[27.4, 31], [32.6, 31], [30, 35]]), h[3], m); u.strek([[27, 32], [30, 35]], t[6], m); u.strek([[33, 32], [30, 35]], t[1], m); }
  if (o.krage === 'skjorte') { form(u, [P([[26, 31], [30, 33], [27.6, 36]]), P([[34, 31], [30, 33], [32.4, 36]])], t, { rund: 2, lys: 0.16 }); u.strek([[30, 36], [30, 45]], t[1], m); [38, 42].forEach(y => u.p(31, y, t[6])); }
  if (o.plagg === 'vest') [[[20, 31], [27, 31], [28.4, 37], [28.4, 47], [20, 47]], [[40, 31], [33, 31], [31.6, 37], [31.6, 47], [40, 47]]].forEach(q => form(u, P(q), L, B));
  if (o.plagg === 'jakke') { [[[20, 31], [28, 31], [28.6, 36], [28, 47], [20, 47]], [[40, 31], [32, 31], [31.4, 36], [32, 47], [40, 47]]].forEach(q => form(u, P(q), L, B)); u.flate(25, 42, 2, 1, L[1]); u.flate(33, 42, 2, 1, L[1]); }
  if (o.plagg === 'overall') { form(u, P([[25, 37], [35, 37], [38, 47], [22, 47]]), L, B); [25, 34].forEach(x => { u.strek([[x, 37], [x, 32]], L[3], m); u.p(x, 37, F.messing[6]); }); }
  if (o.plagg === 'seler') [25, 34].forEach(x => { u.strek([[x, 32], [x, 46]], L[3], m); u.strek([[x + 1, 32], [x + 1, 46]], L[1], m); });
  if (o.plagg === 'forkle') { form(u, P([[26, 36], [34, 36], [36, 47], [24, 47]]), L, B); u.strek([[26, 36], [25, 32]], L[2], m); u.strek([[34, 36], [35, 32]], L[2], m); }
  if (o.plagg === 'spenner') [26, 33].forEach(x => { u.flate(x, 35, 2, 2, F.jern[5]); u.p(x, 35, W); }); if (o.belte) { u.flate(24, 44, 12, 1, M.PYNT[3]); u.flate(24, 45, 12, 1, M.PYNT[1]); u.flate(29, 44, 2, 2, F.messing[5]); } ekstra(u, o, m, 'c'); }
// det som er nytt siden figurer.js: høy hals, vinterkåpe, bæresele og verktøybelte
function ekstra(u, o, m, n) { const c = n === 'c', dy = c ? -2 : 0, i = c ? 25 : 23;
  if (o.hoyhals) form(u, S([[c ? 27.6 : 26.6, 32.6 + dy, 2], [30, 33.6 + dy, 2.3], [c ? 32.4 : 33.4, 32.6 + dy, 2]]), M.TOPP, { rund: 3, lys: 0.08, tekst: x => x % 2 ? -0.16 : 0 });
  if (o.kaape) { form(u, P([[14, 30], [46, 30], [46, 54], [14, 54]]), M.LAG, { bare: m, rund: 7, tekst: (x) => x === 30 ? -0.4 : 0 }); (c ? [38, 43] : [41, 46]).forEach(y => { u.flate(32, y, 2, 2, M.PYNT[4]); u.p(32, y, M.PYNT[6]); }); [i + 1, 56 - i].forEach(x => u.flate(x, c ? 42 : 47, 3, 1, M.LAG[1])); }
  if (o.nytt) nytt.LIV2[o.nytt](u, m, c, M.LAG, M.PYNT);
  if (o.baerer) [i + 2, 56 - i].forEach(x => { u.strek([[x, 31], [x, 52]], T.laer[4], m); u.strek([[x + 1, 31], [x + 1, 52]], T.laer[1], m); u.flate(x, 38 + dy, 2, 2, F.messing[5]); });
  if (o.verktoy) { const y = c ? 43 : o.kvinne ? 45 : 49; for (let x = 14; x < 47; x++) for (let j = 0; j < 3; j++) if (m[(y + j) * 76 + x]) u.p(x, y + j, T.laer[4 - j * 2]); if (!c) { form(u, P([[35, y + 1], [40, y + 1], [40, y + 7], [35, y + 7]]), T.laer, { rund: 2 }); u.flate(36, y - 3, 1, 4, F.tre[5]); u.flate(38, y - 2, 2, 3, F.jern[5]); } u.flate(29, y, 3, 3, F.messing[5]); } }
// kroppen i figurer.js med det nye oppå
function voksenkropp(u, o) { f.kropp(u, o); if (!(o.hoyhals || o.kaape || o.baerer || o.verktoy || o.nytt)) return; const m = new Uint8Array(76 * 76), kant = 1 + PLASS.indexOf('TOPP') * 8 + 7;
  for (let i = 0; i < m.length; i++) { const k = u.d[i * 4 + 3] ? tall('#' + hx(u.d[i * 4]) + hx(u.d[i * 4 + 1]) + hx(u.d[i * 4 + 2])) : 0; m[i] = k && k !== kant ? 1 : 0; } ekstra(u, o, m); }
function stovler(u, n, g) { if (g === 3) return; const c = n === 'c', M_ = KROPP[n].maal, d = M_ ? M_.d : c ? 3.4 : n === 'k' ? 3.8 : n === 'b' ? 4.6 * 1.15 : 4.6, G = c ? 57 : 70, H = c ? 6 : 9;
  (g === 1 ? [[33 - d, G - 4], [28 + d, G]] : g === 2 ? [[34 + d, G - 4], [28 - d, G]] : [[29.4 - d, G], [30.6 + d, G]]).forEach(([x, y]) => { const w = M_ ? M_.w - (KROPP[n].kvinne ? 0.2 : 0.4) : c ? 2.7 : n === 'k' ? 3 : 3.5; form(u, K([[x - w, y - 4 - H], [x + w, y - 4 - H], [x + w - 0.3, y - 3], [x - w + 0.3, y - 3]]), M.SKO, { rund: 3 }); u.flate(Math.round(x - w + 1), Math.round(y - 4 - H), Math.round(w * 2 - 2), 2, M.SKO[5]); }); }

// ---------------------------------------------------------------- hoder, hår, skjegg og hatter er like for alle kropper
for (const [n, t] of require('./ansiktsdeler.js').ansiktsdeler({ ...felles })) del(n, t);
del('rynker', u => { [[[23, 22], [25, 22]], [[36, 22], [37, 22]], [[27, 24], [26, 26]], [[35, 24], [36, 26]]].forEach(q => u.strek(q, h[2])); u.strek([[28, 11], [33, 11]], h[3]); });
del('munn_s_smil', u => f.ansikt(u, { ...felles, skjegg: 'kort' }, {}, 'munn')); del('munn_s_tenner', u => f.ansikt(u, { ...felles, skjegg: 'kort', tenner: 1 }, {}, 'munn')); del('munn_s_snakk', u => f.ansikt(u, { ...felles, skjegg: 'kort' }, { snakk: 1 }, 'munn'));
del('fregner', u => [[25, 22], [27, 21], [26, 23], [34, 21], [36, 21], [35, 23]].forEach(([x, y]) => u.p(x, y, h[2])));
for (const s of ['kort', 'stort', 'bart', 'fipp']) del('skjegg_' + s, u => f.ansikt(u, { ...felles, skjegg: s }, {}, 'skjegg'));
del('skjegg_stubb', u => u.mal(K([[21.5, 22], [25, 25], [30, 24.5], [36, 25], [38.8, 22], [38, 26], [34.6, 29.4], [30, 30.6], [25.4, 29.4], [22, 26]]), '#010203'));
del('skjegg_flettet', u => { f.ansikt(u, { ...felles, skjegg: 'stort' }, {}, 'skjegg'); form(u, S([[30, 36, 3], [30.4, 42, 2.6], [30, 47, 1.8]]), M.HAAR, { rund: 3, tekst: tvinn }); u.flate(28, 44, 4, 2, F.messing[4]); u.p(28, 44, F.messing[6]); });
for (const [n, t] of Object.entries(nytt.SKJEGG2)) del('skjegg_' + n, u => t(u, M.HAAR));
for (const [n, t] of Object.entries({ ...BAK, ...nytt.BAK2 })) del('bak_' + n, u => t(u, M.HAAR, felles)); for (const [n, t] of Object.entries({ ...FORAN, ...nytt.FORAN2 })) del('foran_' + n, u => t(u, M.HAAR, { baand: 'PYNT' }));
for (const [n, t] of Object.entries({ ...HATT, ...nytt.HATT2 })) del('hatt_' + n, u => t(u, M.HATT, M.PYNT));
// ---------------------------------------------------------------- småting som er personens egne
const brille = c => u => [25, 36].forEach(x => { for (let a = 0; a < 40; a++) u.p(x + Math.cos(a / 40 * 6.283) * 4.2, 19.5 + Math.sin(a / 40 * 6.283) * 3.8, c); u.strek([[30, 18], [31, 18]], c); });
del('brille', brille('#1d1220')); del('brille_gull', brille('#8a5a1c')); del('orering', u => [20, 40].forEach(x => { u.p(x, 23, F.messing[6]); u.p(x, 24, F.messing[4]); })); del('blomst', u => f.rosett(u, 21, 11, M.PYNT)); del('sloyfe', u => { form(u, [P([[37, 6], [44, 2.4], [44, 9.6]]), P([[37, 6], [31.6, 2], [31.6, 9]])], M.PYNT, { rund: 2 }); u.flate(36, 5, 2, 2, M.PYNT[5]); });
del('hijab', u => { form(u, K([[21.5, 17], [23, 11.5], [30, 9], [37, 11.5], [38.5, 17], [37.5, 24], [30, 30.6], [38, 33], [43, 26], [43, 14], [38, 6], [30, 3], [22, 6], [17, 14], [17, 26], [22, 33], [30, 30.6], [22.5, 24]]), M.SKJERF, { rund: 4, tekst: lokk }); form(u, K([[20, 29], [25, 28.6], [30, 31], [35, 28.6], [40, 29], [40, 36], [34, 40], [27, 42], [21, 36]]), M.SKJERF, { rund: 5, tekst: (x, y) => Math.sin(x * 0.7 + y * 1.1) > 0.6 ? -0.16 : 0 }); u.p(37, 32, F.messing[6]); u.p(38, 32, F.messing[4]); });
del('fugl', u => { form(u, K([[7, 28], [12, 25], [17, 27], [17, 32], [11, 33], [3, 31]]), F.bla, { rund: 4, lys: 0.05 }); form(u, E(16, 25.5, 3.3, 3.1), F.bla, { rund: 3, lys: 0.12 }); form(u, E(15, 30, 2.4, 2), F.gul, { rund: 2 }); u.p(17, 25, INK); u.p(17, 24, W); u.flate(19, 26, 2, 1, F.oransje[4]); });
del('veske', u => { u.strek([[24, 34], [37, 49]], T.laer[1]); u.strek([[25, 34], [38, 49]], T.laer[4]); form(u, P([[36, 47], [44, 47], [44, 54], [36, 54]]), T.laer, { rund: 3 }); u.flate(39, 50, 2, 2, F.messing[5]); });
del('kurv', u => { form(u, P([[34, 48], [49, 48], [47, 57], [36, 57]]), F.tre, { rund: 3, tekst: (x, y) => (x + y) % 3 === 0 ? -0.2 : 0 }); [37, 41.5, 46].forEach((x, i) => form(u, E(x, 47.4, 2.8), i % 2 ? F.gronn : F.rod, { rund: 3, lys: 0.05 })); form(u, E(40, 50, 2.3), M.HAAND, { rund: 3, prikk: 0.12, lys: 0.08 }); });

for (const [n, t] of Object.entries(nytt.RYGG)) del('rygg_' + n, u => t(u, M.EKSTRA, M.PYNT, M.HATT)); for (const [n, t] of Object.entries(nytt.PYNT2)) del(n, u => t(u, M.PYNT, M.HAAND));
// ---------------------------------------------------------------- fil: fargeramper og faste farger som tekst, så lagene pakket som (antall like, verdi)
const RAMPER = { hudD: F.hudD, hudA: F.hudA, hudC: F.hudC, hudB: F.hudB, hudE: F.hudE, svart: HAAR.svart, morkebrun: rampe('#170d10', '#38211f', '#5c3a2a', '#a06c48'), brun: HAAR.brun, kastanje: HAAR.kastanje, rod: HAAR.rod, blond: HAAR.blond, lys: HAAR.lys, hvit: HAAR.hvit, graa: rampe('#33313f', '#646274', '#9a98a6', '#d8d6de') };
const TOY = ['rod', 'korall', 'oransje', 'sennep', 'gul', 'gronn', 'gront', 'bla', 'marine', 'lilla', 'vin', 'rosa', 'lin', 'hvit', 'graatre', 'bark', 'laer', 'svart', 'messing', 'lov'];
const linje = r => r.map(c => c.slice(1)).join(''), hode = ['DELER1', Object.keys(RAMPER).length, ...Object.entries(RAMPER).map(([n, r]) => n + ' ' + linje(r)), TOY.length, ...TOY.map(n => n + ' ' + linje(T[n])), fast.length, ...fast.map(c => c.slice(1)), deler.length];
const pakk = p => { const u = []; for (let i = 0; i < p.length;) { let n = 1; while (i + n < p.length && n < 255 && p[i + n] === p[i]) n++; u.push(n, p[i]); i += n; } return Buffer.from(u); }, data = deler.map(d => pakk(d.p));
deler.forEach((d, i) => hode.push(`${d.navn} ${d.x} ${d.y} ${d.b} ${d.h} ${data[i].length}`)); const ut = path.join(__dirname, '../Content/Bilder/deler.bin'); fs.writeFileSync(ut, Buffer.concat([Buffer.from(hode.join('\n') + '\n'), ...data])); console.log(deler.length, 'lag,', fast.length, 'faste farger,', fs.statSync(ut).size, 'byte');
