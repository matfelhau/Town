// Kjør med node Tester/spilltekst.js. Vis også tekstbitene som settes sammen underveis.
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(__dirname, '..');
const bilder = new Set(['ark.txt', 'folkeark.txt'].map(f => fs.readFileSync(sti.join(rot, 'Content/Bilder', f), 'utf8')).join('\n').split(/\r?\n/).map(l => l.split(' ')[0]));
// Ord som skiller norsk fra engelsk. Listen kan utvides når nye uttrykk dukker opp.
const norsk = new Set(`hei heisann hallo verden velkommen norsk melding beskjed tekst eksempel dette denne disse her der
jeg meg min mitt vi oss dere ditt vår hun han deg din som er har hadde var blir ble bli skal kan vil
ikke ingen ingenting bare noe noen alle uten og eller hvis fordi til fra med ved av etter før
mangler trenger nok litt mye mer flere mange lite fullført tomt tomme fullt ferdig klar nytt ny gammel
bygg bygge bygning huset hytte byen bygd bygda landsbyen gården skog skogen treet stein lageret
mat maten sult sulten sultne kald fryser vinteren dag dager natt tid jobb arbeid ledig plass
lagre lagret lagring lastet spill spillet spiller startside meny tilbake fortsett avslutt trykk klikk
velg valgt hjelp feil advarsel mistet vant funnet kunne fikk kom kommer flytter venter`.split(/\s+/));
const hopp = new Set(['static_assert', 'UE_LOG', 'UE_LOGFMT', 'Logg', 'Sjekk', 'Param', 'CreateDefaultSubobject', 'Med', 'FName', 'Strncmp', 'SetTextureParameterValue', 'IMPLEMENT_PRIMARY_GAME_MODULE']);

function les(fil) {
    const navn = sti.basename(fil);
    // Ytelse skriver målelogger. Bakke har filnavn for biomene. Nyheter har feilmeldinger til pakkingen.
    if (navn.startsWith('Selvtest') || ['Ytelse.cpp', 'Bakke.cpp', 'Nyheter.cpp', 'Menytest.cpp', 'Testdata.cpp'].includes(navn)) return;
    const kode = fs.readFileSync(sti.join(rot, 'Source', fil), 'utf8');
    // Hold rede på nøstede kall, også over linjeskift. Ikke tell parenteser i kommentarer eller strenger.
    const deler = /^\s*#\s*include[^\n]*|\/\/[^\n]*|\/\*[\s\S]*?\*\/|'(?:\\.|[^'\\\n])*'|"(?:\\.|[^"\\])*"|\w+|[^\s]/gm;
    const kall = [], sett = new Set();
    let forrige = '', linje = 1, fra = 0;
    for (const treff of kode.matchAll(deler)) {
        const t = treff[0];
        linje += kode.slice(fra, treff.index).split('\n').length - 1;
        fra = treff.index;
        if (t.startsWith('//') || t.startsWith('/*')) continue;
        if (t === '(') kall.push(forrige);
        if (t === '<' && forrige === 'CreateDefaultSubobject') kall.push(forrige);
        if (t === '>' && kall.at(-1) === 'CreateDefaultSubobject') { forrige = kall.pop(); continue; }
        if (t === ')') kall.pop();
        forrige = t;
        if (!t.startsWith('"') || kall.some(k => hopp.has(k))) continue;
        const s = t.slice(1, -1), ord = s.replace(/%[-+\d.]*[dfisu]/g, ' ').match(/\p{L}+/gu);
        if (/^(?:GARD\d*|SLUTT|FERDIG|HERJING|TALL\d+)$/.test(s.replace(/\\n/g, '').trim())) continue;
        if (navn === 'Dal.cpp' && /^(Nett|Dal|aar3|quit|.*=|\.dal|\/Game\/.*)$/.test(s)) continue;
        if (navn === 'Pensel.cpp' && s === 'Bilder') continue;
        if (navn === 'Lagring.cpp' && s === 'bygd') continue; // navnet på delen i filen
        if (navn === 'Statistikk.cpp' && /^(jobb|laget|brukt)$/.test(s)) continue;
        if (!ord || sett.has(s) || bilder.has(s) || /\.(txt|png|bin|wav|h|ini)$/i.test(s)) continue;
        if (/^[\w%]*_[\w%]*$|^\w+%d$/.test(s)) continue;
        // Katalogens feltnavn og lesefeil, draktdeler, figurkoder og statistikkens lagringsnøkler.
        if (/^(Katalog|Drakt|Utseende)\./.test(navn) && !kall.includes('TEXT')) continue;
        if (/^[a-z]+$/.test(s) && (/^(Replikk|Familie|Person|Verden|Byplan|Husbilde)\./.test(navn) || kall.includes('en'))) continue;
        sett.add(s);
        const sted = fil + ':' + linje;
        console.log(sted, t);
        if (/[æøå]/i.test(s) || ord.some(o => norsk.has(o.toLowerCase()))) {
            console.error('Mulig norsk spilltekst', sted, t);
            process.exitCode = 1;
        }
    }
}

for (const fil of fs.readdirSync(sti.join(rot, 'Source'), {recursive: true}).sort())
    if (/\.(h|hpp|cpp|inl)$/.test(fil)) les(fil);
