// Hus som bygges ut: vegger, rom, etasje, tak, dører, vinduer og pynt som egne deler, så alle kombinasjonene får plass på arket.
// Alle deler unntatt vinduet har husets fotpunkt som sitt eget. De tegnes altså på samme sted, og delene passer sammen. deler() er fasiten på rekkefølgen
'use strict';
const { Bilde, E, P, S, F, INK, W, rampe, tone, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, hauger, istapp } = require('./vinter.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), LYSSTEIN = rampe('#2a2d4c', '#5f6a8c', '#a3adbc', '#eef0e4'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), LILLA = rampe('#1c1444', '#54308a', '#b04cae', '#f58cb4', '#ffe2dc'), KANT = '#0a0a1e';
const TAK = { rod: F.tak, bla: rampe('#141c40', '#2c4a86', '#4f80bd', '#a4d0ea'), gronn: rampe('#16302a', '#3a6638', '#6f9c44', '#c4d878'), gul: rampe('#5a3014', '#a8742a', '#dcac44', '#ffe9a0'), lilla: rampe('#24153c', '#5a3486', '#9462bc', '#dcb8ec'), rosa: rampe('#4a1830', '#a03c64', '#dc7894', '#ffc8cc') };
const DOR = { gront: F.gront, rod: F.rod, gul: F.gul, lilla: F.lilla }, VEGG = ['tommer', 'puss', 'stein'], ETASJE = 46; // så mye høyere tak og pipe står når huset har en etasje til
const tak = (u, m, r, fro) => { for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const rad = Math.floor(y / 6), i = y % 6, X = x + (rad % 2) * 5, k = Math.floor(X / 10), j = X % 10; u.p(x, y, tone(r, 0.6 - (y % 6) * 0.03 + (stoy(k, rad, fro) - 0.5) * 0.36 + (i === 5 ? -0.42 : i === 0 ? 0.12 : 0) + (j === 0 ? -0.3 : j === 1 ? 0.08 : 0), x, y)); } };

// vegg med hjørner: laftet tømmer, puss med bindingsverk, eller hogd stein
const vegg = (u, x, y, b, h, m) => { u.flate(x - 1, y, b + 2, h, INK); const q = P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]);
  if (m === 'tommer') { const n = Math.ceil(h / 9); for (let i = 0; i < n; i++) planke(u, x, y + i * 9, b, Math.min(9, h - i * 9), BARK, i + 2, { lys: 0.02 }); for (const X of [x - 3, x + b - 5]) for (let i = 0; i < n; i++) form(u, E(X + 4, y + 4 + i * 9, 5, 4.6), F.tre, { rund: 3, lys: 0.1, tekst: (a, c) => Math.floor(Math.hypot(a - X - 4, c - y - 4 - i * 9)) % 2 ? -0.2 : 0 }); }
  else if (m === 'stein') { form(u, q, LYSSTEIN, { rund: 3, tekst: (a, c) => { const r = Math.floor((c - y) / 9), X = a + (r % 2) * 8, k = Math.floor(X / 16); return ((c - y) % 9 === 0 || X % 16 === 0 ? -0.3 : (c - y) % 9 === 1 ? 0.08 : 0) + (stoy(k, r, 5) - 0.5) * 0.22; } }); for (const X of [x - 2, x + b - 8]) for (let i = 0; i * 10 < h - 6; i++) form(u, P([[X, y + i * 10], [X + (i % 2 ? 10 : 8), y + i * 10], [X + (i % 2 ? 10 : 8), y + i * 10 + 9], [X, y + i * 10 + 9]]), STEIN, { rund: 3, lys: 0.12 }); }
  else { form(u, q, F.puss, { rund: 3, lys: 0.1, tekst: (a, c) => (mykstoy(a / 7, c / 6, 3) - 0.5) * 0.14 }); for (const X of [x - 1, x + b - 6]) planke(u, X, y, 7, h, BARK, X + 99, { lys: 0.05 }); planke(u, x, y + h - 6, b, 6, BARK, 4, { lys: 0.05 }); } };
const fot = (u, x, b, G) => { for (let i = 0; i < b / 9.7; i++) form(u, E(x + 4 + i * 9.7, G - 8 + (i % 2) * 2, 6, 5), STEIN, { rund: 5, lys: (stoy(i, 4) - 0.5) * 0.2 }); };
const taket = (u, x, y, b, h, r, fro) => { u.mal(P([[x + 22, y], [x + b - 22, y], [x + b + 2, y + h], [x - 2, y + h]]), INK); tak(u, u.maske(P([[x + 23, y + 1], [x + b - 23, y + 1], [x + b - 1, y + h - 2], [x + 1, y + h - 2]])), r, fro); planke(u, x + 20, y - 4, b - 40, 7, F.tre, 2, { lys: 0.12 }); u.flate(x, y + h - 2, b, 1, BARK[4]); u.flate(x, y + h - 1, b, 1, BARK[1]); };

// Hver del: [bredde, høyde, fotpunkt x, fotpunkt y, tegn(u, X, G)], der X og G er husets fotpunkt på lerretet
const DEL = {
  ...Object.fromEntries(VEGG.flatMap(m => [
    ['h_vegg_' + m, [136, 76, 68, 70, (u, X, G) => { vegg(u, X - 60, G - 68, 120, 64, m); fot(u, X - 58, 118, G); }]],
    ['h_etasje_' + m, [136, 60, 68, 118, (u, X, G) => { vegg(u, X - 60, G - 114, 120, 50, m); planke(u, X - 63, G - 66, 126, 6, F.tre, 4, { lys: 0.1, spiker: 1 }); }]],
    ['h_rom_' + m, [76, 66, -56, 60, (u, X, G) => { vegg(u, X + 61, G - 56, 62, 52, m); fot(u, X + 63, 60, G); }]]])),
  ...Object.fromEntries(Object.entries(TAK).flatMap(([f, r]) => [
    ['h_tak_' + f, [158, 78, 79, 132, (u, X, G) => { taket(u, X - 74, G - 124, 148, 66, r, 3); lov(u, [[X - 48, G - 66, 14, 5], [X - 32, G - 62, 11, 4], [X + 44, G - 114, 11, 5]], EIK, 5); }]],
    ['h_romtak_' + f, [88, 54, -48, 102, (u, X, G) => taket(u, X + 53, G - 96, 78, 44, r, 7)]]])),
  ...Object.fromEntries(Object.entries(DOR).map(([f, r]) => ['h_dor_' + f, [44, 62, 21, 58, (u, X, G) => { u.flate(X - 14, G - 52, 30, 46, INK); for (let i = 0; i < 4; i++) planke(u, X - 12 + i * 6.5, G - 50, 7, 43, r, i + 3); [G - 44, G - 20].forEach(y => { u.flate(X - 12, y, 20, 3, F.jern[2]); u.flate(X - 12, y, 20, 1, F.jern[5]); }); u.flate(X + 8, G - 29, 4, 4, F.messing[5]); u.p(X + 9, G - 28, W); planke(u, X - 18, G - 56, 38, 5, F.tre, 9); planke(u, X - 18, G - 52, 5, 46, F.tre, 4); planke(u, X + 15, G - 52, 5, 46, F.tre, 6); planke(u, X - 18, G - 7, 38, 7, STEIN, 5); }]])),
  h_pipe: [30, 54, -22, 142, (u, X, G) => { form(u, P([[X + 28, G - 136], [X + 46, G - 136], [X + 46, G - 92], [X + 28, G - 92]]), STEIN, { rund: 4, tekst: (x, y) => (y % 7 === 0 || (x + (Math.floor(y / 7) % 2) * 5) % 10 === 0 ? -0.3 : 0) }); planke(u, X + 25, G - 139, 24, 5, STEIN, 2); }],
  // pynt: klatreplante på hjørnet, vimpler under raftet og lykt ved døra
  h_blomster: [34, 70, 78, 68, (u, X, G) => lov(u, [[X - 60, G - 14, 7, 9], [X - 61, G - 32, 7, 11], [X - 58, G - 51, 8, 11]], EIK, 8, { prikk: [20, F.rod] })],
  h_vimpler: [130, 18, 65, 60, (u, X, G) => { for (let i = 0; i <= 124; i += 1) { const y = Math.round(G - 57 + Math.sin(i / 124 * Math.PI * 3) ** 2 * 5); u.p(X - 62 + i, y, INK); if (i % 12 === 6) { const c = [F.gul, F.rod, F.bla, F.hvit][(i - 6) / 12 % 4]; u.flate(X - 64 + i, y + 1, 5, 3, c[4]); u.flate(X - 63 + i, y + 4, 3, 2, c[3]); u.p(X - 62 + i, y + 6, c[3]); u.p(X - 64 + i, y + 1, c[6]); } } }],
  // stillaset står foran det som bygges: rom på bakken, eller løftet for en etasje
  h_stillas: [80, 74, 40, 70, (u, X, G) => { for (const x of [-34, -3, 28]) planke(u, X + x, G - 66, 6, 66, F.tre, x + 40); for (const y of [-52, -24]) planke(u, X - 38, G + y, 76, 5, F.tre, y + 60, { lys: 0.12, spiker: 1 }); for (const x of [10, 21]) planke(u, X + x, G - 50, 2, 49, F.tre, x); for (let i = 0; i < 8; i++) u.flate(X + 10, G - 46 + i * 6, 13, 2, F.tre[i % 2 ? 4 : 5]); }],
};
// Vinduet har fotpunktet midt nederst på karmen, for det brukes flere steder. lys: om kvelden og natten
// Skjæret fra ild og stearinlys. Husene har ikke strøm, så vinduene lyser aldri jevnt gult
const SKJAER = rampe('#2a1420', '#4a1c20', '#7c2c1e', '#b04a20', '#d8742c', '#f0a040', '#ffd078');
const vindu = lys => u => { const x = 7, y = 3; u.flate(x - 2, y - 2, 28, 26, INK); planke(u, x - 1, y - 1, 26, 24, F.tre, 3); for (let j = 0; j < 18; j++) for (let i = 0; i < 20; i++) u.p(x + 2 + i, y + 2 + j, lys ? tone(SKJAER, 0.05 + 0.95 * Math.max(0, 1 - Math.hypot(i - 8, j - 17) / 21), i, j) : tone(F.vann, 0.2 + (17 - j) * 0.008 + ((i + j) % 17 < 4 ? 0.26 : (i + j) % 17 === 6 ? 0.2 : 0), i, j)); u.flate(x + 11, y + 2, 2, 18, BARK[2]); u.flate(x + 2, y + 10, 20, 2, BARK[2]); planke(u, x - 4, y + 24, 32, 6, F.tre, 5); lov(u, [[x + 4, y + 23, 6, 4], [x + 13, y + 22, 7, 4], [x + 21, y + 23, 6, 4]], EIK, 27, { prikk: [9, LILLA] }); };
const lykt = lys => (u, X, G) => { u.flate(X + 23, G - 49, 2, 4, INK); u.flate(X + 20, G - 46, 8, 2, F.jern[2]); u.flate(X + 20, G - 44, 8, 9, F.jern[1]); u.flate(X + 21, G - 43, 6, 7, lys ? '#ffd45c' : F.vann[2]); u.flate(X + 22, G - 42, 2, 3, lys ? '#fff6c0' : F.vann[4]); u.flate(X + 20, G - 35, 8, 1, F.jern[4]); };

const kopi = u => { const v = new Bilde(u.b, u.h); v.d.set(u.d); return v; }, lik = (a, b, k) => [0, 1, 2, 3].every(e => a.d[k + e] === b.d[k + e]);
// Snøen som eget lag: legges på to utgaver av samme del. Det som blir likt på begge, er snø, og det som bare blir mørkere, er skyggen under
const snolag = (a, b, f) => { const x = f(kopi(a)), y = f(kopi(b)), u = new Bilde(a.b, a.h); for (let k = 0; k < u.d.length; k += 4) { if (lik(x, a, k)) continue; if (lik(x, y, k)) u.d.set(x.d.subarray(k, k + 4), k); else u.d.set([20, 28, 72, 115], k); } return u; };
const SNO = {
  h_tak_sno: ['h_tak_rod', 'h_tak_bla', u => { sno(u, (x, y) => y >= 3 && y < 59 + mykstoy(x / 9, 1, 5) * 13 && P([[26, 3], [132, 3], [156, 76], [2, 76]])(x, y), { ut: 1, fro: 3, tekst: (x, y) => (x - 79) / 156 * -0.3 + (y > 12 && y % 6 === 5 && mykstoy(x / 7, y, 2) > 0.4 ? -0.18 : 0) + (mykstoy(x / 16, y / 9, 8) - 0.5) * 0.34 }); [14, 23, 61, 90, 127, 142].forEach((x, i) => istapp(u, x, 73, 2 + i % 3)); return u; }],
  h_romtak_sno: ['h_romtak_rod', 'h_romtak_bla', u => sno(u, (x, y) => y >= 2 && y < 36 + mykstoy(x / 8, 2, 5) * 11 && P([[24, 2], [64, 2], [85, 52], [3, 52]])(x, y), { ut: 1, fro: 5, tekst: (x, y) => (x - 44) / 88 * -0.3 + (mykstoy(x / 12, y / 8, 8) - 0.5) * 0.3 })],
  h_vegg_sno: ['h_vegg_puss', 'h_vegg_stein', u => hauger(u, [[8, 67, 9, 6], [24, 69, 12, 5], [40, 69, 8, 4], [98, 69, 9, 4], [112, 68, 12, 6], [127, 67, 7, 6]], { ut: 1, fro: 6 })],
  h_rom_sno: ['h_rom_puss', 'h_rom_stein', u => hauger(u, [[12, 58, 9, 5], [30, 59, 12, 4], [52, 59, 11, 5], [67, 57, 7, 6]], { ut: 1, fro: 7 })],
};
const FAST = {
  h_pipe: u => hauger(u, [[15, 5, 12, 5]], { ut: 1 }), h_vindu: u => hauger(u, [[10, 26, 8, 6], [18, 25, 9, 7], [28, 26, 8, 6]], { fro: 27 }), h_vindu_l: u => hauger(u, [[10, 26, 8, 6], [18, 25, 9, 7], [28, 26, 8, 6]], { fro: 27 }),
  h_blomster: u => hauger(u, [[17, 9, 8, 3], [15, 27, 7, 3], [17, 45, 7, 3], [17, 66, 8, 3]], { fro: 4 }), h_stillas: u => hauger(u, [[14, 18, 11, 3], [50, 18, 13, 3], [28, 46, 13, 3], [66, 46, 9, 3]], { fro: 4 }),
};
const lag = (b, h, fx, fy, f) => ny(b, h, u => { f(u, fx, fy); u.kontur(KANT); });

function husdeler(legg) {
  const ut = {}, inn = (n, u, fx, fy) => { ut[n] = { u, fx, fy }; legg(n, u, fx, fy); };
  for (const [n, [b, h, fx, fy, f]] of Object.entries(DEL)) inn(n, lag(b, h, fx, fy, f), fx, fy);
  inn('h_vindu', lag(38, 38, 19, 33, vindu(0)), 19, 33); inn('h_vindu_l', lag(38, 38, 19, 33, vindu(1)), 19, 33);
  inn('h_lykt', lag(14, 20, -17, 52, lykt(0)), -17, 52); inn('h_lykt_l', lag(14, 20, -17, 52, lykt(1)), -17, 52);
  for (const [n, [a, b, f]] of Object.entries(SNO)) inn(n, snolag(ut[a].u, ut[b].u, f), ut[a].fx, ut[a].fy);
  for (const [n, f] of Object.entries(FAST)) inn(n + '_v', f(kopi(ut[n].u)), ut[n].fx, ut[n].fy);
  // hvite flater til kanten rundt et valgt hus: tegnes under huset, forskjøvet to piksler til hver side
  for (const [n, fra] of [['h_vegg_k', 'h_vegg_tommer'], ['h_etasje_k', 'h_etasje_tommer'], ['h_rom_k', 'h_rom_tommer'], ['h_tak_k', 'h_tak_rod'], ['h_romtak_k', 'h_romtak_rod'], ['h_pipe_k', 'h_pipe']]) { const { u, fx, fy } = ut[fra], v = new Bilde(u.b, u.h); for (let k = 3; k < v.d.length; k += 4) if (u.d[k]) v.d.fill(255, k - 3, k + 1); inn(n, v, fx, fy); }
  return ut;
}
// Fasit for skjermen: delene i rekkefølge, bakerst først, som [navn, x, y, speilet]. x og y regnes fra husets fotpunkt før skalering.
// o: { vegg, tak, dor, hoyre, venstre, etasje, blomster, vimpler, lykt, lys, vinter, valgt }
function deler(o) {
  const q = [], e = o.etasje ? -ETASJE : 0, m = o.vegg || 'tommer', t = o.tak || 'rod', vin = 'h_vindu' + (o.lys ? '_l' : ''), d = (n, x = 0, y = 0, s = 0) => q.push([n, x, y, s]), sider = [...(o.venstre ? [1] : []), ...(o.hoyre ? [0] : [])];
  if (o.valgt) for (const [x, y] of [[-2, 0], [2, 0], [0, -2], [0, 2]]) { d('h_pipe_k', x, y + e); d('h_vegg_k', x, y); if (e) d('h_etasje_k', x, y); d('h_tak_k', x, y + e); for (const s of sider) { d('h_rom_k', x, y, s); d('h_romtak_k', x, y, s); } }
  d('h_pipe', 0, e);
  for (const s of sider) { d('h_rom_' + m, 0, 0, s); if (o.vinter) d('h_rom_sno', 0, 0, s); d(vin, s ? -99 : 99, -16, s); d('h_romtak_' + t, 0, 0, s); if (o.vinter) d('h_romtak_sno', 0, 0, s); }
  d('h_vegg_' + m); if (o.vinter) d('h_vegg_sno'); d('h_dor_' + (o.dor || 'gront')); d(vin, -39, -18); d(vin, 40, -18);
  if (o.etasje) { d('h_etasje_' + m); for (const x of [-38, 0, 38]) d(vin, x, -71); }
  if (o.lykt) d('h_lykt' + (o.lys ? '_l' : '')); if (o.blomster) { d('h_blomster'); if (e) d('h_blomster', 0, e); }
  d('h_tak_' + t, 0, e); if (o.vinter) d('h_tak_sno', 0, e); if (o.vimpler) d('h_vimpler', 0, e);
  return q;
}
module.exports = { snolag, SKJAER, husdeler, deler, tak };
if (require.main === module) { // prøveark: node Verktoy/husdeler.js <fil>
  const ut = husdeler(() => 0), c = new Bilde(960, 860), speil = u => { const v = new Bilde(u.b, u.h); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) v.d.set(u.d.subarray((y * u.b + x) * 4, (y * u.b + x) * 4 + 4), (y * u.b + u.b - 1 - x) * 4); return v; };
  const hus = (X, G, o) => deler(o).forEach(([n, x, y, s]) => { const { u, fx, fy } = (o.vinter && ut[n + '_v']) || ut[n]; c.legg(s ? speil(u) : u, X + x - (s ? u.b - fx : fx), G + y - fy); });
  c.flate(0, 0, 960, 430, '#2f7d4c'); c.flate(0, 430, 960, 430, '#cfdef5');
  [0, 1].forEach(v => { const G = 200 + v * 430, a = { vinter: v }; hus(85, G, a); hus(265, G, { ...a, tak: 'gul', vegg: 'puss', hoyre: 1, blomster: 1, vimpler: 1, lykt: 1, dor: 'rod' }); hus(560, G, { ...a, tak: 'bla', vegg: 'stein', hoyre: 1, venstre: 1, etasje: 1, blomster: 1, vimpler: 1, lykt: 1, dor: 'gul', lys: 1 }); hus(810, G, { ...a, tak: 'gronn', vegg: 'stein', hoyre: 1, lys: 1 });
    hus(150, G + 210, { ...a, tak: 'lilla', vegg: 'puss', etasje: 1, venstre: 1, lys: 1, dor: 'lilla' }); hus(390, G + 210, { ...a, tak: 'rosa', venstre: 1, valgt: 1 }); hus(620, G + 210, { ...a, tak: 'rod', etasje: 1, hoyre: 1, valgt: 1, dor: 'rod' }); hus(850, G + 210, { ...a, tak: 'gul', vegg: 'stein', dor: 'gul' }); const s = (v && ut.h_stillas_v) || ut.h_stillas; c.legg(s.u, 850 + 60 - s.fx, G + 210 - s.fy); });
  require('fs').writeFileSync(process.argv[2], c.skala(2).png()); let n = 0; Object.values(ut).forEach(({ u }) => n += (u.b + 2) * (u.h + 2)); console.log(Object.keys(ut).length, 'deler,', Math.round(n / 2048), 'rader på arket');
}
