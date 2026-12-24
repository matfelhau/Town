// Kjør med node Tester/replikker.js
'use strict';
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(__dirname, '..'), les = fil => fs.readFileSync(sti.join(rot, fil), 'utf8');
const kontrakt = les('Dokumenter/Kontrakt.md');
const skrift = new Set([...les('Content/Bilder/ark.txt').matchAll(/^#(\d+)\s/gm)].map(m => Number(m[1])));
const feil = new Set(), sett = new Map(), antall = new Map();
const streng = /"((?:\\.|[^"\\])*)"/g;
function tekst(s) {
    return s.replace(/\\(u[\da-f]{4}|U[\da-f]{8}|x[\da-f]+|[0-7]{1,3}|.)/gi, (_, t) => {
        if (/^[ux]/i.test(t)) return String.fromCodePoint(parseInt(t.slice(1),16));
        if (/^\d/.test(t)) return String.fromCodePoint(parseInt(t,8));
        return /[nrt]/.test(t) ? ' ' : t;
    });
}
const kode = les('Source/Gardsspill/Replikker.h').replace(/\/\/[^\n]*/g,'');
for (const [,figur,del] of kode.matchAll(/\{\s*TEXT\("(\w+)"\)\s*,\s*\{([^}]*)\}/g)) {
    const linjer = [...del.matchAll(streng)].map(m => tekst(m[1]));
    if (antall.has(figur)) feil.add('Dobbelt figur ' + figur);
    antall.set(figur, linjer.length);
    for (const s of linjer) {
        if (!s.trim() || [...s].length > 22) feil.add('Ugyldig lengde ' + figur + ' ' + s);
        if (sett.has(s)) feil.add('Lik replikk ' + figur + ' og ' + sett.get(s) + ' ' + s);
        sett.set(s, figur);
    }
}
const voksne = new Set();
for (const gruppe of ['Kvinner','Menn']) {
    const rad = kontrakt.split(/\r?\n/).find(s => s.startsWith(gruppe + ': '));
    if (!rad) throw Error('Mangler ' + gruppe);
    for (const n of rad.split(': ')[1].replace(/\([^)]*\)/g,'').split(',')) {
        const figur = n.trim();
        voksne.add(figur);
        if (!(antall.get(figur) >= 3)) feil.add('For få replikker for ' + figur);
    }
}

const mangler = new Map();
function sjekk(s, sted) {
    for (const c of s) {
        // Pensel.cpp gir mellomrom egen bredde og erstatter tegn over 255 med spørsmålstegn.
        const n = c.codePointAt(0);
        if (!' \t\r\n'.includes(c) && (n > 255 || !skrift.has(n)) && !mangler.has(c)) mangler.set(c, sted);
    }
}
// Ta også med korte biter uten ord som spilltekst.js utelater.
for (const fil of fs.readdirSync(sti.join(rot,'Source'), {recursive:true})) {
    if (!/\.(cpp|h|inl|hpp)$/.test(fil)) continue;
    const s = les(sti.join('Source',fil));
    for (const m of s.matchAll(/^\s*#\s*include[^\n]*|\/\/[^\n]*|\/\*[\s\S]*?\*\/|'(?:\\.|[^'\\])*'|"((?:\\.|[^"\\])*)"/gm))
        if (m[1] !== undefined) sjekk(tekst(m[1]), fil + ' ' + m[0].slice(0,65));
}
for (const fil of ['whatsnew.txt','folk.txt'])
    for (const linje of les('Content/Bilder/' + fil).split(/\r?\n/)) if (!/^\s*#/.test(linje)) sjekk(linje, fil);
for (const [c, sted] of mangler) feil.add('Mangler ' + c + ' (#' + c.codePointAt(0) + ') i ' + sted);
console.log(voksne.size + ' voksne, ' + sett.size + ' ulike replikker, ' + feil.size + ' avvik');
for (const f of feil) console.error(f);
if (feil.size) process.exitCode = 1;
