// Brygge, båter og det som står på brygga. Dekket er ruter på 32 som henger sammen, og kantene legges oppå der det er vann ved siden av
// brygge_l0-3: planker som ligger bortover (gangen ut fra land), brygge_s0-3: planker som ligger oppover (kai og bryggehode). Fotpunktet er midt i ruten
// brygge_sor, brygge_vest, brygge_ost og brygge_nord: kanten mot vannet. brygge_paal og brygge_lykt sorteres etter foten, som folk
// En robåt er to bilder, _bak og _frem, så den som ror, sitter mellom dem. robaat ligger bortover, og robaat_opp ligger oppover. Handelsbåten er delt på samme måte
'use strict';
const { E, P, K, S, F, INK, rampe, stoy, mykstoy, ny, form } = require('./kunst.js'), { topp } = require('./vinter.js');
const DEKK = rampe('#2c1a2a', '#6a4238', '#a8714a', '#e6b878'), MORK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), JERN = rampe('#141830', '#3a4668', '#7088a8', '#c8dcec'), SEIL = rampe('#6a5038', '#c8a878', '#f0dcb0', '#fffbe0'), ROD = rampe('#3a0e28', '#8a1c34', '#d0404a', '#ff9a7c'), BLA = rampe('#101c44', '#24488c', '#4a8ed0', '#a8e0f4'), GRONN = rampe('#0c2a2c', '#1c5a48', '#48986a', '#b4e0a0'), TAU = rampe('#4a3028', '#8a6848', '#c8a878', '#f4e4b8'), GULL = rampe('#6a2a10', '#c87820', '#ffc040', '#fff4b0'), KANT = '#0a0a1e', SKUM = '#dff6ff', VANN = '#0c2450';
const R = 32, G = 16; // ruten, og margen rundt mens den tegnes, så avrundingen ikke synes i skjøtene
const klipp = (u, x, y, b, h) => ny(b, h, v => v.legg(u, -x, -y)), aarer = (l, h, fro) => (x, y) => (mykstoy(x / l, y / h, fro) - 0.5) * 0.36;
const skumlinje = (u, x, X, y, k = 0) => { for (let i = x; i < X; i++) if (Math.sin(i * 0.55 + k) > -0.45) u.p(i, y + (Math.sin(i * 0.26 + k * 2) > 0.35 ? 1 : 0), SKUM, 220); };
// en rett stokk. En strek av sirkler ville sett ut som perler på en snor
const stav = (x, y, X, Y, r) => { const l = Math.hypot(X - x, Y - y) || 1, a = (Y - y) / l * r, b = (x - X) / l * r; return P([[x + a, y + b], [X + a, Y + b], [X - a, Y - b], [x - a, y - b]]); };

// ---------------------------------------------------------------- dekket
// fire planker i hver rute. Nummeret følger raden, så en planke fortsetter i ruten ved siden av
function dekk(staar, n, sno) {
  const u = ny(R + 2 * G, R + 2 * G, u => { u.flate(0, 0, u.b, u.h, KANT); for (let i = -2; i < 6; i++) { const a = G + i * 8, v = (stoy(i & 3, n, 5) - 0.5) * 0.2, q = staar ? [a, -4, a + 6, u.h + 4] : [-4, a, u.b + 4, a + 6]; form(u, P([[q[0], q[1]], [q[2], q[1]], [q[2], q[3]], [q[0], q[3]]]), DEKK, { rund: 2, kant: null, lys: 0.06 + v, tekst: staar ? aarer(2, 15, n * 9 + i) : aarer(15, 2, n * 9 + i) });
    const m = G + 4 + (stoy(i & 3, n, 8) > 0.5 ? 20 : 2); if (stoy(i & 3, n, 9) > 0.4) for (const e of [0, 3]) staar ? u.p(a + 2 + e - 1, m, MORK[1]) : u.p(m, a + 2 + e - 1, MORK[1]); } });
  // om vinteren er brygga gått opp: rim på plankene, og små fonner som blir liggende her og der
  const v = klipp(u, G, G, R, R); if (sno) for (let y = 0; y < R; y++) for (let x = 0; x < R; x++) { const p = staar ? x & 7 : y & 7; if (p > 5) continue; const kant = Math.min(x, y, 31 - x, 31 - y), t = mykstoy(x / 8, y / 8, n + 3) - (kant < 4 ? (4 - kant) * 0.12 : 0) - (p === 5 ? 0.08 : 0); if (t > 0.66) v.p(x, y, t > 0.74 ? '#eef5ff' : '#cddcf4'); else { const i = (y * R + x) * 4, k = p === 0 ? 0.6 : 0.3; for (const [e, c] of [200, 216, 240].entries()) v.d[i + e] = Math.round(v.d[i + e] * (1 - k) + c * k); } }
  return [v, 16, 16];
}
// en pæl som går ned i vannet: mørkere og grønnere nederst, og skum der den møter vannet
const paal = (u, x, y, h, w = 7) => { form(u, P([[x - w / 2, y], [x + w / 2, y], [x + w / 2, y + h], [x - w / 2, y + h]]), MORK, { rund: 3, tekst: (a, b) => (mykstoy(a / 2, b / 9, 7) - 0.5) * 0.3 }); for (let j = y + h - 7; j < y + h; j++) for (let i = Math.ceil(x - w / 2) + 1; i < x + w / 2 - 1; i++) if (stoy(i, Math.round(j), 3) > 0.35) u.p(i, Math.round(j), GRONN[2 + (i & 1)]); };
const vannlinje = (u, x, y, w) => { u.flate(Math.round(x - w / 2 - 1), y, Math.round(w + 3), 1, SKUM, 220); u.flate(Math.round(x - w / 2 + 1), y + 1, Math.round(w - 1), 1, SKUM, 110); };
const skygge = (u, x, y, b, h) => { for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) if (!u.a(x + i, y + j)) u.p(x + i, y + j, VANN, Math.round(150 * (1 - j / h) + 30)); };

const KANTER = {
  // framsiden: en bjelke under plankene og én pæl i hver rute. Fotpunktet er midt i ruten på dekket, så kanten begynner 16 under
  sor: s => { const u = ny(R + 2 * G, 46, u => { for (const x of [G - 16, G + 16, G + 48]) paal(u, x, 10, 24, 8); form(u, P([[-6, 6], [R + 2 * G + 6, 6], [R + 2 * G + 6, 14], [-6, 14]]), MORK, { rund: 3, lys: 0.02, tekst: aarer(13, 2, 4), kant: null }); u.flate(0, 5, u.b, 1, KANT); u.flate(0, 14, u.b, 1, KANT); for (let i = 0; i < 9; i++) { const x = i * 8 - 1; form(u, P([[x, 0], [x + 6, 0], [x + 6, 5], [x, 5]]), DEKK, { rund: 2, lys: -0.02 + (stoy(i & 3, 5) - 0.5) * 0.2 }); } u.flate(0, 0, u.b, 1, DEKK[5]); }); for (const x of [G + 16]) { form(u, E(x, 10, 2, 2), JERN, { rund: 1, lys: 0.2 }); vannlinje(u, x, 33, 8); }
    if (s) { for (let x = 0; x < u.b; x++) { const d = 2 + Math.round(mykstoy(x / 5, 1, 4) * 3); for (let j = 0; j < d; j++) u.p(x, j, j === d - 1 ? '#a9bfe6' : '#f4f9ff'); } } skygge(u, 0, 15, u.b, 24); return [klipp(u, G, 0, R, 40), 16, -16]; },
  sor_l: s => { const u = ny(R + 2 * G, 46, u => { for (const x of [G + 16]) paal(u, x, 8, 26, 9); form(u, P([[-6, 0], [R + 2 * G + 6, 0], [R + 2 * G + 6, 9], [-6, 9]]), MORK, { rund: 3, lys: 0.06, tekst: aarer(13, 2, 8), kant: null }); u.flate(0, 9, u.b, 1, KANT); form(u, E(G + 16, 5, 2, 2), JERN, { rund: 1, lys: 0.2 }); }); vannlinje(u, G + 16, 33, 9); if (s) for (let x = 0; x < u.b; x++) { const d = 2 + Math.round(mykstoy(x / 5, 1, 4) * 3); for (let j = 0; j < d; j++) u.p(x, j, j === d - 1 ? '#a9bfe6' : '#f4f9ff'); } skygge(u, 0, 10, u.b, 26); return [klipp(u, G, 0, R, 40), 16, -16]; },
  // sidene: en stokk langs kanten med en pæl midt i ruten
  vest: s => side(0, s), ost: s => side(1, s),
  nord: s => { const u = ny(R + 2 * G, 10, u => form(u, P([[-6, 2], [R + 2 * G + 6, 2], [R + 2 * G + 6, 7], [-6, 7]]), MORK, { rund: 2, lys: 0.12, tekst: aarer(13, 2, 6) })); if (s) u.flate(0, 1, u.b, 3, '#f4f9ff'); return [klipp(u, G, 0, R, 10), 16, 20]; },
};
function side(ost, s) {
  const u = ny(26, R + 2 * G + 20, u => { const x = ost ? 8 : 17; form(u, P([[x - 3, -6], [x + 3, -6], [x + 3, u.h + 6], [x - 3, u.h + 6]]), MORK, { rund: 3, lys: 0.08, tekst: aarer(2, 13, 5) });
    paal(u, ost ? x + 4 : x - 4, G + 8, 20, 7); form(u, E(ost ? x + 4 : x - 4, G + 7, 4.4, 2.8), DEKK, { rund: 2, lys: 0.1 }); });
  vannlinje(u, ost ? 12 : 13, G + 28, 7); if (s) { for (let y = 0; y < u.h; y++) for (let x = ost ? 6 : 15; x < (ost ? 10 : 19); x++) if (mykstoy(x / 3, y / 5, 3) > 0.25) u.p(x, y, '#eef5ff'); form(u, E(ost ? 12 : 13, G + 6, 4, 2), SNO, { rund: 2, lys: 0.1, kant: null }); }
  if (ost) for (let y = 0; y < u.h; y++) for (let x = 11; x < 22; x++) if (!u.a(x, y)) u.p(x, y, VANN, Math.round(130 * (1 - (x - 11) / 11)));
  return [klipp(u, 0, G, 26, R), ost ? 8 - 16 : 17 + 16, 16];
}
const SNO = rampe('#6d84bc', '#a9bfe6', '#dfeafa', '#ffffff');

// ---------------------------------------------------------------- båtene. l er vannlinja. Bildet klippes der, og litt av skroget skimtes under
const dypp = (u, l) => { for (let y = l; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y)) u.d[(y * u.b + x) * 4 + 3] = y < l + 4 ? 90 - (y - l) * 20 : 0; return u; };
const ferdig = (b, h, f) => { const u = ny(b, h, f); u.kontur(KANT); return u; };
// robåt på langs. Baugen peker mot høyre, og akterspeilet er rett. Tofter til to som ror og en bak
const RO = { bak: r => ferdig(92, 40, u => { form(u, K([[5, 13], [16, 8], [46, 7], [74, 8], [88, 12], [74, 21], [46, 24], [14, 22]]), MORK, { rund: 4, lys: -0.1, tekst: aarer(16, 2, 3) }); for (const x of [36, 58]) form(u, stav(x, 9, x + 1, 20, 1.2), MORK, { rund: 1, lys: 0.1, kant: null }); for (const x of [20, 44, 65]) form(u, P([[x, 9], [x + 7, 9], [x + 7, 20], [x - 1, 20]]), DEKK, { rund: 2, lys: 0.1, tekst: aarer(2, 9, x) }); form(u, S([[5, 13, 1.8], [16, 8, 1.6], [46, 7, 1.6], [74, 8, 1.6], [88, 12, 1.8]]), r, { rund: 2, lys: 0.12 }); }),
  frem: r => { const u = ferdig(92, 40, u => { form(u, K([[4, 12], [13, 20], [46, 24], [74, 20], [89, 11], [82, 26], [70, 34], [20, 34], [8, 27]]), DEKK, { rund: 7, lys: -0.04, tekst: (x, y) => (mykstoy(x / 15, y / 2, 3) - 0.5) * 0.22 + ((y + Math.round(((x - 46) / 26) ** 2)) % 6 < 1 ? -0.22 : 0) }); form(u, S([[4, 12, 1.8], [13, 20, 2.2], [46, 24, 2.2], [74, 20, 2.2], [89, 11, 1.8]]), r, { rund: 2.4, lys: 0.1 }); form(u, stav(89, 13, 89, 8, 1.8), DEKK, { rund: 2, lys: 0.1 }); for (const x of [33, 55]) form(u, stav(x, 22, x, 18, 1.3), JERN, { rund: 1 }); }); dypp(u, 31); skumlinje(u, 9, 82, 30); return u; } };
// robåt sett bakfra eller forfra: smal, med baugen mot nord
const OPP = { bak: r => ferdig(56, 84, u => { form(u, K([[28, 3], [42, 18], [48, 40], [44, 66], [12, 66], [8, 40], [14, 18]]), MORK, { rund: 5, lys: -0.06, tekst: aarer(2, 16, 3) }); for (const y of [18, 34, 52]) form(u, P([[y < 20 ? 15 : 10, y], [y < 20 ? 41 : 46, y], [y < 20 ? 42 : 46, y + 7], [y < 20 ? 14 : 10, y + 7]]), DEKK, { rund: 2, lys: 0.1, tekst: aarer(9, 2, y) }); form(u, S([[11, 66, 2.2], [7, 40, 2.2], [13, 18, 2.2], [28, 3, 2.6], [43, 18, 2.2], [49, 40, 2.2], [45, 66, 2.2]]), r, { rund: 2.6, lys: 0.1 }); }),
  frem: r => { const u = ferdig(56, 84, u => { form(u, K([[11, 65], [45, 65], [42, 77], [36, 81], [20, 81], [14, 77]]), DEKK, { rund: 6, lys: -0.02, tekst: (x, y) => y % 5 < 1 ? -0.22 : 0 }); form(u, stav(11, 66, 45, 66, 2.4), r, { rund: 2.6, lys: 0.1 }); }); dypp(u, 77); skumlinje(u, 13, 44, 76); return u; } };
const aare = (u, x, y, X, Y) => { form(u, stav(x, y, X, Y, 1.3), DEKK, { rund: 1.5, lys: 0.12 }); const l = Math.hypot(X - x, Y - y), a = (X - x) / l, b = (Y - y) / l; form(u, S([[X, Y, 1.8], [X + a * 5, Y + b * 5, 3], [X + a * 11, Y + b * 11, 2.4]]), DEKK, { rund: 2, lys: 0.18 }); };
// handelsbåten: bred, med mast, last og seil. 0 ligger ved brygga med seilet nede, 1 og 2 seiler
const HL = 132, SK = [[8, 96], [20, 106], [80, 111], [136, 105], [158, 86]];
const handel = { bak: seil => ferdig(176, 150, u => {
    form(u, K([[8, 95], [26, 90], [80, 88], [132, 89], [158, 86], [136, 107], [80, 113], [20, 108]]), MORK, { rund: 5, lys: -0.08, tekst: aarer(18, 2, 6) });
    form(u, stav(82, 104, 82, 12, 2.8), DEKK, { rund: 3, tekst: aarer(2, 12, 2) }); u.strek([[82, 14], [14, 92]], TAU[2]); u.strek([[83, 14], [152, 88]], TAU[2]);
    if (seil) { const b = seil > 1 ? 5 : 0; form(u, K([[82, 20], [104 + b, 26], [126 + b, 24], [134 + b, 50], [130, 82], [104 + b * 1.6, 86], [80, 80], [86 + b, 50]]), SEIL, { rund: 11, lys: 0.02, tekst: (x, y) => (Math.floor((x - y * 0.12 - b * Math.sin(y / 20)) / 11) % 2 ? -0.03 : 0.03) + (y % 16 === 0 ? -0.12 : 0) });
      for (let y = 18; y < 88; y++) for (let x = 78; x < 142; x++) if (Math.floor((x - 78 - Math.sin((y - 20) / 20) * 4) / 11) % 2 && u.a(x, y)) { const i = (y * u.b + x) * 4, l = u.d[i] / 255; if (l > 0.5) { u.d[i] = 26 + 60 * l; u.d[i + 1] = 60 + 98 * l; u.d[i + 2] = 92 + 112 * l; } } form(u, stav(80, 20, 128 + b, 23, 2), DEKK, { rund: 2 }); form(u, P([[83, 6], [104 + b, 9 + b * 0.5], [96 + b, 12], [102 + b, 16], [83, 15]]), ROD, { rund: 2, lys: 0.06 }); }
    else { form(u, stav(40, 78, 128, 72, 1.8), DEKK, { rund: 2 }); form(u, S([[42, 80, 3.4], [62, 80, 5.4], [82, 77, 4.6], [104, 77, 5.6], [126, 74, 3.4]]), SEIL, { rund: 4 }); for (const x of [52, 72, 94, 114]) u.flate(x, 72, 2, 13, TAU[1]); }
    form(u, S([[8, 95, 2], [26, 90, 1.8], [80, 88, 1.8], [132, 89, 1.8], [158, 86, 2]]), ROD, { rund: 2, lys: 0.06 }); }),
  frem: (seil, bolge) => { const u = ferdig(176, 150, u => {
      // lasten: to sekker, en kasse og en tønne foran masta
      form(u, P([[98, 90], [116, 90], [116, 107], [98, 107]]), DEKK, { rund: 2, lys: 0.02, tekst: (x, y) => (y - 90) % 6 < 1 ? -0.24 : 0 }); u.strek([[99, 91], [115, 106]], MORK[2]); form(u, K([[118, 92], [122, 87], [130, 89], [134, 100], [130, 107], [119, 107]]), SEIL, { rund: 5, lys: -0.06 }); form(u, K([[60, 94], [64, 90], [73, 90], [76, 100], [74, 108], [60, 108]]), TAU, { rund: 5, lys: 0.02 });
      form(u, K([[7, 94], [20, 106], [80, 111], [136, 105], [160, 82], [153, 110], [138, 130], [116, 137], [34, 137], [14, 122]]), DEKK, { rund: 11, lys: -0.06, tekst: (x, y) => (mykstoy(x / 17, y / 2, 3) - 0.5) * 0.24 + ((y + Math.round(((x - 80) / 34) ** 2)) % 8 < 1 ? -0.24 : 0) }); form(u, S(SK.map(([x, y]) => [x, y, 2.6])), ROD, { rund: 3, lys: 0.06 });
      form(u, S([[158, 90, 3.4], [163, 74, 3], [160, 66, 2.4], [154, 67, 1.8]]), GULL, { rund: 3 }); form(u, stav(8, 96, 4, 84, 3), GULL, { rund: 3, lys: -0.04 }); });
    dypp(u, HL); skumlinje(u, 18, 144, HL - 1, bolge * 2); if (seil) for (let i = 0; i < 5; i++) { u.flate(2 + i * 6 + bolge * 2, HL + 2 + i * 3, 22 - i * 3, 1, SKUM, 170 - i * 28); u.flate(140 + i * 4 - bolge * 2, HL + i * 2, 14 - i * 2, 1, SKUM, 200 - i * 30); } return u; } };
// båt som bygges på land: kjølen, så spantene, så bordene
const bygg = n => ferdig(116, 70, u => { for (const x of [30, 84]) form(u, P([[x - 11, 68], [x - 6, 57], [x + 6, 57], [x + 11, 68]]), MORK, { rund: 3 }); if (n) for (let i = 0; i < 8; i++) { const x = 20 + i * 11, t = Math.abs(i - 3.5) / 3.5, h = 26 + t * t * 8; form(u, S([[x - 5, 56 - h * 0.8, 1.8], [x - 3, 56 - h * 0.2, 2], [x, 55, 2.2], [x + 4, 56 - h * 0.4, 2], [x + 4, 56 - h, 1.8]]), DEKK, { rund: 2, lys: 0.02 }); }
  form(u, S([[5, 20, 2.4], [8, 40, 2.8], [18, 54, 3], [58, 58, 3.2], [98, 54, 3], [109, 40, 2.8], [112, 16, 2.4]]), MORK, { rund: 3, lys: 0.08 }); if (n > 1) for (let k = 0; k < 4; k++) form(u, K([[11, 46 - k * 7], [32, 51 - k * 7], [58, 53 - k * 7], [84 - (k > 2 ? 26 : 0), 51 - k * 7], [104 - (k > 2 ? 40 : 0), 45 - k * 7], [103 - (k > 2 ? 40 : 0), 52 - k * 7], [84 - (k > 2 ? 26 : 0), 58 - k * 7], [58, 60 - k * 7], [32, 58 - k * 7], [13, 53 - k * 7]]), DEKK, { rund: 3, lys: 0.06 - k * 0.02, tekst: aarer(12, 2, k) }); });

// ---------------------------------------------------------------- tingene på og ved brygga
const FISK = [rampe('#1c3a5c', '#4a86b0', '#a4d4e8', '#f4fcff'), rampe('#5a2010', '#c05a20', '#ff9a3c', '#ffe08a')];
const TING = {
  brygge_paal: [16, 26, 8, 23, u => { form(u, P([[3.5, 5], [12.5, 5], [12.5, 23], [3.5, 23]]), MORK, { rund: 4, tekst: aarer(2, 9, 2) }); form(u, E(8, 5, 5, 3), DEKK, { rund: 2, lys: 0.12 }); for (const y of [12, 15, 18]) form(u, S([[3, y, 1.4], [8, y + 1.4, 1.4], [13, y, 1.4]]), TAU, { rund: 1.4, lys: 0.06 }); }],
  brygge_lykt: [22, 62, 8, 58, u => { form(u, stav(8, 58, 8, 8, 3), DEKK, { rund: 3, lys: 0.04, tekst: aarer(2, 9, 2) }); form(u, stav(7, 9, 17, 9, 1.8), DEKK, { rund: 2, lys: 0.08 }); form(u, P([[12, 16], [20, 16], [21, 28], [11, 28]]), JERN, { rund: 2 }); form(u, P([[13.5, 18], [18.5, 18], [19, 26], [13, 26]]), GULL, { rund: 3, lys: 0.12, kant: null }); u.flate(16, 11, 1, 5, JERN[4]); form(u, P([[11, 16], [16, 12], [21, 16]]), JERN, { rund: 2, lys: 0.1 }); }],
  fiskekasse: [36, 28, 18, 25, u => { form(u, P([[3, 11], [33, 11], [32, 26], [4, 26]]), DEKK, { rund: 3, tekst: (x, y) => y % 5 < 1 ? -0.24 : aarer(12, 2, 3)(x, y) }); for (const [i, [x, y]] of [[8, 9], [16, 8], [24, 9], [29, 10], [12, 6], [21, 5]].entries()) { form(u, E(x, y, 5.4, 2.8), FISK[i === 2 ? 1 : 0], { rund: 2, lys: 0.08 }); u.p(x + 3, y - 1, KANT); } }],
  garnstativ: [92, 60, 46, 56, u => { for (const x of [6, 46, 86]) form(u, stav(x, 57, x, 5, 2.4), MORK, { rund: 2, tekst: aarer(2, 9, x) }); for (let y = 8; y < 50; y++) for (let x = 7; x < 86; x++) { const s = Math.sin((x - 6) / 40 * Math.PI) ** 2 * 7, k = 38 - Math.abs(Math.sin(x * 0.12)) * 8, q = Math.round(y - s * 0.6); if (y < k + s && ((x + q) % 6 === 0 || (x - q + 240) % 6 === 0)) u.p(x, y, (x + y) % 3 ? TAU[5] : TAU[3]); } form(u, stav(2, 6, 90, 6, 2), DEKK, { rund: 2, lys: 0.1 }); for (let i = 0; i < 7; i++) { const x = 11 + i * 11.6, s = Math.sin((x - 6) / 40 * Math.PI) ** 2 * 7; form(u, E(x, 39 + s - Math.abs(Math.sin(x * 0.12)) * 8, 2.8, 2.6), i % 2 ? ROD : SEIL, { rund: 2, lys: 0.1 }); } }],
  fiskestativ: [74, 58, 37, 54, u => { for (const x of [6, 68]) { form(u, stav(x - 4, 55, x, 6, 2.2), MORK, { rund: 2 }); form(u, stav(x + 4, 55, x, 6, 2.2), MORK, { rund: 2, lys: 0.04 }); } for (const [y, r] of [[8, 0], [30, 1]]) { form(u, stav(2, y, 72, y, 1.8), DEKK, { rund: 2, lys: 0.08 }); for (let i = 0; i < 7; i++) { const x = 11 + i * 8.6, l = 15 + stoy(i, r) * 2; form(u, K([[x, y + 1], [x + 3.4, y + 6], [x + 1.4, y + l - 3], [x + 3, y + l + 1], [x - 3, y + l + 1], [x - 1.4, y + l - 3], [x - 3.4, y + 6]]), stoy(i, r, 4) > 0.72 ? FISK[1] : FISK[0], { rund: 2.4, lys: -0.04 }); u.p(Math.round(x + 1), y + 4, KANT); } } }],
  tonne: [24, 30, 12, 27, u => { form(u, K([[4, 4], [20, 4], [22.4, 15], [20, 28], [4, 28], [1.6, 15]]), DEKK, { rund: 7, tekst: x => x % 5 === 0 ? -0.2 : 0 }); for (const y of [9, 21]) u.flate(3, y, 18, 2, JERN[3]); for (const y of [9, 21]) u.flate(5, y, 6, 1, JERN[5]); form(u, E(12, 4.6, 7.6, 2.8), DEKK, { rund: 2, lys: 0.14 }); }],
  boye: [18, 26, 9, 21, u => { form(u, stav(9, 16, 9, 3, 1.2), MORK, { rund: 1 }); form(u, P([[10, 3], [17, 6], [10, 9]]), ROD, { rund: 2, lys: 0.1 }); form(u, E(9, 18, 6.4, 5), ROD, { rund: 5 }); form(u, P([[3, 17], [15, 17], [15, 20], [3, 20]]), SEIL, { rund: 2, kant: null }); }],
};

function brygge(legg) {
  const begge = (n, f) => { for (const s of [0, 1]) legg(n + (s ? '_v' : ''), ...f(s)); };
  for (let n = 0; n < 4; n++) { begge('brygge_l' + n, s => dekk(0, n, s)); begge('brygge_s' + n, s => dekk(1, n, s)); } for (const [n, f] of Object.entries(KANTER)) begge('brygge_' + n, f);
  // snø på det som ligger stille; båtene ute på vannet er alltid i bruk, og får bare snø på ripa
  const begge2 = (n, u, x, y, d = 2.6) => { legg(n, u, x, y); legg(n + '_v', topp(ny(u.b, u.h, v => v.legg(u, 0, 0)), d, 3), x, y); };
  for (const [e, r] of [['', DEKK], ['_bla', BLA], ['_rod', ROD]]) { legg('robaat' + e + '_bak', RO.bak(r), 46, 31); legg('robaat' + e + '_frem', RO.frem(r), 46, 31); legg('robaat' + e + '_opp_bak', OPP.bak(r), 28, 77); legg('robaat' + e + '_opp_frem', OPP.frem(r), 28, 77); }
  for (const [i, [X, Y]] of [[-16, 17], [-4, 20], [8, 17]].entries()) { legg('aare' + i, ferdig(60, 40, u => aare(u, 30, 6, 30 + X, 6 + Y)), 30, 6); legg('aare_opp' + i, ferdig(100, 40, u => { for (const t of [-1, 1]) aare(u, 50 + t * 13, 12, 50 + t * 34, 12 + [-6, 4, 9][i]); }), 50, 12); }
  for (const s of [0, 1, 2]) { const e = s ? '_' + s : ''; legg('handelsbaat' + e + '_bak', handel.bak(s), 84, HL); legg('handelsbaat' + e + '_frem', handel.frem(s, s === 2 ? 1 : 0), 84, HL); }
  for (const n of [0, 1, 2]) begge2('baatbygg' + n, bygg(n), 58, 64, 2); for (const [n, [b, h, x, y, f]] of Object.entries(TING)) { const u = ferdig(b, h, f); if (n === 'boye') { dypp(u, 21); skumlinje(u, 2, 16, 20); } n === 'boye' ? legg(n, u, x, y) : begge2(n, u, x, y); }
}
module.exports = { brygge };
if (require.main === module) { // prøveark: node Verktoy/brygge.js <fil>
  const b = {}, { Bilde } = require('./tegn.js'), { ark } = require('./arkles.js'), W = 1000, H = 620, c = new Bilde(W * 2, H); brygge((n, u, fx, fy) => { b[n] = { u, fx, fy }; });
  for (const v of [0, 1]) { const o = v * W, e = v ? '_v' : '', s = (n, x, y) => { const q = b[n + e] || b[n] || ark(n + e) || ark(n); if (!q) throw Error(n); c.legg(q.u, Math.round(o + x - q.fx), Math.round(y - q.fy)); }, L = [], T = (n, x, y, z = y) => L.push([z, n, x, y]);
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const k = 96 + Math.sin(x / 60) * 8; c.p(o + x, y, y < k - 14 ? (v ? '#dfe8f8' : stoy(x >> 2, y >> 1, 2) > 0.8 ? '#3a9850' : '#2f8450') : y < k ? (v ? '#c4d0e8' : '#d8b070') : y < k + 4 ? '#bfe8f0' : mykstoy(x / 14, y / 3, 3) > 0.68 ? '#2a68a4' : mykstoy(x / 40, y / 20, 5) > 0.5 ? '#1f5490' : '#1c4c86'); }
    const D = {}; const r = (x, y, X, Y, t) => { for (let j = y; j <= Y; j++) for (let i = x; i <= X; i++) D[i + ',' + j] = t; }; r(5, 3, 15, 3, 's'); r(9, 4, 10, 10, 'l'); r(6, 11, 13, 12, 's');
    const paa = Object.entries(D).map(([k, t]) => [...k.split(',').map(Number), t]).sort((p, q) => p[1] - q[1]);
    for (const [x, y, t] of paa) s('brygge_' + t + ((t === 's' ? x : y) & 3), x * R + 16, y * R + 16); for (const [x, y, t] of paa) { const X = x * R + 16, Y = y * R + 16; if (!D[x + ',' + (y - 1)] && y > 3) s('brygge_nord', X, Y); if (!D[x - 1 + ',' + y]) s('brygge_vest', X, Y); if (!D[x + 1 + ',' + y]) s('brygge_ost', X, Y); if (!D[x + ',' + (y + 1)]) s(t === 's' ? 'brygge_sor' : 'brygge_sor_l', X, Y); }
    T('brygge_paal', 9 * 32 + 4, 7 * 32 + 20); T('brygge_paal', 11 * 32 - 4, 9 * 32 + 20); T('brygge_lykt', 13 * 32 + 24, 12 * 32 + 26); T('fiskekasse', 7 * 32, 12 * 32 + 10); T('tonne', 5 * 32 + 16, 3 * 32 + 24); T('fiskekasse', 6 * 32 + 20, 3 * 32 + 24); T('garnstativ', 620, 84); T('fiskestativ', 720, 80); T('baatbygg0', 80, 80); T('baatbygg1', 820, 88); T('baatbygg2', 930, 88);
    T('f_ada', 9 * 32 + 30, 6 * 32 + 20); T('f_bo', 10 * 32 + 10, 12 * 32 + 8); T('f_ida', 12 * 32, 3 * 32 + 22); T('f_ida_s', 12 * 32, 12 * 32 + 26); T('boye', 700, 420); T('boye', 560, 560);
    const ro = (f, x, y, m, a) => { T('robaat' + f + '_bak', x, y); if (m) { T(m + '_s', x + 2, y - 4, y + 0.1); } T('robaat' + f + '_frem', x, y, y + 0.2); if (m) T('aare' + a, x + 9, y - 12, y + 0.3); }; ro('', 480, 200); ro('_rod', 470, 250); ro('_bla', 560, 330, 'f_ada', 0); ro('', 620, 500, 'f_bo', 2);
    const opp = (f, x, y, m) => { T('robaat' + f + '_opp_bak', x, y); if (m) T(m + '_s', x, y - 20, y + 0.1); T('robaat' + f + '_opp_frem', x, y, y + 0.2); if (m) { T('aare_opp1', x, y - 31, y + 0.3); } }; opp('', 740, 300); opp('_bla', 820, 330, 'f_bo');
    T('handelsbaat_bak', 180, 290); T('f_ida', 200, 270, 290.1); T('handelsbaat_frem', 180, 290, 290.2); T('handelsbaat_1_bak', 880, 560); T('f_ada', 850, 540, 560.1); T('handelsbaat_1_frem', 880, 560, 560.2); L.sort((p, q) => p[0] - q[0]).forEach(([, n, x, y]) => s(n, x, y)); }
  require('fs').writeFileSync(process.argv[2], c.png());
}
