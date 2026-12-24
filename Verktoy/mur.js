// Mur av stokker og port, satt sammen etter naboene, så hjørner, ender og kryss henger sammen uten skjøter
// mur_<maske>: hvilke naboruter som også er mur eller port: nord 1, øst 2, sør 4, vest 8. mur_10 (rett bort) finnes også som mur_10_1 og mur_10_2, og mur_5 (rett opp) som mur_5_1
// Fotpunktet er midt i ruten. Bildet er 32 bredt der det møter en nabo, så rutene ligger kant i kant
'use strict';
const { E, P, K, S, F, INK, rampe, stoy, mykstoy, ny, form, planke, lov } = require('./kunst.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), LAER = rampe('#1c1018', '#4e2a26', '#8a5030', '#d09a58'), KULL = rampe('#08070f', '#1c1822', '#383038', '#6a5c5c'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), SNO = rampe('#6d84bc', '#a9bfe6', '#dfeafa', '#ffffff'), KANT = '#0a0a1e';
const R = 32, FY = 80, M = 36; // ruten, høyden til foten i bildet, og margen rundt mens det tegnes
const NORD = 1, OST = 2, SOR = 4, VEST = 8;

// én stokk med spikket spiss. x er midten, y foten
function stokk(u, x, y, b, h, fro, sno) {
  const l = x - b / 2, r = x + b / 2, t = y - h, s = Math.round(b * 0.8), skraa = (stoy(fro, 5) - 0.5) * b * 0.3;
  form(u, P([[l, y], [l, t + s], [x + skraa, t], [r, t + s], [r, y]]), BARK, { rund: b * 0.5, lys: 0.05 + (stoy(fro, 2) - 0.5) * 0.14, tekst: (a, c) => Math.sin(a * 1.7 + Math.sin(c * 0.24 + fro) * 1.6) > 0.55 ? -0.15 : stoy(a, c >> 1, fro) > 0.94 ? 0.14 : 0 });
  form(u, P([[l + 0.6, t + s + 1], [x + skraa, t], [r - 0.6, t + s + 1], [x + 1, t + s + 3]]), F.tre, { rund: b * 0.4, lys: 0.1, kant: null }); // der øksa har vært
  if (sno) { const d = b > 10 ? 0.5 : 1; form(u, K([[x + skraa - b / 2 * d, t + s * d + 1], [x + skraa - 2, t - 1], [x + skraa + 2, t - 1], [x + skraa + b / 2 * d, t + s * d], [x + skraa, t + s * d - 1]]), SNO, { rund: 3, lys: 0.12, kant: null }); }
}
const tau = (u, x, b, y) => { u.flate(x, y, b, 3, LAER[2]); u.flate(x, y, b, 1, LAER[5]); for (let i = x; i < x + b; i++) if (i % 3 === 0) u.p(i, y + 1, LAER[4]); };

// veggen bortover fra x til X, med foten på y. fro bestemmer hvor høye stokkene er
function vegg(u, x, X, y, fro, sno) { for (let i = 0, a = x; a < X; a += 8, i++) stokk(u, a + 4, y, 8.6, 47 + Math.round((stoy(Math.floor(a / 8) & 3, fro, 3) - 0.5) * 6), fro * 9 + (a >> 3), sno); tau(u, x, X - x, y - 30); tau(u, x, X - x, y - 13); }
// veggen oppover: én tykk stokk for hver halve rute, den nærmeste foran, så det synes en spiss og et stykke stamme med tau av hver
function rad(u, x, y, Y, fro, sno) {
  for (let c = y; c <= Y; c += 16) {
    const n = c >> 4, X = x + (stoy(n, fro, 6) - 0.5) * 1.6; stokk(u, X, c, 16, 46 + Math.round((stoy(n, fro, 4) - 0.5) * 3), fro * 5 + n, sno); tau(u, Math.round(X - 8), 17, c - 32);
  }
}
function stolpe(u, x, y, h, sno, b = 13) {
  form(u, P([[x - b / 2, y], [x - b / 2, y - h], [x + b / 2, y - h], [x + b / 2, y]]), F.tre, { rund: 5, lys: -0.02, tekst: (a, c) => Math.sin(a * 1.3 + Math.sin(c * 0.2 + x) * 1.2) > 0.7 ? -0.14 : 0 }); form(u, P([[x - b / 2 - 1.5, y - h + 1], [x, y - h - 9], [x + b / 2 + 1.5, y - h + 1]]), F.tre, { rund: 4, lys: 0.14 });
  tau(u, Math.round(x - b / 2), Math.round(b) + 1, y - h + 12); if (sno) form(u, K([[x - b / 2 - 1.5, y - h + 1], [x - 2, y - h - 9], [x + 2, y - h - 9], [x + b / 2 + 1.5, y - h + 1], [x, y - h - 1]]), SNO, { rund: 3, lys: 0.12, kant: null });
}
const fot = (u, x, y, b, sno, fro) => { if (sno) form(u, [E(x - b * 0.25, y, b * 0.34, 2.6), E(x + b * 0.24, y + 1, b * 0.3, 2.4)], SNO, { rund: 3, lys: 0.06, kant: null }); else for (let i = 0; i < b / 5; i++) { const a = Math.round(x - b / 2 + stoy(i, fro) * b); u.flate(a, y - 2 - (i % 2), 1, 3 + (i % 2), EIK[2 + i % 3]); u.p(a + 1, y - 1, EIK[2]); } };

function ruten(maske, v, sno) {
  const u = ny(R + 2 * M, FY + 24, u => {
    const x = M, m = M + R / 2, bort = maske & (OST | VEST), fro = v * 3 + 1, midt = maske !== 10 && maske !== 5;
    if (maske & NORD) rad(u, m, FY - 16, FY, fro, sno);
    if (bort) { vegg(u, maske & VEST ? x - R : m, maske & OST ? x + 2 * R : m, FY, fro, sno); fot(u, maske === 10 ? m : maske & OST ? m + 10 : m - 10, FY, maske === 10 ? 26 : 14, sno, v + maske); }
    if (midt) stolpe(u, m, FY + 1, 50, sno);
    if (maske & SOR) rad(u, m, FY + 16, FY + 16, fro, sno);
    if (maske === 10 && v === 1 && !sno) lov(u, [[M + 7, FY, 6, 4]], EIK, 3); if (!bort && !(maske & SOR)) fot(u, m, FY + 1, 16, sno, maske);
  }); u.kontur(KANT);
  return skjaer(u, maske & VEST ? M : M - 2, maske & OST ? M + R : M + R + 2);
}
// klipper bildet fra kolonne x til X, og sier hvor foten er
function skjaer(u, x, X) { let y = 0; const tom = j => { for (let i = x; i < X; i++) if (u.a(i, j)) return false; return true; }; while (tom(y)) y++; let Y = u.h; while (tom(Y - 1)) Y--; return [ny(X - x, Y - y, v => v.legg(u, -x, -y)), M + R / 2 - x, FY - y]; }

// ---------------------------------------------------------------- hogg og sot oppå muren, og hullet der den er borte
const hakk = (u, x, y, X, Y) => { u.strek([[x, y], [X, Y]], F.tre[6]); u.strek([[x, y + 1], [X, Y + 1]], F.tre[4]); u.strek([[x, y + 2], [X, Y + 2]], KANT); };
const sot = (u, x, y, a, b, fro) => { for (let j = Math.floor(y - b); j <= y + b; j++) for (let i = Math.floor(x - a); i <= x + a; i++) { const d = Math.hypot((i - x) / a, (j - y) / b) + (mykstoy(i / 4, j / 4, fro) - 0.5) * 0.7; if (d < 0.9) u.p(i, j, '#0e0a14', d < 0.5 ? 190 : (i + j) % 2 ? 120 : 60); } };
const SKADE = { mur_hogg1: u => { hakk(u, 5, 30, 12, 34); hakk(u, 17, 22, 23, 27); }, mur_hogg2: u => { sot(u, 22, 26, 9, 15, 3); hakk(u, 4, 32, 12, 37); hakk(u, 14, 20, 22, 25); hakk(u, 19, 38, 28, 35); hakk(u, 6, 18, 11, 16); u.flate(9, 25, 2, 3, KANT); }, mur_hogg3: u => { sot(u, 16, 22, 8, 9, 5); hakk(u, 9, 20, 17, 25); hakk(u, 15, 29, 23, 26); }, mur_hogg4: u => { sot(u, 16, 21, 11, 15, 6); hakk(u, 8, 12, 15, 16); hakk(u, 9, 20, 19, 26); hakk(u, 14, 32, 24, 27); hakk(u, 17, 14, 23, 11); u.flate(13, 18, 6, 4, KANT); } };
const stump = (u, x, y, b, h, fro) => { const s = [0.2, 0.9, 0.35, 1, 0.1].map((t, i) => [x - b / 2 + i * b / 4, y - h + t * 5 * (0.6 + stoy(i, fro))]); form(u, P([[x - b / 2, y], ...s, [x + b / 2, y]]), BARK, { rund: 4, lys: 0.04 }); form(u, P([...s, [x + b / 2 - 1, y - h + 7], [x - b / 2 + 1, y - h + 7]]), F.tre, { rund: 2, lys: 0.12, kant: null }); };
const ligger = (u, x, y, X, Y, r) => { form(u, S([[x, y, r], [X, Y, r]]), BARK, { rund: 4, lys: 0.1, tekst: (a, c) => stoy(a >> 2, c, 3) > 0.8 ? -0.18 : 0 }); form(u, E(x, y, r * 0.8, r), F.tre, { rund: 2, lys: 0.16 }); u.p(Math.round(x), Math.round(y), F.tre[2]); };
function brutt(opp, sno) {
  const u = ny(R + 2 * M, FY + 24, u => { const m = M + R / 2;
    if (opp) { stump(u, m, FY - 10, 13, 15, 2); stump(u, m - 1, FY - 1, 13, 9, 4); ligger(u, m - 19, FY + 2, m + 8, FY - 6, 3.4); stump(u, m + 1, FY + 8, 13, 13, 7); ligger(u, m + 20, FY + 14, m - 3, FY + 10, 3.2); stump(u, m, FY + 17, 13, 10, 9); }
    else { [17, 8, 12, 21].forEach((h, i) => stump(u, M + 4 + i * 8, FY, 8.6, h, i + 1)); ligger(u, M + 2, FY + 3, M + 21, FY - 5, 3.4); ligger(u, M + 31, FY + 7, M + 13, FY + 5, 3); [[M + 25, FY + 1], [M + 8, FY + 8]].forEach(([x, y]) => u.strek([[x, y], [x + 5, y - 2]], F.tre[5])); }
    if (sno) form(u, (opp ? [[m - 12, FY - 3, 7, 2], [m + 12, FY + 9, 7, 2], [m, FY - 23, 5, 2]] : [[M + 11, FY - 4, 8, 2], [M + 22, FY + 3, 7, 2]]).map(q => E(...q)), SNO, { rund: 2, lys: 0.12, kant: null });
  }); u.kontur(KANT); return skjaer(u, M - (opp ? 8 : 2), M + R + (opp ? 8 : 2));
}
// ikke bygget ferdig: merket opp med pinner og snor, så noen få stokker
const bygges = (i, sno) => { const u = ny(R + 2 * M, FY + 24, u => { if (i) { stokk(u, M + 5, FY, 8.6, 46, 3, sno); stokk(u, M + 13, FY, 8.6, 30, 5, sno); ligger(u, M + 17, FY + 6, M + 33, FY + 4, 3.2); } for (const x of i ? [M + 28] : [M + 3, M + 28]) { form(u, P([[x - 1.6, FY + 1], [x - 1.6, FY - 13], [x + 1.6, FY - 13], [x + 1.6, FY + 1]]), F.tre, { rund: 2, lys: 0.1 }); u.flate(x - 2, FY - 11, 4, 2, F.rod[4]); } if (!i) u.strek([[M + 4, FY - 9], [M + 16, FY - 7], [M + 28, FY - 9]], F.puss[5]); form(u, E(M + 16, FY + 1, 9, 2.4), sno ? SNO : F.jord, { rund: 2, lys: 0.08, kant: null }); }); u.kontur(KANT); return skjaer(u, M - 2, M + R + 4); };

// ---------------------------------------------------------------- porten i en mur som går oppover: to ruter høy, og delt i to bilder, så den som går gjennom, kommer mellom dem
// port_nord har stolpen lengst bak og port_sor den nærmeste. Fotpunktet er midt i hver sin rute. a: 0 lukket, 1 åpen, 2 brutt
// Bjelken mellom stolpene hører til port_sor, så den ligger over hodet på den som går gjennom, og porten henger sammen med muren på begge sider
const LOFT = 48, HP = 52; // plass i bildet til bjelken, og høyden på stolpene, som er litt høyere enn muren
const blad = (() => { let q; return () => q || (q = ny(24, 44, u => { u.flate(0, 0, 24, 44, INK); for (let i = 0; i < 4; i++) planke(u, 1 + i * 5.6, 1 + i % 2, 6, 42 - i % 2, BARK, i + 3, { lys: 0.12 }); for (const c of [7, 29]) { u.flate(0, c, 24, 4, F.jern[3]); u.flate(0, c, 24, 1, F.jern[5]); for (let i = 5; i < 24; i += 8) u.p(i, c + 2, '#ffffff'); } })); })();
// et åpent dørblad: hengslet på stolpen, og litt på skrå utover. fall er hvor mye den ytterste kanten ligger lenger fram eller bak
const apent = (u, x, y, fall, sno) => { const d = blad(); for (let i = 0; i < 24; i++) { const Y = y - 44 + Math.round(i * fall / 24); u.legg(d, x + i, Y, { rx: i, rb: 1 }); if (sno) { u.p(x + i, Y, SNO[6]); u.p(x + i, Y - 1, SNO[5]); } } for (const c of [36, 14]) { u.flate(x - 6, y - c - 1, 8, 5, F.jern[2]); u.flate(x - 6, y - c - 1, 8, 1, F.jern[5]); u.p(x - 3, y - c + 1, '#ffffff'); } };
function portopp(sor, a, sno) {
  const u = ny(R + 2 * M, FY + 24 + LOFT, u => { const m = M + R / 2, G = FY + LOFT, bak = G - 8, naer = G + 13, topp = y => y - HP;
    const stein = y => form(u, E(m, y, 9.4, 4), STEIN, { rund: 3 }), snofot = y => { if (sno) form(u, E(m + 1, y + 2, 10, 2.4), SNO, { rund: 2, lys: 0.1, kant: null }); };
    if (!sor) { if (a === 1) apent(u, m + 8, bak, 8, sno); stolpe(u, m, bak, HP, sno, 15); stein(bak); snofot(bak); if (a === 2) { ligger(u, m - 17, G + 9, m + 9, G + 3, 3.4); } return; }
    const N = bak - R; // foten av den bakerste stolpen, sett fra denne ruten
    if (a === 0) { planke(u, m - 7, topp(N) + 8, 7, naer - N, BARK, 4, { lys: 0.12 }); planke(u, m, topp(N) + 8, 7, naer - N, BARK, 6, { lys: 0.02 }); }
    if (a === 1) apent(u, m + 8, naer, -8, sno);
    if (a < 2) { // bjelken, med et tau i hver ende og skjoldet midt på
      form(u, P([[m - 5, topp(N) + 2], [m + 5, topp(N) + 2], [m + 5, topp(naer) + 2], [m - 5, topp(naer) + 2]]), F.tre, { rund: 4, lys: 0.1, tekst: (x, y) => Math.sin(x * 1.5 + Math.sin(y * 0.2) * 1.4) > 0.6 ? -0.14 : 0 }); for (const y of [topp(N) + 6, topp(naer) - 6]) tau(u, m - 6, 12, y);
      if (sno) form(u, S([[m - 1, topp(N) + 11, 3], [m, topp(naer) - 10, 3]]), SNO, { rund: 3, lys: 0.1, kant: null });
      const y = (topp(N) + topp(naer)) / 2 + 1; if (a === 0) for (const q of [topp(N) + 13, topp(naer) - 13]) { u.flate(m - 8, q, 16, 4, F.jern[3]); u.flate(m - 8, q, 16, 1, F.jern[5]); u.p(m - 6, q + 2, '#ffffff'); u.p(m + 5, q + 2, '#ffffff'); } form(u, K([[m - 8, y - 7], [m, y - 9], [m + 8, y - 7], [m + 7, y + 3], [m, y + 10], [m - 7, y + 3]]), F.jern, { rund: 3 }); form(u, K([[m - 6, y - 5], [m, y - 7], [m + 6, y - 5], [m + 5, y + 2], [m, y + 7], [m - 5, y + 2]]), F.bla, { rund: 4, lys: 0.08, kant: null });
    } else { { const X = m - 4, Y = topp(N) + 12, b = 8, x = m + 15, y = G + 5; form(u, P([[X, Y], [X + b, Y - 2], [x + b, y - 1], [x + 5, y - 4], [x + 3, y + 2], [x, y]]), F.tre, { rund: 4, lys: 0.06, tekst: (c, d) => Math.sin((c - (d - Y) * 0.22) * 1.6) > 0.6 ? -0.15 : 0 }); u.strek([[X + 1, Y + 7], [X + b + 1, Y + 5]], LAER[4]); } ligger(u, m + 17, G + 10, m - 8, G + 4, 3.2); }
    stolpe(u, m, naer, a === 2 ? 36 : HP, sno, 15); stein(naer); snofot(naer);
  }); u.kontur(KANT); const q = skjaer(u, M - 6, M + R + (a ? 18 : 6)); q[2] += LOFT; return q;
}

function mur(legg) {
  const ta = (n, f) => { const s = f(0), v = f(1), l = (a, b) => Math.max(a, b), fx = l(s[1], v[1]), fy = l(s[2], v[2]), b = fx + l(s[0].b - s[1], v[0].b - v[1]), h = fy + l(s[0].h - s[2], v[0].h - v[2]); for (const [e, q] of [['', s], ['_v', v]]) legg(n + e, ny(b, h, u => u.legg(q[0], fx - q[1], fy - q[2])), fx, fy); };
  for (let m = 0; m < 16; m++) for (let v = 0; v < (m === 10 ? 3 : m === 5 ? 2 : 1); v++) ta('mur_' + m + (v ? '_' + v : ''), s => ruten(m, v, s));
  ta('mur_brutt', s => brutt(0, s)); ta('mur_brutt_opp', s => brutt(1, s)); for (const i of [0, 1]) ta('mur_bygges' + i, s => bygges(i, s)); for (const [n, f] of Object.entries(SKADE)) legg(n, ny(R, 50, f), 16, 48);
  for (const [i, n] of ['', '_aapen', '_brutt'].entries()) { ta('port_nord' + n, s => portopp(0, i, s)); ta('port_sor' + n, s => portopp(1, i, s)); }
}
module.exports = { mur };
if (require.main === module) { // prøveark: node Verktoy/mur.js <fil>
  const b = {}, { Bilde } = require('./kunst.js'), { ark } = require('./arkles.js'), c = new Bilde(960, 660), s = (n, x, y) => { const q = b[n] || ark(n); if (!q) throw Error(n); c.legg(q.u, Math.round(x - q.fx), Math.round(y - q.fy)); }; mur((n, u, fx, fy) => { b[n] = { u, fx, fy }; }); c.flate(0, 0, 960, 660, '#2f7d4c'); c.flate(480, 0, 480, 660, '#cfdef5');
  const KART = ['  #####PP####', '  #         #', '  #         #', '  #         N', '###         S', '#        #  #', '#        ####', 'B        #  #', '#        #  #', '####xx#PP#### ', ' ', ' # ## ij  #', '          #'].map(r => r.padEnd(15));
  for (const v of [0, 1]) { const e = v ? '_v' : '', L = [], er = (x, y) => KART[y] && ' ijxB'.indexOf(KART[y][x] || ' ') < 0; KART.forEach((r, y) => [...r].forEach((t, x) => { const X = v * 480 + 26 + x * 32, Y = 70 + y * 42 * (32 / 42), m = (er(x, y - 1) ? 1 : 0) + (er(x + 1, y) ? 2 : 0) + (er(x, y + 1) ? 4 : 0) + (er(x - 1, y) ? 8 : 0), alt = (x * 7 + y * 3) % 5;
    if (t === '#') L.push([Y, 'mur_' + m + (m === 10 && alt > 2 ? '_' + (alt - 2) : m === 5 && alt > 2 ? '_1' : '') + e, X]); if (t === 'x') L.push([Y, 'mur_brutt' + e, X]); if (t === 'B') L.push([Y, 'mur_brutt_opp' + e, X]); if (t === 'i' || t === 'j') L.push([Y, 'mur_bygges' + (t === 'j' ? 1 : 0) + e, X]); if (t === 'P' && r[x - 1] !== 'P') L.push([Y + 2, 'port' + (y ? '_aapen' : '') + e, X + 16]); if (t === 'N') L.push([Y, 'port_nord' + (v ? '_aapen' : '') + e, X]); if (t === 'S') L.push([Y, 'port_sor' + (v ? '_aapen' : '') + e, X]); })); L.sort((a, q) => a[0] - q[0]).forEach(([y, n, x]) => s(n, x, y)); }
  s('f_ida', 200, 320); ['mur_hogg1', 'mur_hogg2'].forEach((n, i) => { s('mur_10', 330 + i * 32, 600); s(n, 330 + i * 32, 600); }); s('mur_5', 420, 600); s('mur_hogg3', 420, 600);
  require('fs').writeFileSync(process.argv[2] || '/tmp/mur.png', c.skala(2).png());
}
