// Kjør med node Tester/bildenavn.js. # i arket er skrift, som Pensel leser for seg.
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(__dirname, '..'), kilde = sti.join(rot, 'Source');
const les = fil => fs.readFileSync(fil, 'utf8');
const ark = new Set(les(sti.join(rot, 'Content/Bilder/ark.txt')).split(/\r?\n/)
    .map(l => l.trim().split(/\s+/)).filter(d => d.length === 7 && !d[0].startsWith('#')).map(d => d[0]));
const brukt = new Map();
function krev(navn, sted) {
    if (!brukt.has(navn)) brukt.set(navn, sted);
}
const kode = new Map();
for (const fil of fs.readdirSync(kilde, {recursive: true})) {
    if (!/\.(cpp|h|hpp|inl)$/.test(fil)) continue;
    const tekst = les(sti.join(kilde, fil)).replace(/\/\/[^\n]*|\/\*[\s\S]*?\*\//g, s => s.replace(/[^\n]/g, ' '));
    kode.set(fil, tekst);
}
const hent = fil => kode.get(sti.join('Gardsspill', fil));
const verden = ['Verden.cpp', 'Trebilde.cpp', 'Tingbilde.cpp', 'Folkebilde.cpp'].map(hent).join('\n'), familie = hent('Kjerne/Familie.cpp');

// Delene i Trebilde.cpp er nummerert fra null, hele trær har allerede ferdige navn.
const deler = new Map();
for (const [, navn, form] of verden.matchAll(/TEXT\("(\w+)"\),\s*EForm::(Gran|Lauv)/g)) {
    const antall = verden.match(new RegExp('S.Form == EForm::' + form + '\\s*\\?\\s*(\\d+)'))[1];
    deler.set(navn, Number(antall));
}
if (!deler.size) throw Error('Fant ingen tredeler i Trebilde.cpp');

// I skjermkoden har også tabeller, partikler og ikoner bildenavn med små bokstaver.
// Hjerte tegnes for hånd. De øvrige unntakene er ord, figurvalg og testnøkler.
const skjerm = /^(Verden|Flate|Folkeflate|Byggflate|Haandverkflate|Tegnehjelp|Spill|Pensel|Utvikler|Tegning|Oversikt|Natur|Husbilde|Husvalg|Dagligbilde|Krigsbilde|Trebilde|Tingbilde|Folkebilde|Hendelsesflate)\.(cpp|h)$/;
const unntak = new Set('day days night nights hjerte ida ada ned bo barn z alle x skogen test_ dev selftest normal build yes bug_report time_ someone everyone spring summer autumn winter c tool tools coal materials'.split(' '));
for (const [fil, tekst] of kode) {
    for (const [i, linje] of tekst.split('\n').entries()) {
        const sted = fil + ':' + (i + 1);
        for (const [, navn] of linje.matchAll(/(?:Figur|Finn)\s*\(\s*TEXT\("([^"]+)"\)(?!\s*\+)/g)) krev(navn, sted);
        if (!skjerm.test(sti.basename(fil))) continue;
        for (const [, navn] of linje.matchAll(/TEXT\("([a-z][a-z0-9_]*(?:%d)?)"\)/g)) {
            if (unntak.has(navn) || navn === 'f_') continue;
            if (deler.has(navn)) {
                for (let n = 0; n < deler.get(navn); ++n) krev(navn + n, sted);
            } else if (navn.endsWith('%d')) {
                // Flammene ved bålet bruker de tre verdiene i F i TegnTing.
                for (const n of [0, 1, 2]) krev(navn.replace('%d', n), sted);
            } else krev(navn, sted);
        }
    }
}

// Voksne og barn bruker de samme stillingene. Bare Ned skvetter (_x).
const folk = [...familie.matchAll(/\{"[^"]+",\s*"(\w+)",\s*(?:true|false),/g)].map(m => m[1]);
if (!folk.length) throw Error('Fant ingen voksne i Familie.cpp');
const antall = Number(hent('Kjerne/Familie.h').match(/BARNEFIGURER\s*=\s*(\d+)/)[1]);
const barn = familie.match(/push_back\("(\w+)"\s*\+\s*std::to_string\(i\)/)[1];
for (let i = 0; i < antall; ++i) folk.push(barn + i);
const prefiks = new Set(Array.from(verden.matchAll(/TEXT\("(\w+)"\)\s*\+\s*V\.Figur/g), m => m[1]));
const omriss = verden.match(/V->Bilde\s*\+\s*TEXT\("(\w+)"\)/)[1];
if (!prefiks.size) throw Error('Fant ikke prefiks for figurer');
const stillinger = new Set(['', ...Array.from(verden.matchAll(/TEXT\("(_\w+)"\)/g), m => m[1])]);
stillinger.delete(omriss); // omriss når noen står bak et hus
for (const start of prefiks) for (const figur of folk) for (const del of stillinger) {
    if (del === '_x' && figur !== 'ned') continue;
    const navn = start + figur + del;
    krev(navn, 'Folkebilde.cpp'); krev(navn + omriss, 'Folkebilde.cpp');
}

// Pensel bruker vanlig bilde når vinterutgaven mangler.
for (const [navn, sted] of brukt) {
    if (!ark.has(navn)) { console.error(sted, 'mangler bilde', navn); process.exitCode = 1; }
    if (ark.has(navn + '_v')) brukt.set(navn + '_v', sted);
}
const ledige = [...ark].filter(n => !brukt.has(n)).sort();
console.log(brukt.size, 'bildenavn sjekket,', ledige.length, 'ubrukte bilder:');
console.log(ledige.join('\n'));
