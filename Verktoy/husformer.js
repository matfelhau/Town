// Flere utseender på husene: takformer, taktekking, vegger, tårn, svalgang, dører, skodder, piper og småting ute, som løse deler. Passer sammen med delene i husdeler.js.
// Alt er tegnet fra husets fotpunkt, og alle vegger er like brede, så hvert tak passer på hver vegg, med og uten etasje. En ny variant er én linje i TEKKE, VEGGER, FORM eller STIL.
'use strict';
const { Bilde, E, P, K, S, F, INK, rampe, tone, stoy, mykstoy, bland, form, planke, lov } = require('./kunst.js'), { sno, kopi, hauger } = require('./vinter.js'), { tak, snolag, SKJAER } = require('./husdeler.js');
const BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), STEIN = rampe('#171a36', '#3f4a70', '#8492a8', '#dfe8dc'), LYSSTEIN = rampe('#2a2d4c', '#5f6a8c', '#a3adbc', '#eef0e4'), EIK = rampe('#0c1f35', '#12474f', '#2a8450', '#8ccc48', '#f0f58c'), LILLA = rampe('#1c1444', '#54308a', '#b04cae', '#f58cb4', '#ffe2dc'), HALM = rampe('#4a2c18', '#8a6428', '#c8a040', '#f4dc88'), TORV = rampe('#14283a', '#1f5a44', '#4a9440', '#a4d04c', '#eef08c'), MURTEGL = rampe('#3a1624', '#7c3436', '#b85c48', '#eaa078'), KANT = '#0a0a1e';
const LB = 284, LH = 290, X = 142, G = 270; // lerretet, og husets fotpunkt på det
const Q = q => q.map(([x, y]) => [X + x, G + y]), speilet = q => q.map(([x, y]) => [-x, y]);

// ---- taktekking: fyller masken m
const teglet = r => (u, m, fro) => tak(u, m, r, fro);
const halmen = (u, m, fro) => { for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const lag = y + Math.round(mykstoy(x / 5, 1, fro) * 4), i = lag % 11; u.p(x, y, tone(HALM, 0.64 + (stoy(x, lag / 11 | 0, fro) - 0.5) * 0.32 + (i === 10 ? -0.36 : i === 0 ? 0.14 : 0) - i * 0.012, x, y)); } };
const torven = (u, m, fro) => { for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) { const lag = y + Math.round(mykstoy(x / 11, 1, fro) * 6 + stoy(x, 5, fro) * 4), i = lag % 9; u.p(x, y, tone(TORV, 0.5 - i * 0.034 + (mykstoy(x / 17, y / 10, fro) - 0.5) * 0.24 + (i === 0 ? 0.12 : 0) + (stoy(x, lag / 9 | 0, fro) - 0.5) * 0.14, x, y, 0.2)); }
  for (let y = 0; y < u.h; y += 7) for (let x = 0; x < u.b; x += 7) { const a = x + (stoy(x, y, fro) * 6 | 0), b = y + (stoy(y, x, fro) * 6 | 0), k = stoy(x, y, fro + 4); if (k > 0.8 && [[0, 0], [1, 0], [0, 1], [1, 1]].every(([i, j]) => m[(b + j) * u.b + a + i])) { const f = [F.gul, F.hvit, LILLA][k * 97 % 3 | 0]; u.flate(a, b, 2, 2, f[5]); u.p(a + 1, b + 1, f[3]); } } };
const TAKFARGE = { rod: F.tak, bla: rampe('#141c40', '#2c4a86', '#4f80bd', '#a4d0ea'), gronn: rampe('#16302a', '#3a6638', '#6f9c44', '#c4d878'), gul: rampe('#5a3014', '#a8742a', '#dcac44', '#ffe9a0'), lilla: rampe('#24153c', '#5a3486', '#9462bc', '#dcb8ec'), rosa: rampe('#4a1830', '#a03c64', '#dc7894', '#ffc8cc'), skifer: rampe('#141a3a', '#2f4272', '#5876a8', '#a8c4dc'), spon: rampe('#24141c', '#5a3428', '#96603a', '#d8a060') };
const TEKKE = { ...Object.fromEntries(Object.entries(TAKFARGE).map(([n, r]) => [n, teglet(r)])), halm: halmen, torv: torven };

// ---- vegger: vegg(u, x, y, b, h) med hjørner. gavl(u, q) fyller trekanten under et gavltak i samme stoff
const bord = (r, t) => (a, c) => (a % 6 === 0 ? -0.34 : a % 6 === 1 ? 0.1 : 0) + (stoy(a / 6 | 0, t) - 0.5) * 0.1 + (stoy(a, c >> 3, 7) > 0.94 ? -0.12 : 0);
const stolper = (u, x, y, b, h, r) => { for (const a of [x - 1, x + b - 6]) planke(u, a, y, 7, h, r, a + 9, { lys: 0.1 }); };
const PANEL = { rod: rampe('#3c1024', '#7c2230', '#b43c38', '#e87c5c'), hvit: rampe('#6a7090', '#a8b0c4', '#dce0e0', '#fffcf0'), oker: rampe('#5a3018', '#a06c28', '#d8a04c', '#fbdc90'), blaa: rampe('#182448', '#34588c', '#6090bc', '#b0dcec'), gronn: rampe('#122c34', '#2a5c50', '#5c9474', '#b8dca4') };
const panel = r => ({ vegg: (u, x, y, b, h) => { u.flate(x - 1, y, b + 2, h, INK); form(u, P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]), r, { rund: 3, lys: 0.06, tekst: bord(r, 3) }); stolper(u, x, y, b, h, r === PANEL.hvit ? F.tre : PANEL.hvit); planke(u, x, y + h - 5, b, 5, r === PANEL.hvit ? F.tre : PANEL.hvit, 4, { lys: -0.04 }); }, gavl: (u, q) => form(u, P(q), r, { rund: 2, lys: 0.02, tekst: bord(r, 3) }) });
const bjelke = (u, a, b, t = 2.4) => form(u, S([[...a, t], [...b, t]]), BARK, { rund: 2, lys: 0.12 });
const mur = (r, bb, hh) => (x, y) => { const n = Math.floor(y / hh), a = x + (n % 2) * (bb >> 1); return (y % hh === 0 || a % bb === 0 ? -0.3 : y % hh === 1 ? 0.08 : 0) + (stoy(a / bb | 0, n, 5) - 0.5) * 0.24; };
const VEGGER = {
  tommer: { gammel: 1, gavl: (u, q) => { const m = u.maske(P(q)); for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (m[y * u.b + x]) u.p(x, y, tone(BARK, 0.54 + [0.2, 0.1, 0.02, 0, -0.03, -0.06, -0.12, -0.22, -0.34][y % 9] + (stoy(x >> 3, y / 9 | 0, 4) - 0.5) * 0.12, x, y)); } },
  puss: { gammel: 1, gavl: (u, q) => form(u, P(q), F.puss, { rund: 2, lys: 0.06, tekst: (a, c) => (mykstoy(a / 7, c / 6, 3) - 0.5) * 0.14 }) },
  stein: { gammel: 1, gavl: (u, q) => form(u, P(q), LYSSTEIN, { rund: 2, tekst: mur(LYSSTEIN, 16, 9) }) },
  ...Object.fromEntries(Object.entries(PANEL).map(([n, r]) => ['panel_' + n, panel(r)])),
  bindverk: { vegg: (u, x, y, b, h) => { u.flate(x - 1, y, b + 2, h, INK); form(u, P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]), F.puss, { rund: 3, lys: 0.12, tekst: (a, c) => (mykstoy(a / 7, c / 6, 3) - 0.5) * 0.12 }); const n = Math.round(b / 40), d = b / n; for (let i = 0; i < n; i++) if (n < 3 || i !== 1) { const v = i * 2 < n - 1 || n < 2; bjelke(u, [x + i * d + (v ? 5 : d - 5), y + h - 4], [x + i * d + (v ? d - 5 : 5), y + 4]); } for (let i = 0; i <= n; i++) planke(u, Math.round(x + i * d) - (i === n ? 6 : i ? 3 : 1), y, 7, h, BARK, i + 20, { lys: 0.1 }); planke(u, x, y, b, 5, BARK, 7, { lys: 0.12 }); planke(u, x, y + h - 6, b, 6, BARK, 4, { lys: 0.08 }); },
    gavl: (u, q) => { VEGGER.puss.gavl(u, q); const [a, b, c] = q, m = (a[0] + b[0]) / 2, h = a[1] - c[1]; bjelke(u, [m, a[1]], [m, c[1] + 6]); bjelke(u, [m - h * 0.3, a[1] - h * 0.42], [m + h * 0.3, a[1] - h * 0.42]); } },
  tegl: { vegg: (u, x, y, b, h) => { u.flate(x - 1, y, b + 2, h, INK); form(u, P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]), MURTEGL, { rund: 3, lys: 0.04, tekst: mur(MURTEGL, 10, 5) }); for (const a of [x - 2, x + b - 8]) for (let i = 0; i * 10 < h - 6; i++) form(u, P([[a, y + i * 10], [a + (i % 2 ? 10 : 7), y + i * 10], [a + (i % 2 ? 10 : 7), y + i * 10 + 9], [a, y + i * 10 + 9]]), LYSSTEIN, { rund: 3, lys: 0.12 }); }, gavl: (u, q) => form(u, P(q), MURTEGL, { rund: 2, lys: 0.02, tekst: mur(MURTEGL, 10, 5) }) },
};
const fot = (u, x, b) => { for (let i = 0; i < b / 9.7; i++) form(u, E(x + 4 + i * 9.7, G - 8 + (i % 2) * 2, 6, 5), STEIN, { rund: 5, lys: (stoy(i, 4) - 0.5) * 0.2 }); };

// ---- takflater: q er hjørnene fra fotpunktet. mork: flaten vender bort fra lyset
const flaten = (u, q, m, fro, mork) => { const a = u.maske(P(Q(q))), er = (x, y) => a[y * u.b + x]; for (let y = 2; y < u.h - 2; y++) for (let x = 2; x < u.b - 2; x++) if (!er(x, y) && (er(x - 1, y) || er(x + 1, y) || er(x, y - 1) || er(x, y + 1) || er(x - 2, y) || er(x + 2, y))) u.p(x, y, INK); m(u, a, fro);
  if (mork) for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (er(x, y)) { const k = (y * u.b + x) * 4; (mork > 0 ? [20, 18, 66] : [255, 238, 196]).forEach((v, e) => u.d[k + e] += (v - u.d[k + e]) * Math.abs(mork)); } };
// skyggen et gavltak kaster på taket bak, ned mot høyre
const slag = (u, q, dx = 6, dy = 5) => { const a = u.maske(P(Q(q.map(([x, y]) => [x + dx, y + dy])))); for (let k = 0; k < a.length; k++) if (a[k] && u.d[k * 4 + 3]) [16, 16, 56].forEach((v, e) => u.d[k * 4 + e] += (v - u.d[k * 4 + e]) * 0.46); };
const raft = (u, x, y, b) => { u.flate(X + x, G + y, b, 1, BARK[4]); u.flate(X + x, G + y + 1, b, 1, BARK[1]); }, mone = (u, x, y, b, r = F.tre) => planke(u, X + x, G + y, b, 7, r, 2, { lys: 0.12 });
const vindski = (u, a, b, t = 5) => form(u, P(Q([a, b, [b[0], b[1] - t], [a[0], a[1] - t]])), F.tre, { rund: 2, lys: 0.14, tekst: (x, y) => (stoy(x >> 2, 3) - 0.5) * 0.12 });
// et gavltak sett forfra: midt på c, halvt så bredt som b, raftet på y og høyt h. t er hvor bred takflaten er
const gavltak = (c, b, y, h, t) => { const l = [[c, y - h - t * 0.9], [c - b - 4, y + 2], [c - b + t * 0.55, y + 9], [c, y - h + 3]]; return { flater: [[l, -0.16], [l.map(([x, v]) => [2 * c - x, v]), 0.3]], ski: [[[c, y - h + 4], [c - b + t * 0.55, y + 9]], [[c, y - h + 4], [c + b - t * 0.55, y + 9]]], vegg: [[c - b + 9, y + 6], [c + b - 9, y + 6], [c, y - h + 4]] }; };
const BREDT = [[-52, -124], [52, -124], [74, -60], [-74, -60]], HOVEDGAVL = gavltak(0, 72, -66, 62, 26), SIDEGAVL = gavltak(-42, 32, -66, 34, 17);
const kvistflater = (c, y) => gavltak(c, 17, y - 17, 15, 10).flater.map(f => f[0]);
const kvist = (u, c, y, m, fro) => { const g = gavltak(c, 17, y - 17, 15, 10); slag(u, [[c, y - 42], [c + 22, y - 14], [c + 14, y + 1], [c - 13, y + 1], [c - 13, y - 14]]); u.flate(X + c - 13, G + y - 20, 26, 21, INK); form(u, P(Q([[c - 12, y - 19], [c + 12, y - 19], [c + 12, y], [c - 12, y]])), F.puss, { rund: 2, lys: 0.04 }); form(u, P(Q(g.vegg)), F.puss, { rund: 2 }); g.flater.forEach(([q, s], i) => flaten(u, q, m, fro + i, s)); g.ski.forEach(q => vindski(u, ...q, 4)); planke(u, X + c - 14, G + y, 28, 3, F.tre, 4, { lys: 0.1 }); };
// pipe: [x, y] er midt på toppen av pipa, der røyken kommer ut. smaa: små vinduer oppe i taket. kvister: [x, y] nederst på hver kvist. gavl: trekanten av veggen som synes. flater: der snøen legger seg
const FORM = {
  bred: { pipe: [37, -139], flater: [BREDT], tegn: (u, m) => { flaten(u, BREDT, m, 3); mone(u, -54, -128, 108); raft(u, -74, -60, 148); } },
  gavl: { pipe: [38, -136], smaa: [[0, -84]], gavl: HOVEDGAVL.vegg, flater: HOVEDGAVL.flater.map(f => f[0]), tegn: (u, m) => { HOVEDGAVL.flater.forEach(([q, s], i) => flaten(u, q, m, 3 + i, s)); HOVEDGAVL.ski.forEach(q => vindski(u, ...q)); form(u, P(Q([[-3, -158], [3, -158], [3, -126], [0, -121], [-3, -126]])), F.tre, { rund: 2, lys: 0.12 }); } },
  vinkel: { pipe: [37, -139], smaa: [[-42, -72]], gavl: SIDEGAVL.vegg, flater: [BREDT, ...SIDEGAVL.flater.map(f => f[0])], tegn: (u, m) => { flaten(u, BREDT, m, 3); mone(u, -54, -128, 108); raft(u, -74, -60, 148); slag(u, [[-42, -117], [-6, -64], [-12, -58], [-74, -58]], 8, 4); }, foran: (u, m) => { SIDEGAVL.flater.forEach(([q, s], i) => flaten(u, q, m, 5 + i, s)); SIDEGAVL.ski.forEach(q => vindski(u, ...q)); } },
  knekk: { pipe: [47, -145], smaa: [[-30, -72], [30, -72]], flater: [[[-46, -132], [46, -132], [62, -106], [-62, -106]], [[-62, -103], [62, -103], [75, -60], [-75, -60]]], tegn: (u, m) => { flaten(u, FORM.knekk.flater[1], m, 3, 0.1); flaten(u, FORM.knekk.flater[0], m, 6); u.flate(X - 62, G - 104, 125, 1, INK); mone(u, -48, -136, 96); raft(u, -75, -60, 150); }, kvister: [[-30, -69], [30, -69]] },
  spiss: { pipe: [42, -134], smaa: [[0, -80]], flater: [[[-13, -160], [13, -160], [30, -112], [50, -82], [78, -58], [-78, -58], [-50, -82], [-30, -112]]], tegn: (u, m) => { flaten(u, FORM.spiss.flater[0], m, 3); mone(u, -16, -165, 32); raft(u, -78, -58, 156); }, kvister: [[0, -77]] },
};
const ROMGAVL = gavltak(92, 38, -56, 30, 17), STAKE = [[84, -166], [58, -100], [110, -100]]; // sidetak med gavl, og spiret på tårnet
const SIDETAK = { romgavl: { flater: ROMGAVL.flater.map(f => f[0]), tegn: (u, m) => { ROMGAVL.flater.forEach(([q, s], i) => flaten(u, q, m, 7 + i, s)); ROMGAVL.ski.forEach(q => vindski(u, ...q)); } },
  spir: { flater: [STAKE], tegn: (u, m) => { flaten(u, [[84, -170], [56, -100], [74, -96], [84, -95]], m, 7); flaten(u, [[84, -170], [84, -95], [94, -96], [112, -100]], m, 9, 0.28); u.flate(X + 84, G - 168, 1, 72, INK); form(u, E(X + 84, G - 172, 3, 4), F.messing, { rund: 2 }); } } };
const taarn = (u, n) => { const v = VEGGER[n], r = n === 'stein' ? LYSSTEIN : n === 'tegl' ? MURTEGL : n === 'tommer' ? BARK : n.startsWith('panel_') ? PANEL[n.slice(6)] : F.puss, t = n === 'stein' ? mur(r, 14, 8) : n === 'tegl' ? mur(r, 10, 5) : n === 'tommer' ? (x, y) => (y % 9 === 8 ? -0.3 : y % 9 === 0 ? 0.14 : 0) : v.vegg && n !== 'bindverk' ? bord(r, 5) : (a, c) => (mykstoy(a / 7, c / 6, 3) - 0.5) * 0.14;
  form(u, P(Q([[62, -98], [106, -98], [106, -2], [62, -2]])), r, { rund: 13, lys: 0.08, tekst: t }); planke(u, X + 60, G - 56, 48, 5, F.tre, 6, { lys: 0.1 }); planke(u, X + 60, G - 99, 48, 5, BARK, 3, { lys: 0.1 }); fot(u, X + 62, 44); };

// ---- svalgang: tak på stolper foran huset
const SVAL = [[-60, -78], [60, -78], [70, -55], [-70, -55]], sval = { flater: [SVAL], tegn: (u, m) => { for (const x of [-62, -25, 20, 56]) planke(u, X + x, G - 54, 6, 55, F.tre, x + 70, { lys: 0.12 }); for (const [a, b] of [[-57, 32], [25, 32]]) { planke(u, X + a, G - 21, b, 4, F.tre, a + 60, { lys: 0.14 }); for (let i = 3; i < b - 2; i += 6) planke(u, X + a + i, G - 17, 2, 15, F.tre, i, { lys: 0.02 }); } flaten(u, SVAL, m, 9); raft(u, -70, -55, 140); planke(u, X - 70, G - 1, 140, 5, F.tre, 6, { lys: 0.04 }); } };
// ---- piper: toppen midt på (0, 0), lang nok til å gå bak alle tak
const pipe = (r, bb, hh, b, hatt) => u => { form(u, P(Q([[-b, 3], [b, 3], [b, 52], [-b, 52]]).map(([x, y]) => [x, y - 60])), r, { rund: 4, tekst: mur(r, bb, hh) }); planke(u, X - b - 3, G - 60, b * 2 + 7, 5, r, 2, { lys: 0.08 }); if (hatt) for (const x of hatt) { form(u, P([[X + x - 3, G - 68], [X + x + 3, G - 68], [X + x + 4, G - 59], [X + x - 4, G - 59]]), F.oransje, { rund: 3, lys: -0.08 }); u.flate(X + x - 2, G - 68, 5, 1, INK); } };
const PIPER = { stein: pipe(STEIN, 10, 7, 9), tegl: pipe(MURTEGL, 8, 5, 8, [0]), bred: pipe(MURTEGL, 9, 5, 12, [-6, 6]), kalk: pipe(F.puss, 60, 60, 9, [0]) };

// ---- dører, skodder og småting. Døra er like stor som i husdeler.js
const DORF = { lilla: TAKFARGE.lilla, bla: F.bla, hvit: PANEL.hvit, gront: F.gront, rod: F.rod, gul: F.gul, brun: F.tre };
const buedor = r => u => { const m = [E(X + 1, G - 38, 15, 17), P(Q([[-14, -38], [16, -38], [16, -6], [-14, -6]]))]; form(u, [E(X + 1, G - 38, 20, 21), P(Q([[-19, -38], [21, -38], [21, -6], [-19, -6]]))], LYSSTEIN, { rund: 3, lys: 0.04, tekst: (x, y) => { const a = y > G - 38 ? (y % 10 === 0 ? 1 : 0) : Math.abs((Math.atan2(y - G + 38, x - X - 1) * 5.4) % 2) < 0.24; return a ? -0.34 : 0; } }); u.mal(m, INK); form(u, [E(X + 1, G - 38, 13, 15), P(Q([[-12, -38], [14, -38], [14, -7], [-12, -7]]))], r, { rund: 2, lys: 0.04, tekst: bord(r, 6) }); u.mal(E(X + 1, G - 40, 5, 5), INK); u.mal(E(X + 1, G - 40, 3.6, 3.6), F.vann[2]); u.p(X, G - 42, F.vann[5]); u.flate(X + 1, G - 44, 1, 8, INK); u.flate(X - 3, G - 40, 8, 1, INK); u.flate(X + 9, G - 25, 3, 4, F.messing[5]); planke(u, X - 21, G - 7, 44, 7, STEIN, 5); };
const skodder = r => u => { for (const x of [-20, 14]) { u.flate(X + x - 1, G - 26, 8, 26, INK); for (let y = 0; y < 24; y++) for (let i = 0; i < 6; i++) u.p(X + x + i, G - 25 + y, tone(r, 0.62 + (i === 0 || i === 5 || y < 2 || y > 21 ? 0.14 : y % 4 === 0 ? -0.26 : y % 4 === 1 ? 0.06 : -0.04), x + i, y)); } };
const smaavindu = u => { u.flate(X - 8, G - 15, 16, 16, INK); planke(u, X - 7, G - 14, 14, 14, F.tre, 3); for (let j = 0; j < 10; j++) for (let i = 0; i < 10; i++) u.p(X - 5 + i, G - 12 + j, tone(F.vann, 0.2 + (9 - j) * 0.012 + ((i + j) % 11 < 3 ? 0.26 : 0), i, j)); u.flate(X, G - 12, 1, 10, BARK[2]); u.flate(X - 5, G - 8, 10, 1, BARK[2]); };
// lyst vindu med gardiner og uten blomster, like stort som det i husdeler.js
const gardin = u => { u.flate(X - 14, G - 32, 28, 28, INK); planke(u, X - 13, G - 31, 26, 26, PANEL.hvit, 3); for (let j = 0; j < 20; j++) for (let i = 0; i < 20; i++) u.p(X - 10 + i, G - 28 + j, tone(F.vann, 0.2 + (19 - j) * 0.008 + ((i + j) % 17 < 4 ? 0.26 : 0), i, j)); for (let j = 0; j < 20; j++) for (let i = 0; i < 20; i++) { const d = Math.min(i, 19 - i); if (d < 6.4 - Math.sin(Math.min(1, j / 13) * Math.PI) * -1.2 - j * 0.24 || j < 3) u.p(X - 10 + i, G - 28 + j, tone(PANEL.hvit, 0.7 + (i % 3 === 0 ? -0.2 : 0) - (j < 3 && i % 4 === 0 ? 0.1 : 0), i, j)); } u.flate(X - 1, G - 28, 2, 20, PANEL.hvit[4]); u.flate(X + 1, G - 28, 1, 20, INK); u.flate(X - 10, G - 19, 20, 2, PANEL.hvit[4]); planke(u, X - 16, G - 6, 32, 5, PANEL.hvit, 5, { lys: -0.04 }); };
// Lyset inne: skjæret fra ildstedet og flammen fra et stearinlys. Bare glasset, og legges oppå det mørke vinduet, så skjermen kan la det flakke. To bilder av hvert: x, bilde -> farge eller 0
const GLASS = { h: [-10, -28, 20, 15, (i, j) => i === 9 || i === 10 || j === 8 || j === 9], d: [-10, -28, 20, 20, (i, j) => i > 8 && i < 12 || j === 9 || j === 10], s: [-5, -12, 10, 10, (i, j) => i === 5 || j === 4] };
const stoffet = (i, j) => Math.min(i, 19 - i) < 6.4 - Math.sin(Math.min(1, j / 13) * Math.PI) * -1.2 - j * 0.24 || j < 3;
const lysskjaer = (slag, ild, nr) => u => { const [x, y, b, h, spros] = GLASS[slag], liten = slag === 's', cx = ild ? b * (nr ? 0.34 : 0.4) : b * 0.3 - 0.5, cy = ild ? h + 1 : h - (liten ? 3 : 6), rad = (ild ? 1.02 : 0.5) * b;
  for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { if (spros(i, j)) continue; const d = Math.hypot(i - cx, (j - cy) * (ild ? 0.95 : 1.1)) / rad, t = slag === 'd' && stoffet(i, j), L = (ild ? 0.95 : 0.9) * Math.max(0, 1 - d) ** (ild ? 1.1 : 0.9) + (nr ? 0 : 0.03) + 0.04; u.p(X + x + i, G + y + j, tone(SKJAER, t ? (stoffet(i + 1, j) && stoffet(i - 1, j) ? L * 0.5 + 0.1 + (i % 3 === 0 ? -0.12 : 0) : 0.02) : L, i, j)); }
  if (!ild) { const a = X + x + Math.round(cx), c = G + y + Math.round(cy); u.flate(a, c + 1, 2, y + h + G - c - 1, '#e8d8b0'); u.flate(a, c - 1, 2, 2, '#ffe9a0'); u.p(a + (nr ? 1 : 0), c - 2, '#ffc860'); if (!nr) u.p(a, c - 3, '#f0a040'); } };
const potte = (u, x, y, f, fro) => { form(u, K([[X + x - 5, G + y - 9], [X + x + 5, G + y - 9], [X + x + 3.6, G + y], [X + x - 3.6, G + y]]), F.oransje, { rund: 3, lys: -0.06 }); lov(u, [[X + x, G + y - 13, 6, 5]], EIK, fro, { prikk: [6, f] }); };
// småtingene står på bakken foran veggen. Alle har fotpunktet midt nederst, og er høyst 40 brede så de får plass ved siden av døra
const TING = {
  vedstabel: u => { for (const x of [-19, 15]) planke(u, X + x, G - 27, 4, 27, F.tre, x + 30, { lys: 0.06 }); for (let r = 0; r < 4; r++) for (let i = 0; i < 5 - (r === 3 ? 1 : 0); i++) { const a = X - 12 + i * 6 + (r % 2) * 1.5, b = G - 3 - r * 5.4; form(u, E(a, b, 3.3, 3.1), F.tre, { rund: 3, lys: 0.12 + (stoy(i, r) - 0.5) * 0.2 }); u.p(a, b, BARK[3]); u.p(a + 1, b, BARK[4]); } },
  tonne: u => { form(u, K([[X - 7, G - 21], [X + 7, G - 21], [X + 9, G - 10], [X + 7, G], [X - 7, G], [X - 9, G - 10]]), F.tre, { rund: 6, lys: 0.06, tekst: x => x % 4 === 0 ? -0.18 : 0 }); for (const y of [-17, -5]) u.flate(X - 8, G + y, 16, 2, F.jern[3]); u.mal(E(X, G - 21, 7, 2.4), INK); u.mal(E(X, G - 21, 5.6, 1.6), F.vann[4]); u.flate(X - 3, G - 22, 4, 1, F.vann[6]); },
  benk: u => { for (const x of [-15, 12]) planke(u, X + x, G - 11, 4, 11, BARK, x + 20, { lys: 0.08 }); planke(u, X - 18, G - 23, 37, 5, F.tre, 4, { lys: 0.08 }); planke(u, X - 19, G - 13, 39, 5, F.tre, 7, { lys: 0.16, spiker: 1 }); },
  krukker: u => { potte(u, -10, -1, LILLA, 3); potte(u, 9, 0, F.gul, 8); potte(u, 0, 2, F.rod, 5); },
  bed: u => { form(u, E(X, G - 3, 19, 4), F.jord, { rund: 3, tekst: (x, y) => (stoy(x, y, 3) - 0.5) * 0.3 }); lov(u, [[X - 12, G - 8, 6, 5], [X, G - 9, 7, 6], [X + 12, G - 8, 6, 5]], EIK, 12, { prikk: [16, F.rosa] }); for (let i = 0; i < 8; i++) planke(u, X - 20 + i * 5.3, G - 5 - (i % 2), 3, 7, PANEL.hvit, i, { lys: 0.04 }); },
  kaalbed: u => { form(u, E(X, G - 3, 19, 5), F.jord, { rund: 3, tekst: (x, y) => (stoy(x, y, 3) - 0.5) * 0.3 + (x % 7 === 0 ? -0.1 : 0) }); for (const [x, y] of [[-12, -6], [0, -7], [12, -6], [-6, -2], [7, -2]]) { form(u, E(X + x, G + y, 5.4, 4.6), F.kal, { rund: 4, tekst: (a, b) => (a + b) % 3 === 0 ? -0.1 : 0 }); form(u, E(X + x, G + y - 1, 2.6, 2.4), F.gress, { rund: 2, lys: 0.24 }); } },
  hagetroll: u => { form(u, K([[X - 5, G - 9], [X + 5, G - 9], [X + 6, G], [X - 6, G]]), F.bla, { rund: 4 }); form(u, E(X, G - 12, 4.4, 4), F.hudA, { rund: 3 }); form(u, K([[X - 5, G - 9], [X + 5, G - 9], [X, G - 2]]), PANEL.hvit, { rund: 2 }); form(u, P([[X - 6, G - 14], [X + 6, G - 14], [X + 2, G - 25]]), F.rod, { rund: 3 }); u.p(X - 2, G - 12, INK); u.p(X + 2, G - 12, INK); },
};

// ---- snø: dekker flatene, men stopper litt over nedkanten, i bølger
const snoen = (u, flater) => { const m = flater.map(q => u.maske(P(Q(q)))); return sno(u, (x, y) => m.some((a, i) => { if (!a[y * u.b + x]) return false; let n = 0; while (n < 15 && a[(y + n) * u.b + x]) n++; return n > 3 + mykstoy(x / 8, i, 5) * 10; }), { ut: 1, fro: 3, tekst: (x, y) => (mykstoy(x / 14, y / 8, 8) - 0.5) * 0.3 }); };
// skjærer bort det tomme rundt. med: et bilde til, så sommer og vinter får samme mål og fotpunkt
const skaaret = (u, fx = X, fy = G, med = u) => { let a = u.b, b = u.h, c = 0, d = 0; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y) || med.a(x, y)) { a = Math.min(a, x); b = Math.min(b, y); c = Math.max(c, x); d = Math.max(d, y); } const v = new Bilde(c - a + 1, d - b + 1); for (let y = b; y <= d; y++) for (let x = a; x <= c; x++) v.d.set(u.d.subarray((y * u.b + x) * 4, (y * u.b + x) * 4 + 4), ((y - b) * v.b + x - a) * 4); return { u: v, fx: fx - a, fy: fy - b }; };
const nytt = f => { const u = new Bilde(LB, LH); f(u); return u; }, ferdig = (u, ut) => { u.kontur(KANT); return skaaret(u, X, ut || G); };

// Alle delene. bare: navnene som trengs, ellers alle. En del med _v er vinterbildet
function husformer(legg, med = () => true) {
  const ut = {}, inn = (n, f, y, bar) => { if (!med(n)) return; ut[n] = bar ? skaaret(nytt(f), X, G) : ferdig(nytt(f), y); if (legg) legg(n, ut[n].u, ut[n].fx, ut[n].fy); };
  // Snøen er et eget lag, likt for alle slags tak, så den kan komme og gå gradvis. Kvistene stikker opp av den
  const lagene = { ...FORM, ...SIDETAK, sval }, kvister = (d, m) => u => (d.kvister || []).forEach(([x, y], i) => kvist(u, x, y, m, 4 + i * 4));
  const snoet = (n, tegn, flater, kv) => { const bilde = (m, v) => nytt(u => { tegn(u, m); if (v) snoen(u, flater); if (kv) { kv(m)(u); if (v) snoen(u, kv.flater); } }), [a, b] = [TEKKE.rod, TEKKE.bla]; inn(n, u => u.d.set(snolag(bilde(a), bilde(b), (q => () => q.shift())([bilde(a, 1), bilde(b, 1)])).d), 0, 1); };
  for (const [n, d] of Object.entries(lagene)) { const kv = d.kvister && Object.assign(m => kvister(d, m), { flater: d.kvister.flatMap(k => kvistflater(...k)) }); snoet(`t_${n}_sno`, d.tegn, d.foran ? d.flater.slice(0, 1) : d.flater, kv); if (d.foran) snoet(`t_${n}_f_sno`, d.foran, d.flater.slice(1)); }
  // hvite flater til kanten rundt et valgt hus
  const hvit = (n, f) => inn(n, u => { f(u); u.kontur(KANT); for (let k = 3; k < u.d.length; k += 4) if (u.d[k]) u.d.fill(255, k - 3, k + 1); }, 0, 1);
  for (const [n, d] of Object.entries(lagene)) hvit(`t_${n}_k`, u => { const g = d.gavl || (n === 'romgavl' && ROMGAVL.vegg); if (g) VEGGER.puss.gavl(u, Q(g)); d.tegn(u, TEKKE.rod); if (d.foran) d.foran(u, TEKKE.rod); }); hvit('v_taarn_k', u => taarn(u, 'stein'));
  for (const [t, m] of Object.entries(TEKKE)) { for (const [f, d] of Object.entries(lagene)) { inn(`t_${f}_${t}`, u => { d.tegn(u, m); kvister(d, m)(u); }); if (d.foran) inn(`t_${f}_${t}_f`, u => d.foran(u, m)); } }
  for (const [n, v] of Object.entries(VEGGER)) {
    if (!v.gammel) { inn('v_' + n, u => { v.vegg(u, X - 60, G - 68, 120, 64); fot(u, X - 58, 118); }); inn('v_etasje_' + n, u => { v.vegg(u, X - 60, G - 114, 120, 50); planke(u, X - 63, G - 66, 126, 6, F.tre, 4, { lys: 0.1, spiker: 1 }); }); inn('v_rom_' + n, u => { v.vegg(u, X + 61, G - 56, 62, 52); fot(u, X + 63, 60); }); }
    for (const f of ['gavl', 'vinkel']) inn(`v_${f}_${n}`, u => v.gavl(u, Q(FORM[f].gavl))); inn('v_romgavl_' + n, u => v.gavl(u, Q(ROMGAVL.vegg))); inn('v_taarn_' + n, u => taarn(u, n)); }
  for (const [n, f] of Object.entries(PIPER)) { const [a, b] = [f, u => { f(u); hauger(u, [[X, G - 60, 11, 4]], { ut: 1 }); }].map(q => { const u = nytt(q); u.kontur(KANT); return u; }), k = kopi(a); for (let i = 3; i < k.d.length; i += 4) if (k.d[i]) k.d.fill(255, i - 3, i + 1); for (const [m, u, v] of [['', a, b], ['_v', b, a], ['_k', k, k]]) { const q = ut['p_' + n + m] = skaaret(u, X, G - 60, v); if (legg) legg('p_' + n + m, q.u, q.fx, q.fy); } }
  for (const [n, r] of Object.entries(DORF)) { inn('d_bue_' + n, buedor(r)); inn('d_skodder_' + n, skodder(r)); }
  inn('d_vindu', gardin); inn('d_vindu_v', u => { gardin(u); hauger(u, [[X, G - 6, 15, 3]], { fro: 27 }); }); inn('d_smaa', smaavindu); for (const v of ['h', 'd', 's']) for (const [n, ild] of [['ild', 1], ['stearin', 0]]) for (const nr of [0, 1]) inn(`d_${n}_${v}${nr}`, lysskjaer(v, ild, nr), 0, 1); for (const [n, f] of Object.entries(TING)) { inn('u_' + n, f); inn(`u_${n}_v`, u => { f(u); const Y = Array.from({ length: LB }, (_, x) => { let y = 0; while (y < LH && !u.a(x, y)) y++; return y; }); sno(u, (x, y) => y - Y[x] < 2 + mykstoy(x / 4, 2, 7) * 3, { fro: 2 }); }); }
  for (let i = 0; i < 6; i++) { const u = dott(i); ut['piperoyk' + i] = { u, fx: u.b / 2, fy: u.h / 2 }; if (legg) legg('piperoyk' + i, u, u.b / 2, u.h / 2); }
  return ut;
}

// Fasit for skjermen: delene i rekkefølge, bakerst først, som [navn, x, y, speilet]. h_ er delene i husdeler.js.
// o: { vegg, tekke, form, pipe, dor, bue, skodder, ting: [venstre, høyre], etasje, venstre, hoyre: 0, 'rom', 'romgavl' eller 'taarn', sval, speil, blomster }
function deler(o) {
  const q = [], e = o.etasje ? -46 : 0, w = o.vegg, gml = VEGGER[w].gammel, v = n => gml ? 'h_' + (n || 'vegg_') + w : 'v_' + (n || '') + w, F_ = FORM[o.form], s0 = o.speil ? 1 : 0, vin = o.gardin ? 'd_vindu' : 'h_vindu', smaa = 'd_smaa';
  const d = (n, x = 0, y = 0, s = s0) => q.push([n, s0 && s === s0 ? -x : x, y, s]);
  d('p_' + o.pipe, F_.pipe[0], F_.pipe[1] + e);
  for (const [t, s] of [[o.venstre, 1], [o.hoyre, 0]]) if (t) { const r = (n, x = 0, y = 0) => q.push([n, s ? -x : x, y, s]); if (t === 'taarn') { r('v_taarn_' + w); r(smaa, 84, -72); r(smaa, 84, -24); r('t_spir_' + o.tekke); } else { r(v('rom_')); if (t === 'romgavl') r('v_romgavl_' + w); r(vin, t === 'romgavl' ? 92 : 99, -16); r(t === 'romgavl' ? 't_romgavl_' + o.tekke : TAKFARGE[o.tekke] && !['skifer', 'spon'].includes(o.tekke) ? 'h_romtak_' + o.tekke : 't_romgavl_' + o.tekke); } }
  d(v()); d(o.bue ? 'd_bue_' + o.dor : ['bla', 'hvit', 'brun'].includes(o.dor) ? 'd_bue_' + o.dor : 'h_dor_' + o.dor); for (const x of [-39, 40]) { if (o.skodder) d('d_skodder_' + o.skodder, x, -18); d(vin, x, -18); }
  if (o.etasje) { d(v('etasje_')); for (const x of [-38, 0, 38]) d(vin, x, -71); }
  if (o.blomster) d('h_blomster');
  if (o.form === 'gavl') d('v_gavl_' + w, 0, e); d(`t_${o.form}_${o.tekke}`, 0, e); if (o.form === 'vinkel') { d('v_vinkel_' + w, 0, e); d(`t_vinkel_${o.tekke}_f`, 0, e); }
  for (const [x, y] of F_.smaa || []) d(smaa, x, y + e);
  if (o.sval) d('t_sval_' + o.tekke); (o.ting || []).forEach((t, i) => t && d('u_' + t, i ? 42 : -42, 5));
  return q;
}
// Navnene skjermen bruker, se Husbilde.cpp, så arket ikke fylles med kombinasjoner ingen får se
const TAARNVEGG = ['stein', 'tegl'], ROMTAK = ['rod', 'bla', 'gronn', 'gul', 'lilla', 'rosa'];
const brukte = n => /^v_taarn_(?!k$)/.test(n) ? TAARNVEGG.includes(n.slice(8)) : !/^d_skodder_(gul|lilla|brun)$/.test(n);

// ---- røyken fra pipa: ett dott i seks trinn, fra tett og liten til store, tynne slør som løser seg opp
const ROYK = rampe('#5c5a80', '#9c9ab8', '#d4d2de', '#fffdf4');
const dott = i => { const r = [5, 7.5, 11, 14.5, 18, 21][i], n = Math.ceil(r * 2.5 + 6), c = n / 2, u = new Bilde(n, n), q = Array.from({ length: 9 }, (_, k) => { const a = k * 2.4 + i, d = r * (0.2 + stoy(k, i, 9) * 0.62); return [c + Math.cos(a) * d * 1.15, c + Math.sin(a) * d * 0.72, r * (0.3 + stoy(k, i, 4) * 0.26)]; });
  form(u, q.map(([x, y, a]) => E(x, y, a)), ROYK, { rund: r * 0.6, kant: null, lys: 0.16, prikk: 0.2 }); if (i > 1) for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) if (u.a(x, y)) { const t = mykstoy(x / 4.2, y / 3.4, i) + (Math.hypot(x - c, y - c) / r - 0.6) * 0.3; if (t > [0, 0, 0.92, 0.74, 0.58, 0.44][i]) u.d[(y * n + x) * 4 + 3] = 0; } return u; };
module.exports = { brukte, dott,  LB, LH, X, G, Q, flaten, mone, raft, vindski, gavltak, kvist, kvistflater, bjelke, mur, panel, snoen, skaaret, bord, TING, torven, halmen, PIPER, husformer, deler, FORM, TEKKE, VEGGER, HALM, STEIN, MURTEGL, PANEL, TAKFARGE };
