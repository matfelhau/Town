// Steinvei og bru, sett rett ovenfra, så de ligger på bakken under alt annet
// vei_<maske>: hvilke naboruter som også er vei eller bru: nord 1, øst 2, sør 4, vest 8. vei_5, vei_10 og vei_15 finnes også som _1. Steinene fortsetter over kanten til naboen, så det ikke synes skjøter
// bru0 går bortover og bru1 oppover. bru_ende<side> ligger på land og fører ned fra brua: 0 er nord for den, så øst, sør og vest
// grus_<maske> er grusveien, med de samme maskene og _1. Kanten er jord, og hjulsporene synes bare der veien går rett fram
// gate_<maske> er den brolagte gata: kantstein ytterst, så en renne, og tilhogd stein i skift
// Fotpunktet er midt i ruten
'use strict';
const { E, P, K, S, F, INK, rampe, bland, stoy, mykstoy, ny, form, planke } = require('./kunst.js');
const R = 32, NORD = 1, OST = 2, SOR = 4, VEST = 8, N = 4; // N steiner til hver kant
const STEIN = rampe('#302e34', '#66676a', '#9c9c94', '#dcd6c2'), JORD = rampe('#2c211c', '#4c3a2a', '#6f573a', '#957a52'), SNO = rampe('#5a74a4', '#a4bfdc', '#dfecf6', '#ffffff'), PLANKE = rampe('#2c1a1f', '#5f4030', '#9a7048', '#d9b07a'), VANN = '#12305a';
const rundt = v => ((v % N) + N) % N;
const punkt = (i, j) => { const a = rundt(i), b = rundt(j); return [(i + 0.5 + (stoy(a, b, 5) - 0.5) * 0.62 + (b & 1 ? 0.22 : -0.22)) * R / N, (j + 0.5 + (stoy(a, b, 9) - 0.5) * 0.5) * R / N]; };

// Er steinen med midten her en del av veien? Bare hele steiner tas bort, så kanten blir ujevn
function inne(x, y, maske) {
  const n = y < 5.5, s = y > R - 5.5, v = x < 5.5, o = x > R - 5.5;
  if (n && !(maske & NORD)) return false; if (s && !(maske & SOR)) return false; if (v && !(maske & VEST)) return false; if (o && !(maske & OST)) return false;
  return true;
}
function vei(maske, fro, sno) {
  return ny(R, R, u => {
    for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) {
      let d = 1e9, e = 1e9, c = null; const I = Math.floor(x / R * N), J = Math.floor(y / R * N);
      for (let j = J - 2; j <= J + 2; j++) for (let i = I - 2; i <= I + 2; i++) { const [a, b] = punkt(i, j), q = Math.hypot((x + 0.5 - a) * 0.94, (y + 0.5 - b) * 1.08); if (q < d) { e = d; d = q; c = [i, j, a, b]; } else if (q < e) e = q; }
      const [i, j, a, b] = c, med = inne(a, b, maske), kant = Math.min(maske & NORD ? 99 : y, maske & SOR ? 99 : R - 1 - y, maske & VEST ? 99 : x, maske & OST ? 99 : R - 1 - x);
      if (!med) { if (kant > 1 && stoy(x, y, 21 + maske) < 0.16 + kant * 0.1 && e - d < 3.4) u.p(x, y, sno ? SNO[3] : JORD[2 + (stoy(x, y, 4) > 0.6)]); continue; }
      if (e - d < 1.5) { u.p(x, y, sno ? SNO[stoy(x, y, 3) > 0.6 ? 2 : 1] : JORD[stoy(x, y, 3) > 0.75 ? 2 : 1]); continue; }
      const rand = i < 0 || j < 0 || i >= N || j >= N || rundt(i) === 0 || rundt(j) === 0 || rundt(i) === N - 1 || rundt(j) === N - 1, s = stoy(rundt(i), rundt(j), rand ? 31 : 31 + fro), lys = 0.5 + (s - 0.5) * 0.24 - ((x - a) * 0.5 + (y - b) * 0.75) * 0.05 + (e - d < 2.7 ? ((x - a) + (y - b) > 0 ? -0.15 : 0.1) : 0) + (stoy(x, y, 7) - 0.5) * 0.07;
      const f = Math.max(0, Math.min(6, Math.round(lys * 6))); u.p(x, y, sno && mykstoy(x / 5, y / 5, 8) + (e - d) * 0.02 > 0.8 ? SNO[Math.min(6, f + 1)] : s > 0.8 ? bland(STEIN[f], '#a07a5c', 0.22) : STEIN[f]);
    }
  });
}
// Grus: jevn bredde, småstein, to hjulspor og en rand av jord. Mønsteret gjentas for hver rute, så naboene passer sammen
const GRUS = rampe('#4c4542', '#80766a', '#aea48e', '#e0d8bc'), BREDT = 13; // BREDT: hvor runde hjørnene er
const jevnt = (x, y, c, f) => { const n = R / c, X = x / c, Y = y / c, i = Math.floor(X), j = Math.floor(Y), m = t => t * t * (3 - 2 * t), a = m(X - i), b = m(Y - j), q = (p, r) => stoy(((p % n) + n) % n, ((r % n) + n) % n, f); return (q(i, j) * (1 - a) + q(i + 1, j) * a) * (1 - b) + (q(i, j + 1) * (1 - a) + q(i + 1, j + 1) * a) * b; };
function inn(x, y, maske) { // hvor langt det er inn fra nærmeste åpne kant
  const n = maske & NORD ? 99 : y + 0.5, o = maske & OST ? 99 : R - x - 0.5, s = maske & SOR ? 99 : R - y - 0.5, v = maske & VEST ? 99 : x + 0.5; let d = Math.min(n, o, s, v);
  for (const [a, b] of [[n, o], [o, s], [s, v], [v, n]]) if (a < BREDT && b < BREDT) d = Math.min(d, BREDT - Math.hypot(BREDT - a, BREDT - b)); return d;
}
function grus(maske, fro, sno) {
  return ny(R, R, u => {
    const f = v => Math.max(0, Math.min(6, Math.round(v * 6))), gaar = maske === 5 ? 1 : maske === 10 ? 2 : 0;
    for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) {
      const fl = jevnt(x, y, 8, 3) - 0.5, e = inn(x, y, maske) - 3 + fl * 5, h = stoy(x, y, 5 + fro * 40), h2 = stoy(x >> 1, y >> 1, 6 + fro * 40), g = stoy(x >> 1, y >> 1, 9 + fro * 40);
      if (e < 0) { if (e > -3 && h2 > 0.62) u.p(x, y, sno ? SNO[4] : JORD[3]); continue; }
      if (e < 2.4) { u.p(x, y, sno ? SNO[h2 > 0.5 ? 3 : 2] : JORD[h2 > 0.5 ? 3 : 2]); continue; }
      const c = gaar === 1 ? x : y, spor = gaar && (Math.abs(c - 10 - fl * 2) < 1.8 || Math.abs(c - 22 - fl * 2) < 1.8); let l = 0.5 + fl * 0.2 - (spor ? 0.13 : 0) + (h - 0.5) * 0.12, r = GRUS;
      if (g > 0.8) { l += y & 1 ? -0.14 : 0.26; if (g > 0.93) r = STEIN; } else if (g < 0.07) l -= 0.2;
      u.p(x, y, sno && !spor && h2 * 0.5 + fl * 0.5 + Math.max(0, 6 - e) * 0.06 > 0.44 ? SNO[f(l + 0.2)] : r[f(l)]); // snøen ligger igjen utenom sporene
    }
  });
}
// Gate: hver rad har steiner i ulik bredde, og summen er en rute, så naboene passer sammen. Noen steiner er varme, og fro bytter hvilke
const BRO = rampe('#4a4a62', '#8a8ea0', '#c4c4bc', '#fffbea'), VARM = rampe('#4a3038', '#8a6458', '#c49c78', '#f0d8a4'), KANT = rampe('#1c2038', '#48527a', '#8a98ac', '#e4ece0');
const RADER = [[0, 11, 10, 11], [6, 9, 12, 11], [2, 12, 9, 11], [8, 10, 12, 10]]; // hvor den første steinen begynner, og så breddene. Åtte piksler høye
function gate(maske, fro, sno) {
  return ny(R, R, u => {
    const f = v => Math.max(0, Math.min(6, Math.round(v * 6)));
    for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) {
      const d = inn(x, y, maske), h = stoy(x, y, 5), h2 = stoy(x >> 1, y >> 1, 6);
      if (d < 1) { if (d > -1.5 && h2 > 0.45) u.p(x, y, sno ? SNO[3] : JORD[2]); continue; }
      if (d < 2) { u.p(x, y, sno ? SNO[1] : '#23263c'); continue; }
      if (d < 6) { // kantsteinen, delt på langs av gata
        const lang = (!(maske & VEST) && x < 7) || (!(maske & OST) && x > 24) ? y : x; u.p(x, y, lang % 16 < 1 ? KANT[1] : sno && d < 5 && h2 > 0.25 ? SNO[d < 3 ? 6 : 5] : KANT[f(0.66 + (d < 3 ? 0.14 : d > 5 ? -0.2 : 0) + (stoy(lang >> 4, 2, 8) - 0.5) * 0.16 + (h - 0.5) * 0.05)]); continue;
      }
      if (d < 7) { u.p(x, y, sno ? SNO[2] : '#343a5c'); continue; }
      const rad = RADER[y >> 3], i = y & 7; let z = (x - rad[0] + R) % R, k = 1; while (z >= rad[k]) z -= rad[k++]; const b = rad[k];
      if (i === 7 || z === b - 1) { u.p(x, y, sno ? SNO[h > 0.5 ? 3 : 4] : h > 0.86 ? '#4c5a48' : '#565268'); continue; }
      if ((i === 0 || i === 6) && (z === 0 || z === b - 2)) { u.p(x, y, sno ? SNO[4] : '#6e6a78'); continue; }
      const s = stoy(k + fro * 7, y >> 3, 11), l = 0.55 + (s - 0.5) * 0.2 + (i === 0 || z === 0 ? 0.13 : i === 6 || z === b - 2 ? -0.13 : 0) + (h - 0.5) * 0.07 + (jevnt(x, y, 16, 6) - 0.5) * 0.1 + (d < 9 ? -0.1 : 0);
      u.p(x, y, sno && h2 * 0.6 + (d < 11 ? 0.4 : 0) > 0.66 ? SNO[5] : (s > 0.8 ? VARM : BRO)[f(l)]);
    }
  });
}
// ei rute bru: planker på tvers av gangen, og et lavt rekkverk på hver side. Skyggen på vannet ligger under
function bru(opp, sno) {
  return ny(R, R + (opp ? 0 : 6), u => {
    const plank = (k, i) => { const b = opp ? R - 6 : 7, h = opp ? 7 : R - 8, x = opp ? 3 : i * 8, y = opp ? i * 8 : 4; planke(u, x, y, b, h, PLANKE, k, { lys: (stoy(k, 3) - 0.5) * 0.16 + 0.04 }); if (opp) u.flate(x, y + 7, b, 1, INK); else u.flate(x + 7, y, 1, h, INK); };
    if (!opp) { u.flate(0, R - 4, R, 5, VANN); u.flate(0, R + 1, R, 2, bland(VANN, '#1f4d8c', 0.6)); }
    for (let i = 0; i < 4; i++) plank(i + (opp ? 11 : 3), i);
    if (sno) for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) { const [a, c] = opp ? [x, y] : [y, x], d = Math.min(a - 4, R - 5 - a), i = c % 8; if (d >= 0 && i < 7 && d < 1 + stoy(c >> 3, a > R / 2, 6) * 7 - Math.abs(i - 3) * 0.7) u.p(x, y, SNO[i < 2 ? 5 : 4]); } // det ligger igjen langs rekkverket, der ingen går
    const rekke = (x, y, b, h) => { u.flate(x, y, b, h, PLANKE[1]); u.flate(x, y, b, opp ? h : 1, PLANKE[5]); if (opp) u.flate(x + b - 1, y, 1, h, PLANKE[1]); else u.flate(x, y + h - 1, b, 1, INK); };
    const stolpe = (x, y) => { u.flate(x, y, 5, 8, INK); u.flate(x + 1, y + 1, 3, 6, PLANKE[2]); u.flate(x + 1, y + 1, 3, 2, sno ? SNO[5] : PLANKE[5]); };
    if (opp) { rekke(1, 0, 3, R); rekke(R - 4, 0, 3, R); for (const y of [2, 18]) { stolpe(0, y); stolpe(R - 5, y); } }
    else { rekke(0, 3, R, 3); rekke(0, R - 6, R, 3); for (const x of [3, 19]) { stolpe(x, 0); stolpe(x, R - 9); } }
  });
}
// de to siste plankene, på land. side: hvilken vei fra brua
function ende(side, sno) {
  return ny(R, R, u => { const opp = side % 2 === 0; for (let i = 0; i < 2; i++) { const k = side === 1 || side === 2 ? i * 6 : R - 6 - i * 6, inn = 3 + i; if (opp) { planke(u, inn, k, R - 2 * inn, 5, PLANKE, i + side, { lys: -0.02 - i * 0.05 }); u.flate(inn, k + 5, R - 2 * inn, 1, INK); } else { planke(u, k, 3 + inn, 5, R - 6 - 2 * inn, PLANKE, i + side, { lys: -0.02 - i * 0.05 }); u.flate(k + 5, 3 + inn, 1, R - 6 - 2 * inn, INK); } }
    if (sno) for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) if (u.a(x, y) && mykstoy(x / 5, y / 5, 14) > 0.62) u.p(x, y, SNO[4]); });
}

function veier(legg) {
  for (const [e, s] of [['', 0], ['_v', 1]]) {
    for (let m = 0; m < 16; m++) for (let v = 0; v < (m === 5 || m === 10 || m === 15 ? 2 : 1); v++) { legg('vei_' + m + (v ? '_1' : '') + e, vei(m, v, s), 16, 16); legg('grus_' + m + (v ? '_1' : '') + e, grus(m, v, s), 16, 16); legg('gate_' + m + (v ? '_1' : '') + e, gate(m, v, s), 16, 16); }
    for (const o of [0, 1]) legg('bru' + o + e, bru(o, s), 16, 16); for (let i = 0; i < 4; i++) legg('bru_ende' + i + e, ende(i, s), 16, 16);
  }
}
module.exports = { veier };
if (require.main === module) { // prøveark: node Verktoy/vei.js <fil> [grus eller gate]
  const { Bilde } = require('./kunst.js'), b = {}, c = new Bilde(960, 400), s = (n, x, y) => { const q = b[n]; if (!q) throw Error(n); c.legg(q.u, x - q.fx, y - q.fy); }; veier((n, u, fx, fy) => { b[n] = { u, fx, fy }; });
  const KART = ['  #           ', '  #    #####  ', '  #    #   #  ', '  ######   #  ', '  # ## #  ### ', '  # ## #  ### ', '###    #  ### ', '  #    -   #  ', '  |    -   #  ', '  |    -      ', '  #    ## #   '].map(r => r.padEnd(14));
  for (const v of [0, 1]) { const e = v ? '_v' : ''; c.flate(v * 480, 0, 480, 400, v ? '#d5e2f0' : '#4f8440'); const er = (x, y) => (KART[y] || '')[x] || ' '; for (let y = 7; y < 10; y++) c.flate(v * 480 + 16, 16 + y * 32, 14 * 32, 32, '#2f78b0');
    KART.forEach((r, y) => [...r].forEach((t, x) => { const X = v * 480 + 32 + x * 32, Y = 32 + y * 32, m = (er(x, y - 1) > ' ' ? 1 : 0) | (er(x + 1, y) > ' ' ? 2 : 0) | (er(x, y + 1) > ' ' ? 4 : 0) | (er(x - 1, y) > ' ' ? 8 : 0); if (t === '#') s((process.argv[3] || 'vei') + '_' + m + (m % 5 === 0 && m && (x + y) % 2 ? '_1' : '') + e, X, Y); if (t === '|' || t === '-') s('bru1' + e, X, Y); }));
    [0, 1, 2].forEach(i => s('bru0' + e, v * 480 + 120 + i * 32, 320)); s('bru_ende3' + e, v * 480 + 88, 320); s('bru_ende1' + e, v * 480 + 216, 320); }
  require('fs').writeFileSync(process.argv[2] || '/tmp/vei.png', c.skala(2).png());
}
