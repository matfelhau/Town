// Løvtrærne gjennom året, og soveplassene rundt bålet. Klasene har samme blader, mål og fotpunkt som originalen, bare med andre farger
// _vaar, _sommer og _host etter navnet. Mangler en av dem, gjelder det vanlige bildet: gull, lonn og fjellbjork er tegnet i høstfarger, og eik, bok og lind i sommerfarger
// Blomsterlunden er rosa både vår og sommer. Gran, furu, kaktus og de andre er like hele året, og _v er vinteren som før
// sove_matte ligger under den som sover, og sove_teppe oppå. Teppet er lyst, så spillet kan gi hver sin farge med Tone. Hodet er til venstre, og fotpunktet er midt på
// Figuren _b dreies 84 grader med hodet på puta: føttene 34 px til høyre for fotpunktet og 5 px over (barn 18 px til høyre)
'use strict';
const { P, K, F, rampe, mykstoy, ny, form } = require('./kunst.js'), { fjellbjork } = require('./biomtraer.js');
const KANT = '#0a0a1e', LYS = rampe('#74748a', '#a8a8b8', '#dcdce2', '#ffffff');
const FARGE = {
  spirende: rampe('#123a34', '#2f7440', '#74b83c', '#c8e45c', '#fafcb4'), lys: rampe('#1c4030', '#4c8a34', '#9ccc44', '#e0ee74', '#fdfcc8'), hvit: rampe('#4c5a5c', '#8cac7c', '#d8e4b8', '#fbf8e4', '#ffffff'), rosa: rampe('#54285a', '#ac5488', '#ee98b4', '#ffd4da', '#fff8f4'), rodgronn: rampe('#3a2a2c', '#7c6034', '#bcb044', '#e8dc70', '#fcf8bc'),
  sommer: rampe('#10302c', '#2c6234', '#68a03c', '#bcd050', '#f4f4a0'), myrgronn: rampe('#10243c', '#1c5054', '#3c8c68', '#8ccc80', '#dcf4b0'), lonn: rampe('#142f28', '#34682c', '#74a434', '#c4d450', '#f8f4a4'), fjell: rampe('#1a3a34', '#44784c', '#8cb45c', '#d0dc84', '#f6f4bc'),
  brun: rampe('#2a1828', '#744028', '#bc7c2c', '#ecc04c', '#fcf0a4'), kobber: rampe('#331428', '#843428', '#cc6828', '#f4ac48', '#ffe8a4'), rod: rampe('#30102c', '#882038', '#cc4038', '#f48c54', '#ffd8a0'), gul: rampe('#3c2428', '#a06428', '#e4ac30', '#fcdc58', '#fff8b8'), vinrod: rampe('#38123c', '#8c2850', '#d0506c', '#f4a090', '#ffe0c8'), fersken: rampe('#5c3048', '#b8686c', '#eca080', '#fcd0a0', '#fff0d0'),
};
// [navn, frø som i skog.js og biomtraer.js, vår, sommer, høst]
const BIOM = k => i => i * 17 + k * 29 + 101, SKOG = n => i => i * 17 + n * 5 + 3;
const TRE = [['eik', SKOG(3), 'spirende', 0, 'brun'], ['gull', SKOG(4), 'hvit', 'sommer', 0], ['lilla', SKOG(5), 'rosa', 'myrgronn', 'rod'], ['bok', BIOM(0), 'lys', 0, 'kobber'], ['lonn', BIOM(1), 'rodgronn', 'lonn', 0], ['lind', BIOM(2), 'lys', 0, 'gul'], ['rosa', BIOM(3), 0, 0, 'vinrod'], ['kirse', BIOM(4), 0, 0, 'fersken']];

const matte = u => { form(u, P([[4, 7], [92, 5], [94, 31], [6, 34]]), F.puss, { rund: 3, lys: -0.1, tekst: (x, y) => ((x >> 2) + (y >> 1)) % 2 ? -0.12 : 0.02 }); for (let y = 7; y < 33; y += 3) { u.flate(2, y, 3, 1, F.puss[4]); u.flate(93, y - 1, 3, 1, F.puss[4]); } for (const x of [12, 86]) u.strek([[x, 7], [x + 1, 32]], F.kobber[3]);
  form(u, K([[8, 11], [16, 7], [29, 8], [32, 19], [29, 31], [15, 33], [7, 28], [10, 19]]), F.hvit, { rund: 7, lys: 0.02, tekst: (x, y) => (mykstoy(x / 5, y / 4, 3) - 0.5) * 0.16 }); u.strek([[14, 14], [18, 19], [14, 26]], F.hvit[3]); };
const teppe = u => { form(u, K([[4, 5], [16, 2], [34, 5], [52, 3], [57, 9], [56, 24], [58, 33], [38, 34], [20, 32], [5, 34], [2, 20]]), LYS, { rund: 7, lys: -0.06, tekst: (x, y) => (mykstoy(x / 7, y / 6, 5) - 0.5) * 0.34 + (x % 14 < 2 ? 0.16 : 0) + (y % 12 < 2 ? 0.1 : 0) }); form(u, K([[3, 5], [10, 3], [12, 18], [11, 34], [4, 34], [2, 20]]), LYS, { rund: 4, lys: 0.12 }); };
function aarstider(legg, klase) {
  for (const [n, fro, ...farge] of TRE) farge.forEach((f, a) => { if (f) for (let i = 0; i < 3; i++) { const u = klase(FARGE[f], 46 - i * 5, 36 - i * 3, fro(i)); legg(n + i + ['_vaar', '_sommer', '_host'][a], u, u.b / 2, u.h / 2); } });
  for (const i of [0, 1]) for (const [e, f] of [['_vaar', 'lys'], ['_sommer', 'fjell']]) legg('fjellbjork' + i + e, fjellbjork(klase, i, 0, FARGE[f]), i ? 38 : 34, 79);
  const ferdig = (b, h, f) => ny(b, h, u => { f(u); u.kontur(KANT); }); legg('sove_matte', ferdig(98, 38, matte), 49, 26); legg('sove_teppe', ferdig(62, 38, teppe), 13, 27);
}
module.exports = { aarstider };
