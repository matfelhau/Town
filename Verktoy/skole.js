// Skolen: steinfot, lyst pusset vegg med bindingsverk, blått tak, klokketårn, høye vinduer med tavla bak det ene, og en huske ved siden av. Med snøutgave. Mål er fra fotpunktet, i bildepiksler.
// Står på 5 x 3 ruter. Huset er 140 bredt på bakken, og husken står i den siste ruten
'use strict';
const { E, P, K, S, F, INK, W, rampe, tone, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js'), { sno, hauger, istapp, kopi } = require('./vinter.js'), { tak } = require('./husdeler.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), BLATT = rampe('#141c40', '#2c4a86', '#4f80bd', '#a4d0ea'), KANT = '#0a0a1e';
const B = 196, H = 178, FX = 98, FY = 170, G = FY, V = 12, HB = 132, DX = 66; // V og HB: der veggen begynner, og bredden. DX: midt på døra
const vindu = (u, x, y, tavle) => { u.flate(x - 2, y - 2, 26, 32, INK); planke(u, x - 1, y - 1, 24, 30, F.tre, x, { lys: 0.06 });
  for (let j = 0; j < 25; j++) for (let i = 0; i < 18; i++) u.p(x + 2 + i, y + 2 + j, tone(F.gul, 0.86 - Math.hypot(i - 9, j - 11) * 0.02, i, j));
  if (tavle) { u.flate(x + 3, y + 5, 16, 12, F.tre[2]); u.flate(x + 4, y + 6, 14, 10, F.gront[1]); u.strek([[x + 6, y + 13], [x + 8, y + 8], [x + 10, y + 13]], W); u.flate(x + 7, y + 11, 3, 1, W); u.flate(x + 13, y + 9, 1, 4, W); u.flate(x + 12, y + 11, 3, 1, W); }
  else { u.flate(x + 4, y + 21, 3, 6, F.rod[3]); u.flate(x + 7, y + 20, 3, 7, F.bla[3]); u.flate(x + 10, y + 22, 2, 5, F.gront[4]); u.flate(x + 14, y + 23, 4, 4, F.gul[2]); } // bøker i karmen
  u.flate(x + 10, y + 2, 2, 25, BARK[2]); u.flate(x + 2, y + 17, 18, 2, BARK[2]); planke(u, x - 4, y + 28, 30, 5, F.tre, 5, { lys: 0.08 }); };
const TAARN = P([[DX - 14, 24], [DX + 14, 24], [DX + 14, 60], [DX - 14, 60]]);
const husk = u => { const x = 168; for (const [a, b] of [[x - 14, x - 9], [x + 14, x + 9]]) planke(u, Math.min(a, b), G - 48, 4, 49, F.tre, a, { lys: 0.04 }); planke(u, x - 16, G - 52, 34, 5, F.tre, 4, { lys: 0.12, spiker: 1 });
  for (const a of [-5, 6]) u.flate(x + a, G - 47, 1, 33, F.gul[2]); planke(u, x - 7, G - 15, 16, 4, F.tre, 8, { lys: 0.14 }); };
const skole = u => {
  // vegg og fot
  u.flate(V - 1, G - 76, HB + 2, 70, INK); form(u, P([[V, G - 76], [V + HB, G - 76], [V + HB, G - 6], [V, G - 6]]), F.puss, { rund: 3, lys: 0.12, tekst: (x, y) => (mykstoy(x / 7, y / 6, 3) - 0.5) * 0.16 });
  for (const x of [V - 2, V + 39, V + HB - 45, V + HB - 5]) planke(u, x, G - 76, 7, 70, BARK, x, { lys: 0.08 }); planke(u, V, G - 22, HB, 6, BARK, 4, { lys: 0.08 });
  for (let i = 0; i < 14; i++) form(u, E(V + 3 + i * 9.8, G - 7 + (i % 2) * 2, 6, 5), STEIN, { rund: 5, lys: (stoy(i, 4) - 0.5) * 0.2 });
  vindu(u, V + 10, G - 59, true); vindu(u, V + HB - 33, G - 59, false);
  // dobbel dør med trapp
  u.flate(DX - 15, G - 56, 42, 50, INK); for (let i = 0; i < 6; i++) planke(u, DX - 12 + i * 6, G - 53, 6, 47, F.rod, i + 3, { lys: 0.04 }); u.flate(DX + 5, G - 53, 2, 47, INK); for (const y of [G - 46, G - 20]) { u.flate(DX - 12, y, 13, 2, F.jern[3]); u.flate(DX + 11, y, 13, 2, F.jern[3]); }
  u.flate(DX + 1, G - 31, 3, 4, F.messing[5]); u.flate(DX + 8, G - 31, 3, 4, F.messing[5]); planke(u, DX - 18, G - 60, 48, 6, F.tre, 9, { lys: 0.1 }); planke(u, DX - 17, G - 56, 5, 50, F.tre, 4); planke(u, DX + 24, G - 56, 5, 50, F.tre, 6); planke(u, DX - 19, G - 8, 50, 5, STEIN, 5, { lys: 0.08 }); planke(u, DX - 23, G - 4, 58, 6, STEIN, 7, { lys: 0.02 });
  // taket, og klokketårnet midt på det
  const X = DX + 6; u.mal(P([[V + 16, G - 126], [V + HB - 16, G - 126], [V + HB + 9, G - 70], [V - 9, G - 70]]), INK); tak(u, u.maske(P([[V + 17, G - 125], [V + HB - 17, G - 125], [V + HB + 6, G - 72], [V - 6, G - 72]])), BLATT, 3); planke(u, V + 13, G - 130, HB - 26, 7, F.tre, 2, { lys: 0.12 }); u.flate(V - 7, G - 72, HB + 14, 1, BARK[4]); u.flate(V - 7, G - 71, HB + 14, 1, BARK[1]);
  u.flate(X - 15, 34, 31, 34, INK); form(u, P([[X - 14, 52], [X + 15, 52], [X + 15, 68], [X - 14, 68]]), F.puss, { rund: 3, lys: 0.1 }); planke(u, X - 16, 50, 33, 5, F.tre, 3, { lys: 0.1 }); planke(u, X - 14, 30, 5, 22, F.tre, 2); planke(u, X + 10, 30, 5, 22, F.tre, 5);
  form(u, K([[X - 1, 33], [X + 3, 33], [X + 5, 43], [X + 8, 47], [X - 6, 47], [X - 3, 43]]), F.messing, { rund: 4, lys: 0.08 }); u.flate(X, 47, 2, 3, F.messing[2]);
  form(u, E(X + 0.5, 61, 5, 5), F.hvit, { rund: 2 }); u.flate(X, 58, 1, 4, INK); u.flate(X, 61, 3, 1, INK); // uret
  u.mal(P([[X, 5], [X + 22, 32], [X - 21, 32]]), INK); tak(u, u.maske(P([[X, 7], [X + 19, 31], [X - 18, 31]])), BLATT, 5); u.flate(X - 19, 31, 39, 1, BARK[4]); u.flate(X - 19, 32, 39, 1, BARK[1]); form(u, E(X + 0.5, 6, 3, 3), F.messing, { rund: 3 });
  husk(u); lov(u, [[V + 4, G - 6, 8, 5], [V + 16, G - 4, 6, 4], [V + HB - 6, G - 5, 8, 5]], EIK, 5, { prikk: [7, F.gul] }); lov(u, [[V + 2, G - 74, 10, 4], [V + HB - 14, G - 122, 8, 4]], EIK, 8); u.kontur(KANT); };
const snoskole = u => { const v = kopi(u), X = DX + 6, m = (x, y) => (mykstoy(x / 14, y / 8, 8) - 0.5) * 0.34;
  sno(v, (x, y) => y >= G - 131 && y < G - 92 + mykstoy(x / 9, 1, 5) * 13 && P([[V + 13, G - 131], [V + HB - 13, G - 131], [V + HB + 8, G - 70], [V - 8, G - 70]])(x, y) && Math.abs(x - X) > 17, { ut: 1, fro: 3, tekst: m });
  sno(v, (x, y) => y > 3 && y < 23 + mykstoy(x / 6, 1, 5) * 7 && P([[X, 4], [X + 21, 32], [X - 20, 32]])(x, y), { ut: 1, fro: 4, tekst: m }); sno(v, (x, y) => y >= G - 54 && y < G - 50 && x > 151 && x < 187, { ut: 1, fro: 2 });
  hauger(v, [[V + 2, G - 3, 10, 5], [V + 28, G - 1, 12, 4], [V + HB - 14, G - 1, 14, 5], [156, G - 1, 7, 3], [181, G - 1, 7, 3]], { ut: 1, fro: 6 }); for (const [x, n] of [[V + 14, 6], [V + 47, 4], [V + 96, 7], [V + 120, 5]]) istapp(v, x, G - 70, n); return v; };
// boka som er tegnet for læreren, i samme størrelse som redskapene
const bok = u => { form(u, P([[7, 5], [29, 5], [29, 35], [7, 35]]), F.hvit, { rund: 2, tekst: (x, y) => (y > 30 && y % 2 ? -0.2 : 0) }); form(u, P([[4, 3], [27, 3], [27, 31], [4, 31]]), F.rod, { rund: 3, lys: 0.04 }); u.flate(4, 3, 4, 31, F.rod[1]); u.flate(11, 9, 12, 14, F.gul[4]); u.strek([[13, 20], [16, 11], [18, 11], [21, 20]], INK); u.flate(15, 16, 5, 1, INK); u.flate(20, 31, 4, 8, F.bla[4]); u.kontur(KANT); };
function skolen(legg) { const u = ny(B, H, skole); legg('skole', u, FX, FY); legg('skole_v', snoskole(u), FX, FY); legg('r_bok', ny(34, 42, bok), 17, 38); }
module.exports = { skolen };
if (require.main === module) { // prøveark: node Verktoy/skole.js <fil>
  const { Bilde } = require('./kunst.js'), ark = require('./arkles.js').ark, c = new Bilde(420, 440), b = {}; skolen((n, u, fx, fy) => { b[n] = { u, fx, fy }; });
  [0, 1].forEach(v => { const y = 200 + v * 215; c.flate(0, v * 220, 420, 220, v ? '#cfdef5' : '#2f7d4c'); for (const [n, q, x] of [['hus', ark && ark(v ? 'hus_v' : 'hus'), 325], ['skole', b[v ? 'skole_v' : 'skole'], 120]]) if (q) c.legg(q.u, x - q.fx, y - q.fy); c.legg(b.r_bok.u, 215, y - 45); });
  require('fs').writeFileSync(process.argv[2], c.skala(3).png()); }
