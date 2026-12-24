// Tegner bakken for hvert biom: Content/Bilder/bakke_<biom>.png, og bakke_<biom>_v.png om vinteren. 512 x 512 piksler, 16 ruter, og går i ett når de gjentas.
// Kjør: node Verktoy/bakke.js [mappe for oversiktsbilder] [bare disse biomene, med komma mellom]
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib'), { Bilde, F, PI, bland, rampe, tone, stoy, tilfeldig } = require('./kunst.js');
const UT = path.join(__dirname, '..', 'Content', 'Bilder'), N = 512, RUTER = 16, s = N / RUTER;

// støy som biter seg selv i halen: n felter bortover et bilde, og felt n er felt 0 igjen
const rest = (a, n) => ((a % n) + n) % n;
const ring = (x, y, fro, n) => { x *= n / RUTER; y *= n / RUTER; const a = Math.floor(x), b = Math.floor(y), f = t => t * t * (3 - 2 * t), i = f(x - a), j = f(y - b), q = (c, d) => stoy(rest(c, n), rest(d, n), fro); return (q(a, b) * (1 - i) + q(a + 1, b) * i) * (1 - j) + (q(a, b + 1) * (1 - i) + q(a + 1, b + 1) * i) * j; };
const fbm = (x, y, fro, n) => ring(x, y, fro, n) * 0.55 + ring(x, y, fro + 1, n * 2) * 0.3 + ring(x, y, fro + 2, n * 4) * 0.15;
// flekker som mose og kulper: små og jevnt spredt, så øyet ikke finner igjen mønsteret, og vridd, så kantene ikke blir rette
const flekk = (x, y, fro, n) => fbm(x + (fbm(x, y, fro + 21, 7) - 0.5) * 5, y + (fbm(x, y, fro + 24, 7) - 0.5) * 5, fro, n);
// rolige flater: tre toner som nesten er like, -1, 0 eller 1, i store, myke flekker. Alt på land tegnes i ruter på 2 x 2 piksler
const flate = (x, y, fro, n = 5) => { const v = flekk(x, y, fro, n); return v < 0.42 ? -1 : v > 0.56 ? 1 : 0; };
// små tuster, spredt en og en. Gir 1 for lyst strå, -1 for mørk flekk og 0 for ingenting. tett er hvor stor del av feltene på 16 x 16 piksler som har en
const TUST = [[[0, 0], [1, 1], [2, 0]], [[0, 0], [1, 1], [2, 0], [1, 0]], [[0, 0]]], FLEKK = [[0, 0], [0, 1], [1, 1]];
const felt = (i, j, fro) => { const a = i >> 4, b = j >> 4; return [stoy(a, b, fro), ((i >> 1) & 7) - 1 - Math.floor(stoy(a, b, fro + 1) * 5), ((j >> 1) & 7) - 1 - Math.floor(stoy(a, b, fro + 2) * 5), stoy(a, b, fro + 3)]; };
const i_ = (q, x, y) => q.some(([a, b]) => a === x && b === y);
const tust = (i, j, fro, tett = 0.5) => { const [r, x, y, s] = felt(i, j, fro); if (r > tett) return 0; return s < 0.68 ? (i_(TUST[Math.floor(s / 0.68 * 3)], x, y) ? 1 : 0) : i_(FLEKK, x, y) ? -1 : 0; };
// pynt i sjeldne felter: formen er rader med tegn, og fargene slås opp i kart
const pynt = (i, j, fro, tett, former) => { const [r, x, y, s] = felt(i, j, fro); if (r > tett) return null; const [rader, kart] = former[Math.floor(s * former.length)]; return y >= 0 && x >= 0 && rader[y] && kart[rader[y][x]] || null; };
// sprekker mellom steinheller: avstand til nærmeste grense, og hvilken helle vi står på
const helle = (x, y, fro, n) => { x *= n / RUTER; y *= n / RUTER; const a = Math.floor(x), b = Math.floor(y); let d1 = 9, d2 = 9, id = 0; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) { const c = rest(a + i, n), e = rest(b + j, n), d = Math.hypot(a + i + 0.15 + stoy(c, e, fro) * 0.7 - x, b + j + 0.15 + stoy(c, e, fro + 1) * 0.7 - y); if (d < d1) { d2 = d1; d1 = d; id = stoy(c, e, fro + 2); } else if (d < d2) d2 = d; } return [d2 - d1, id]; };

// jevn farge et sted på en rampe, uten prikker
const jevn = (r, L) => { L = Math.max(0, Math.min(1, L)) * 6; const a = Math.min(5, Math.floor(L)); return bland(r[a], r[a + 1], L - a); };
const land = (r, L, trinn, t, k = 1) => jevn(r, L + trinn * 0.035 * k + t * (t > 0 ? 0.13 : 0.1));

// hvert biom har sin egen farge, også i snøen, så man ser forskjell fra langt unna
const SKOG = rampe('#0f2c42', '#17544e', '#2f8450', '#74b84c', '#c0dc62'), ENG = rampe('#6e3c22', '#a4642a', '#d09a38', '#ecc452', '#fbeea0'), FJELL = rampe('#232a4a', '#44506e', '#6f7e94', '#a3b0b6', '#dfe8dc'), MYR = rampe('#140f33', '#2c215c', '#4c3884', '#7c5cac', '#bc98d4');
const SALT = rampe('#8c84ac', '#c0b8d8', '#e4dcec', '#f8f4fa', '#ffffff');
const SINTER = rampe('#94786c', '#c4a48c', '#e4d0b4', '#f4e8d0', '#fffcf0');
const JUNGEL = rampe('#0c2c34', '#144840', '#246c3c', '#50983c', '#a8cc54'), LOVFALL = rampe('#5c3428', '#a05c30', '#d8963c', '#98a03c'), MULD = rampe('#2c2028', '#4c3438', '#74503c', '#a07c50');
const LAUV = rampe('#1c4a3a', '#3c7a3a', '#74a83c', '#b0cc4c', '#ecf094'), SAND = rampe('#94643e', '#c89a5c', '#e8c888', '#f8e4b4', '#fffae4'), TUNDRA = rampe('#2c4c94', '#5c8cdc', '#90b8f0', '#c4e0fa', '#ffffff'), ORKEN = rampe('#8c5440', '#cc8c58', '#ecc088', '#fadcac', '#fff4d8'), SNOORKEN = rampe('#b89498', '#dcc4b8', '#f4e8dc', '#fffaf4', '#ffffff'), LUND = rampe('#2c6450', '#4c9060', '#7cb870', '#b0d880', '#e8f6b0'), ROD = rampe('#6c2428', '#a4442c', '#d06c38', '#eca05c', '#ffd8a0'), SNOROD = rampe('#b06c5c', '#dcac94', '#f4e0d0', '#fff6ec', '#ffffff'), ASKE = rampe('#100c18', '#241c2c', '#40343f', '#645464', '#94849c'), SNOASKE = rampe('#4c4860', '#7c788c', '#a8a4b4', '#ccc8d4', '#ecebf0'), GLO = rampe('#a82c14', '#ec6020', '#ffa838', '#ffe480'), DYP = rampe('#0a1c34', '#103844', '#1c5450', '#388468', '#7cc894'), SNOKJEMPE = rampe('#2c4c70', '#5c8ca4', '#94c0c8', '#c8e4e0', '#f4fffa'),
  SNOROSA = rampe('#a87ca8', '#d8b0cc', '#f4dce8', '#fff4f6', '#ffffff'), LAVGRONN = rampe('#3c6484', '#6c9cb0', '#9cc4c4', '#d4ecd8');
const MOSE = rampe('#1c3440', '#2c5450', '#4a7c58', '#86a868'), SNO = rampe('#5a78b4', '#8fb0d8', '#c4daee', '#eaf4fa', '#ffffff'), SNOENG = rampe('#6c84b8', '#a4bcdc', '#dce6ee', '#f8f8f2', '#ffffff'), SNOMYR = rampe('#5c58a4', '#9890d0', '#cec4ea', '#ece8fa', '#ffffff'), IS = rampe('#1b3a6c', '#3a6c9c', '#7db0cc', '#c2e2ec', '#f4fcfc'), KULP = rampe('#10243c', '#1a4654', '#33707a', '#7fb4a8');
const STEINR = [[' aa', 'bbb'], { a: '#f0b078', b: '#8c3828' }], LYSSOPP = [['aa', 'b '], { a: '#7cf0dc', b: '#d8e8d8' }], KRONBLAD = [['a b', '  a'], { a: '#ffc4d4', b: '#f090b0' }], BLOM = [[' a ', 'aba', ' a '], { a: '#fff8ea', b: '#f2bd38' }], BLOMR = [[' a ', 'aba', ' a '], { a: '#f58cb4', b: '#fff3a6' }], BLAD = f => [['ab', 'b '], f], SKJELL = [[' a ', 'aba', ' b '], { a: '#f0a4a8', b: '#c46c84' }], LYNG = [['a a', 'bab', ' b '], { a: '#d86c98', b: '#7c5c94' }], LAV = [[' a ', 'aab'], { a: '#e8e4a0', b: '#8cb0a4' }], STEIN = [['aa ', 'bbb'], { a: '#c8ccc8', b: '#8c94a4' }];

// Hvert biom gir en farge for piksel i, j, der x og y er i ruter. v er vinter: samme flater, så bakken ikke hopper når snøen kommer
const BIOM = {
  skog: (i, j, x, y, v) => { const q = flate(x, y, 30), t = tust(i, j, 2); if (!v) return land(SKOG, 0.46, q, t);
    return t < 0 ? jevn(MOSE, 0.62) : land(SNO, 0.62, q, t * 0.6); }, // litt mose stikker opp
  eng: (i, j, x, y, v) => { const q = flate(x, y, 50), t = tust(i, j, 53, 0.62); if (v) return t > 0 ? '#d8b070' : land(SNOENG, 0.62, q, t * 0.5); // visne strå gjennom snøen
    return pynt(i, j, 57, 0.05, [BLOM, BLOMR]) || land(ENG, 0.5, q, t, 1.1); },
  fjell: (i, j, x, y, v) => { const wx = x + fbm(x, y, 61, 8) * 1.6, wy = y + fbm(x, y, 64, 8) * 1.6, [d, id] = helle(wx, wy, 67, 5), q = flate(x, y, 80), t = tust(i, j, 86, 0.3), mose = flekk(x, y, 84, 7), spr = d < 0.05 && ring(x, y, 88, 9) > 0.38, L = 0.47 + (id - 0.5) * 0.09; // hellene er brede, og sprekkene brytes av
    if (!v) return mose > 0.67 ? land(MOSE, 0.55, 0, t) : land(FJELL, L - (spr ? 0.13 : 0), q, t * 0.7, 0.7);
    const bar = flekk(x, y, 87, 6); return bar > 0.7 ? jevn(FJELL, 0.74 - (spr ? 0.1 : 0)) : bar > 0.68 ? jevn(SNO, 0.42) : land(SNO, 0.64 + (id - 0.5) * 0.12 - (spr ? 0.18 : 0), q, t * 0.5, 0.8); }, // vinden har blåst steinen bar
  myr: (i, j, x, y, v) => { const q = flate(x, y, 100), t = tust(i, j, 109), dyp = fbm(x + (ring(x, y, 104, 9) - 0.5) * 1.2, y, 104, 5) - 0.72;
    if (dyp > 0) { const st = stoy(i >> 5, j >> 2, 111) > 0.93 && (j & 3) < 2; return v ? jevn(IS, st ? 0.8 : 0.64) : jevn(KULP, st ? 0.62 : dyp < 0.012 ? 0.42 : 0.3); }
    if (dyp > -0.018) return v ? jevn(SNOMYR, 0.4) : jevn(MYR, 0.2); // våt kant
    if (!v) return land(MYR, 0.46, q, t, 1.2); return t < 0 ? jevn(MYR, 0.66) : land(SNOMYR, 0.6, q, t * 0.6); },
  lauvskog: (i, j, x, y, v) => { const q = flate(x, y, 140), t = tust(i, j, 143); const blad = pynt(i, j, 147, v ? 0.07 : 0.16, [BLAD({ a: '#f0a03c', b: '#c8642c' }), BLAD({ a: '#f8d058', b: '#d8982c' }), BLAD({ a: '#d85838', b: '#983040' })]); return blad || (v ? land(SNO, 0.7, q, t * 0.6) : land(LAUV, 0.42, q, t)); },
  kyst: (i, j, x, y, v) => { const q = flate(x, y, 160), t = tust(i, j, 163, 0.34), p = pynt(i, j, 167, 0.045, [SKJELL, STEIN]), rif = Math.sin((y * 0.9 + fbm(x, y, 170, 4) * 2.4) * PI) > 0.985 && ring(x, y, 173, 7) > 0.52; // vinden lager riller i sanden
    if (p) return p; if (!v) return land(SAND, 0.52 + (rif ? -0.07 : 0), q, t * 0.8); const m = flekk(x, y, 176, 6); return m > 0.62 ? land(SAND, 0.62, q, t * 0.6) : m > 0.6 ? jevn(SAND, 0.8) : land(SNOENG, 0.62, q, t * 0.4); },
  // snøvidden: isblå hele året, så den aldri ligner vanlig vinter. Om sommeren stikker lyng og lav opp, om vinteren ligger blankis og fokksnø
  tundra: (i, j, x, y, v) => { const q = flate(x, y, 180), t = tust(i, j, 183, 0.42), is = flekk(x, y, 187, 6), dr = Math.sin((x * 0.25 + y * 0.875 + fbm(x, y, 195, 4) * 2) * PI) > 0.97 && ring(x, y, 198, 8) > 0.5;
    if (v) return is > 0.67 ? jevn(IS, stoy(i >> 5, j >> 2, 199) > 0.94 && (j & 3) < 2 ? 0.7 : 0.48) : is > 0.655 ? jevn(TUNDRA, 0.9) : land(TUNDRA, 0.5 + (dr ? 0.18 : 0), q, t * 0.5, 1.2);
    return pynt(i, j, 203, 0.1, [LAV, LYNG, LYNG]) || (is > 0.68 ? land(LAVGRONN, 0.56, 0, t) : is > 0.665 ? jevn(TUNDRA, 0.52) : land(TUNDRA, 0.68, q, t * 0.8, 1.2)); },
  // blomsterlunden: lys, frisk eng med rosa kronblader. Snøen har et rosa skjær
  blomst: (i, j, x, y, v) => { const q = flate(x, y, 210), t = tust(i, j, 213, 0.55); return pynt(i, j, 217, v ? 0.14 : 0.34, [KRONBLAD, KRONBLAD, v ? KRONBLAD : BLOMR, KRONBLAD]) || (v ? land(SNOROSA, 0.6, q, t * 0.6) : land(LUND, 0.44, q, t)); },
  // den røde kløften: oransje sand og mørk, sprukken leire. Om vinteren et tynt lag rim med rød sand under
  kloft: (i, j, x, y, v) => { const q = flate(x, y, 230), t = tust(i, j, 233, 0.32), m = flekk(x, y, 237, 6), leire = m > 0.655, [d] = leire ? helle(x, y, 240, 16) : [1], L = leire ? (d < 0.1 ? 0.24 : 0.34) : 0.5; if (!v) return pynt(i, j, 243, leire ? 0 : 0.04, [STEINR]) || land(ROD, L, leire ? 0 : q, leire ? 0 : t, 1.2);
    return leire ? land(ROD, L + 0.16, 0, 0) : m > 0.64 ? jevn(ROD, 0.72) : t < 0 ? jevn(ROD, 0.6) : land(SNOROD, 0.6, q, t * 0.5, 1.2); },
  // askelandet: svart aske med glør i noen få sprekker. Snøen er grå av aske, og smelter der bakken er varm
  aske: (i, j, x, y, v) => { const q = flate(x, y, 250), t = tust(i, j, 253, 0.4), wx = x + fbm(x, y, 256, 8) * 1.4, wy = y + fbm(x, y, 259, 8) * 1.4, [d] = helle(wx, wy, 262, 5), varm = flekk(x, y, 266, 5), glo = d < 0.026 && varm > 0.6, rand = d < 0.08 && varm > 0.57; // tynne og matte, for man kan gå her.
    if (glo) return jevn(GLO, 0.2); if (rand) return jevn(ASKE, 0.2); const sprekk = d < 0.045 && varm > 0.4;
    if (!v) return land(ASKE, 0.44 - (sprekk ? 0.13 : 0), q, t, 1.2); return varm > 0.6 ? land(ASKE, 0.5, 0, t) : varm > 0.585 ? jevn(SNOASKE, 0.3) : land(SNOASKE, 0.56 - (sprekk ? 0.14 : 0), q, t * 0.6); },
  // kjempeskogen: mørk, blågrønn skogbunn der små sopper lyser, også gjennom snøen
  kjempe: (i, j, x, y, v) => { const q = flate(x, y, 270), t = tust(i, j, 273, 0.55); return pynt(i, j, 277, 0.05, [LYSSOPP]) || (v ? land(SNOKJEMPE, 0.56, q, t * 0.6) : land(DYP, 0.42, q, t, 1.2)); },
  // ørkenen: lys, varm sand i lave dyner. Solsiden er lys, og bak kammen ligger en smal skygge. Kammene bryter av og begynner igjen, og imellom ligger fine riller etter vinden
  orken: (i, j, x, y, v) => { const h = y * 0.25 + (fbm(x, y, 300, 3) - 0.5) * 1.35, p = h - Math.floor(h), sterk = Math.max(0, Math.min(1, (flekk(x, y, 304, 4) - 0.3) * 6)), t = tust(i, j, 307, 0.16), r = Math.sin((y * 2 + fbm(x, y, 310, 5) * 5) * PI) > 0.93 && ring(x, y, 313, 9) > 0.56, R = v ? SNOORKEN : ORKEN;
    const dyne = p < 0.05 ? -0.24 : p < 0.13 ? -0.15 : p < 0.25 ? -0.07 : p > 0.93 ? 0.16 : p > 0.78 ? 0.08 : 0; return pynt(i, j, 316, 0.03, [STEINR]) || jevn(R, 0.55 + dyne * sterk + (r && p > 0.3 && p < 0.8 ? -0.06 : 0) + (t > 0 ? 0.08 : t * 0.07) + flate(x, y, 319) * 0.014); },
  // regnskogen: mørk, saftig grønn bunn med vått løv og bare jordflekker. Det er varmt der, så snøen blir bare liggende i flekker
  regnskog: (i, j, x, y, v) => { const q = flate(x, y, 330), t = tust(i, j, 333, 0.62), jord = flekk(x, y, 340, 6), korn = stoy(i >> 1, j >> 1, 349), mose = flekk(x, y, 355, 9); if (v) { const m = flekk(x, y, 344, 5); if (m > 0.53) return land(SNOKJEMPE, 0.62, q, t * 0.6); if (m > 0.515) return jevn(SNOKJEMPE, 0.4); }
    return pynt(i, j, 337, 0.2, [BLAD({ a: '#b87838', b: '#7c4c34' }), BLAD({ a: '#d8a040', b: '#946028' }), BLAD({ a: '#94b440', b: '#4c7c34' })]) || (jord + (korn - 0.5) * 0.1 > 0.7 ? jevn(korn > 0.86 ? LOVFALL : MULD, korn > 0.86 ? 0.2 + stoy(i >> 1, j >> 2, 351) * 0.7 : 0.34 + stoy(i >> 2, j >> 1, 353) * 0.2) : land(JUNGEL, 0.42 + (mose > 0.6 ? 0.07 : mose < 0.36 ? -0.05 : 0), q, t, 1.3)); }, // bar jord går over i det grønne korn for korn, og er full av løv
  // kildelandet: lys kalk i tynne lag, som krusninger. Bakken er varm, så snøen smelter. Øyene av gress legger FBakke oppå
  kilder: (i, j, x, y, v) => { const m = fbm(x, y, 360, 9), lag = (fbm(x, y, 374, 4) * 11) % 1, korn = stoy(i >> 1, j >> 1, 378); return jevn(SINTER, 0.6 + (m - 0.5) * 0.16 + flate(x, y, 380) * 0.03 + (lag < 0.09 ? -0.12 : lag < 0.17 ? 0.08 : 0) + (korn > 0.985 ? -0.16 : korn < 0.012 ? 0.12 : 0)); },
  // saltsletta: hvite skorper med lyse kanter der saltet har skutt opp. De rosa flekkene legger FBakke oppå
  salt: (i, j, x, y, v) => { const wx = x + (fbm(x, y, 390, 8) - 0.5) * 1.3, wy = y + (fbm(x, y, 393, 8) - 0.5) * 1.3, [d, id] = helle(wx, wy, 396, 8), m = fbm(x, y, 399, 11), korn = stoy(i >> 1, j >> 1, 402); if (d < 0.05) return '#ffffff';
    if (d < 0.1) return jevn(SALT, 0.44); return jevn(SALT, 0.62 + (id - 0.5) * 0.15 + (m - 0.5) * 0.24 + (v ? 0.1 : 0) + (d < 0.18 ? 0.05 : 0) + (korn > 0.97 ? 0.2 : 0)); },
  // åpent vann også om vinteren: ingen kan gå på det, og det skal synes. Isflakene legger FBakke oppå
  vann: (i, j, x, y, v) => { const st = Math.sin((y * 1.25 + fbm(x, y, 121, 8) * 5) * PI), f = flekk(x, y, 125, 5) - 0.5, L = 0.32 + f * 0.3 + (st > 0.86 ? 0.2 : st > 0.5 ? 0.06 : 0); return tone(F.vann, v ? L - 0.1 : L, i, j, 0.2); },
};

const sett = (u, i, j, c) => { const k = (j * u.b + i) * 4; u.d[k] = parseInt(c.slice(1, 3), 16); u.d[k + 1] = parseInt(c.slice(3, 5), 16); u.d[k + 2] = parseInt(c.slice(5, 7), 16); u.d[k + 3] = 255; };
const VALGT = process.argv[3] ? process.argv[3].split(',') : Object.keys(BIOM), FLIS = {}; for (const [n, f] of Object.entries(BIOM).filter(([n]) => VALGT.includes(n))) for (const v of [0, 1]) { const u = new Bilde(N, N), navn = n + (v ? '_v' : ''); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) sett(u, i, j, n === 'vann' ? f(i, j, i / s, j / s, v) : f(i, j, (i & ~1) / s, (j & ~1) / s, v)); FLIS[navn] = u; fs.writeFileSync(path.join(UT, `bakke_${navn}.png`), u.png()); }
console.log(Object.keys(FLIS).length, 'bakkebilder');

// tåken over det ukjente: skumring over tretopper man bare så vidt aner. Går i ett som bakken, og er tett, så spillet styrer selv hvor gjennomsiktig den er
{ const u = new Bilde(N, N), n = N / 2, dim = new Float32Array(n * n), TAAKE = rampe('#1e2c50', '#33466e', '#546a92', '#8094b4'), rnd = tilfeldig(77), q = Array.from({ length: 150 }, () => [rnd() * n, rnd() * n, 13 + rnd() * 9, rnd() < 0.45]).sort((a, b) => a[1] - b[1]);
  // hver topp ligger foran dem bak: lys øverst, og den forsvinner i dis nedover
  for (const [cx, cy, r, gran] of q) for (let y = -r; y < r * 1.5; y++) for (let x = -r; x <= r; x++) { const Y = y + r, b = gran ? Y * 0.42 + Math.sin(Y * 1.1) * 1.4 : r * Math.sqrt(Math.max(0, 1 - (y < 0 ? (y / r) ** 2 : 0))) * (0.9 + 0.1 * Math.sin(x * 0.9 + cx)); if (Math.abs(x) > Math.min(b, r)) continue;
    const k = rest(Math.floor(cy + y), n) * n + rest(Math.floor(cx + x), n), tett = Math.max(0, 1 - Y / (r * 2.5)), L = 0.3 - (Y / (r * 2.5)) * 0.3 - x / r * 0.05; dim[k] += (L - dim[k]) * Math.min(1, tett * 1.6); }
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const x = (i & ~1) / s, y = (j & ~1) / s, sky = flekk(x, y, 220, 4), L = 0.3 + dim[(j >> 1) * n + (i >> 1)] * 0.5 * (1.25 - sky) + (sky - 0.5) * 0.5; sett(u, i, j, jevn(TAAKE, Math.round(L * 28) / 28)); }
  fs.writeFileSync(path.join(UT, 'taake.png'), u.png()); FLIS.taake = u; }

// oversikt: hvert biom gjentatt 3 x 3 med trærne på (halv størrelse), nærbilder av de nye, og et kart med overganger. Trærne hentes fra ark.png, så kjør skog.js først
if (process.argv[2]) { const mappe = process.argv[2], navn = VALGT, M = 8, H = N / 2; fs.mkdirSync(mappe, { recursive: true });
  const les = f => { const d = fs.readFileSync(f), b = d.readUInt32BE(16), h = d.readUInt32BE(20), z = []; for (let i = 8; i < d.length;) { const n = d.readUInt32BE(i); if (d.toString('latin1', i + 4, i + 8) === 'IDAT') z.push(d.subarray(i + 8, i + 8 + n)); i += n + 12; } const r = zlib.inflateSync(Buffer.concat(z)), l = b * 4, u = new Bilde(b, h); if (d[25] !== 6) throw Error(f + ' mangler gjennomsiktighet');
    for (let y = 0; y < h; y++) { const t = r[y * (l + 1)]; for (let x = 0; x < l; x++) { const k = y * l + x, a = x >= 4 ? u.d[k - 4] : 0, o = y ? u.d[k - l] : 0, e = x >= 4 && y ? u.d[k - l - 4] : 0, p = a + o - e, A = Math.abs(p - a), O = Math.abs(p - o), C = Math.abs(p - e); u.d[k] = r[y * (l + 1) + 1 + x] + [0, a, o, (a + o) >> 1, A <= O && A <= C ? a : O <= C ? o : e][t]; } } return u; };
  const ARK = les(path.join(UT, 'ark.png')), FIG = Object.fromEntries(fs.readFileSync(path.join(UT, 'ark.txt'), 'utf8').trim().split('\n').map(r => { const [n, ...t] = r.split(' '); return [n, t.map(Number)]; }));
  // n er navnet, x og y er føttene, l er hvor lyst laget er
  const fig = (u, n, x, y, l = 1, a = 1) => { const [X, Y, b, h, fx, fy] = FIG[n] || (() => { throw Error('mangler ' + n); })(); x = Math.round(x - fx); y = Math.round(y - fy); for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { const q = ((Y + j) * ARK.b + X + i) * 4, al = ARK.d[q + 3] / 255 * a, U = x + i, V = y + j; if (!al || U < 0 || V < 0 || U >= u.b || V >= u.h) continue; const k = (V * u.b + U) * 4; for (let e = 0; e < 3; e++) u.d[k + e] = Math.min(255, ARK.d[q + e] * l * al + u.d[k + e] * (1 - al)); } };
  // samme oppbygning som TegnTre i Tegning.cpp
  const tre = (u, n, x, y, v) => { const f = m => m + v; fig(u, 'skygge', x + 8, y, 1, 0.4); if (/gran$/.test(n)) { fig(u, f('stamme'), x, y); [-52, -68, -84, -99].forEach((d, i) => fig(u, f(n + i), x, y + d, 0.74 + i * 0.1)); return; } if (FIG[n]) return fig(u, f(n), x, y);
    fig(u, f(n === 'gull' || n === 'lind' || n === 'kirse' ? 'bjork' : 'stamme'), x, y); [[1, -21, -56, 0.66], [1, 21, -58, 0.62], [0, 0, -80, 0.78], [2, -15, -50, 0.86], [2, 17, -52, 0.82], [0, -2, -66, 0.94], [2, -7, -88, 1]].forEach(([i, a, b, l]) => fig(u, f(n + i), x + a, y + b, l)); };
  const VOKSER = { salt: [['saltstein0', 'saltstein1', 'saltstein2'], ['urt0', 'salthaug', 'urt1']], kilder: [['bleiktre0', 'bleiktre1'], ['okergress', 'svovel', 'torrgress', 'okergress', 'gress2']], regnskog: [['jungel0', 'banan0', 'jungel1', 'banan1'], ['monstera', 'bregne0', 'helikonia', 'gress2', 'bregne1']], orken: [['saguaro0', 'saguaro1', 'sandstein0', 'sandstein4'], ['sandgress0', 'opuntia', 'agave', 'orkenbusk', 'tonnekaktus', 'sandgress1']], skog: [['eik', 'gran', 'eik'], ['gress0', 'gress1', 'bregne0', 'sopp0']], eng: [['gull'], ['gress1', 'gress2', 'blom0', 'blom1']], fjell: [['gran', 'berg0', 'berg1', 'berg2'], ['gress0', 'bregne1']], myr: [['lilla'], ['siv', 'sopp0', 'bregne0']], lauvskog: [['bok', 'lonn', 'lind', 'bok', 'hassel'], ['lovhaug', 'hvitveis', 'kantarell', 'gress2']], kyst: [['furu0', 'furu1', 'tindved', 'nype'], ['strandgress0', 'strandgress1', 'skjell', 'drivved', 'krabbe', 'strandgress0']], blomst: [['rosa', 'kirse', 'rosa', 'rosa', 'gull', 'rosenbusk'], ['tulipan0', 'tulipan1', 'tulipan2', 'klokker', 'bladhaug', 'gress1']], kloft: [['mesa0', 'mesa1', 'mesa2', 'kaktus0', 'kaktus1', 'tornbusk'], ['kaktus2', 'torrgress', 'rullebusk', 'leirstein', 'torrgress']], aske: [['dodtre0', 'dodtre1', 'vulkan0', 'vulkan1', 'dodtre0'], ['askegress', 'glostein', 'askegress', 'forkullet']], kjempe: [['kjempetre0', 'gran', 'eik', 'storsopp0', 'gran', 'eik', 'storsopp1', 'kjempetre1', 'eik', 'gran'], ['bregne0', 'bregne1', 'lyssopp', 'sopp0', 'bregne0', 'gress1']], tundra: [['snogran', 'is0', 'fjellbjork0', 'is1', 'fjellbjork1', 'snogran'], ['vier', 'myrull', 'lyng', 'lyng']], vann: [[], []] };
  const land = (n, v, b, h, tett) => { const u = new Bilde(b, h), t = FLIS[n + v].d, r = tilfeldig(n.length * 7 + b), q = [], [T, S] = VOKSER[n]; for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { const a = ((j % N) * N + i % N) * 4, k = (j * b + i) * 4; for (let e = 0; e < 4; e++) u.d[k + e] = t[a + e]; }
    for (let y = 0; y < h + 60; y += 32) for (let x = 0; x < b; x += 32) { const a = r(), c = r(), X = x + r() * 24, Y = y + r() * 24, midt = Math.hypot((X - b / 2) / b, (Y - h / 2 - 20) / h); if (T.length && a < tett * Math.max(0, midt * 3.4 - 0.75)) q.push([Y, X, T[Math.floor(c * T.length)], 1]); else if (S.length && a > 0.86) q.push([Y, X, S[Math.floor(c * S.length)], 0]); }
    q.sort((a, c) => a[0] - c[0]).forEach(([y, x, m, stor]) => stor ? tre(u, m, x, y, v) : fig(u, m + v, x, y)); return u; };
  // 3 x 3: to biomer per rad, sommer og vinter ved siden av hverandre
  const o = new Bilde(4 * (3 * H + M) - M, Math.ceil(navn.length / 2) * (3 * H + M) - M); o.d.fill(255);
  navn.forEach((n, a) => ['', '_v'].forEach((v, c) => { const L = land(n, v, 3 * N, 3 * N, 0.4), t = L.d, B = L.b, x0 = ((a % 2) * 2 + c) * (3 * H + M), y0 = (a >> 1) * (3 * H + M); for (let j = 0; j < 3 * H; j++) for (let i = 0; i < 3 * H; i++) for (let e = 0; e < 3; e++) { const q = (j * 2 * B + i * 2) * 4 + e; o.d[((y0 + j) * o.b + x0 + i) * 4 + e] = (t[q] + t[q + 4] + t[q + B * 4] + t[q + B * 4 + 4]) >> 2; } }));
  fs.writeFileSync(path.join(mappe, 'bakke-3x3.png'), o.png());
  const ny = VALGT.filter(n => n !== 'vann' && Object.keys(BIOM).indexOf(n) > 3), nb = new Bilde(ny.length * (640 + M) - M, 2 * (480 + M) - M); nb.d.fill(255); ny.forEach((n, a) => ['', '_v'].forEach((v, c) => nb.legg(land(n, v, 640, 480, 0.75), a * (640 + M), c * (480 + M)))); fs.writeFileSync(path.join(mappe, 'nye-biomer.png'), nb.png());
  if (process.argv[3]) process.exit(0);
  // tåken letter: tett til høyre, og mykere mot det kjente landet
  const tk = land('skog', '', 960, 480, 0.75); for (let j = 0; j < 480; j++) for (let i = 0; i < 960; i++) { const x = i / s, y = j / s, a = Math.max(0, Math.min(1, (x - 15 + (fbm(x, y, 231, 5) - 0.5) * 9) / 7)), k = (j * 960 + i) * 4, q = ((j % N) * N + i % N) * 4, w = a * a * (3 - 2 * a); for (let e = 0; e < 3; e++) tk.d[k + e] = tk.d[k + e] * (1 - w) + FLIS.taake.d[q + e] * w; } fs.writeFileSync(path.join(mappe, 'taake.png'), tk.png());
  // overgangen: grensen bølger, og de siste pikslene drysses. En elv med strand renner gjennom
  const b = 40 * s, h = 24 * s, k = new Bilde(b, h * 2 + M); k.d.fill(255);
  for (const v of [0, 1]) for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) { const x = i / s, y = j / s, bol = (fbm(x, y, 201, 6) - 0.5) * 5 + (fbm(x, y, 205, 24) - 0.5) * 1.6, dr = (stoy(i >> 1, j >> 1, 209) - 0.5) * 0.7, e = Math.abs(x - 20 - Math.sin(y / 5) * 2 - (fbm(x, y, 211, 16) - 0.5) * 0.8), v_ = v ? '_v' : '';
    const n = x < 20 + Math.sin(y / 5) * 2 ? (y + bol * 0.8 + dr < 12 ? 'skog' : 'myr') : y - bol * 0.8 + dr < 12 ? 'fjell' : 'eng', J = v * (h + M) + j;
    if (e >= 2 && e < 2.35) { sett(k, i, J, v ? tone(SNO, 0.4, i, j) : tone(F.sti, 0.6 - (e - 2) * 0.7 + (stoy(i >> 1, j >> 1) - 0.5) * 0.24, i, j)); continue; } if (e > 1.94 && e < 2) { sett(k, i, J, v ? IS[5] : '#5fb3c4'); continue; }
    const t = FLIS[(e < 2 ? 'vann' : n) + v_].d, q = ((j % N) * N + i % N) * 4, w = (J * k.b + i) * 4; for (let c = 0; c < 3; c++) k.d[w + c] = t[q + c]; }
  fs.writeFileSync(path.join(mappe, 'bakke-overganger.png'), k.png()); }
