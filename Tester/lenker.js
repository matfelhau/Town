// node Tester/lenker.js. Lokale Markdown-lenker regnes fra dokumentet. Filnavn i tekst kan også være kortformer som Kjerne/Bygd.h.
const fs = require('node:fs'), sti = require('node:path').posix;
const rot = require('node:path').resolve(__dirname, '..');
const filer = new Set(), mapper = new Set(['.']), korte = new Set(), feil = [];
function lesTre(mappe) {
    for (const f of fs.readdirSync(rot + '/' + mappe, {withFileTypes: true})) {
        const navn = sti.join(mappe, f.name);
        if (f.isDirectory()) {
            if (['.git', 'node_modules', 'Binaries', 'DerivedDataCache', 'Ferdig', 'Intermediate', 'Saved'].includes(f.name)) continue;
            mapper.add(navn);
            lesTre(navn);
        } else if (f.isFile()) {
            filer.add(navn);
            korte.add(f.name);
        }
    }
}
lesTre('.');
// MD-lenker skal alltid virke. Omtale av filer som bare finnes hos spilleren, i en annen tråd eller i et bygg er noe annet.
function utenfor(fil, linje, navn) {
    if (/^Saved\//.test(navn) || /^(?:test_)?skogen(?:_bytte|_forrige)?\.txt$/.test(navn)) return true;
    if (['lyd.txt', 'tips.txt', 'pointer.txt', 'info.txt', 'kontroll.cpp', '_townN.txt', 'bygd-100-fart-1.wav'].includes(navn)) return true;
    if (navn.endsWith('.png') && ['Dokumenter/Gjennomgang/skjerm.md', 'Dokumenter/Utgaver.md'].includes(fil)) return true;
    // Moduler og ark som ligger på egne grener til de kobles inn.
    if (fil === 'Dokumenter/Gjennomgang/modultekst.md' && ['Kallenavn.cpp', 'Tvist.cpp', 'Samfunn.cpp', 'Flytting.cpp', 'Innflytter.cpp'].includes(navn)) return true;
    if (fil === 'Dokumenter/Rekkefolge-0.10.md' && navn === 'LES.md') return true;
    // Oppgavene bestiller nye filer. Kontroller lenker også her, men ikke navnene på leveransene.
    return fil === 'Dokumenter/Codexoppgaver.md' && /^\*\*C\d+:/.test(linje) && /^(?:Dokumenter|Verktoy|Tester)\//.test(navn);
}

const dokumenter = [...filer].filter(f => f === 'AGENTS.md' || (f.startsWith('Dokumenter/') && f.endsWith('.md')));
if (!filer.has('AGENTS.md')) feil.push('AGENTS.md mangler');
if (!dokumenter.some(f => f.startsWith('Dokumenter/'))) feil.push('Ingen dokumenter i Dokumenter/');
const linjer = new Map();
for (const fil of dokumenter) {
    let blokk = '';
    const tekst = fs.readFileSync(rot + '/' + fil, 'utf8').split(/\r?\n/).map(linje => {
        const gjerde = /^\s*(`{3,}|~{3,})/.exec(linje);
        if (gjerde && !blokk) blokk = gjerde[1];
        else if (gjerde && gjerde[1].startsWith(blokk)) blokk = '';
        return blokk || gjerde ? '' : linje;
    });
    linjer.set(fil, tekst);
}
const overskrifter = new Map();
for (const [fil, tekst] of linjer) {
    const navn = new Set();
    for (const linje of tekst) {
        const tittel = /^#{1,6}\s+(.+)/.exec(linje);
        if (!tittel) continue;
        const id = tittel[1].trim().toLowerCase().replace(/[^\p{L}\p{N} _-]/gu, '').replaceAll(' ', '-');
        let anker = id, nr = 0;
        while (navn.has(anker)) anker = id + '-' + ++nr;
        navn.add(anker);
    }
    overskrifter.set(fil, navn);
}

let lenker = 0, antall = 0;
function lenke(fil, sted, maal) {
    if (/^(?:[a-z][a-z0-9+.-]*:|\/\/)/i.test(maal)) return;
    ++lenker;
    let vei, anker;
    try { [vei, anker] = maal.split('#').map(decodeURIComponent); }
    catch { feil.push(sted + 'ugyldig lenke ' + maal); return; }
    vei = vei.split('?')[0];
    const navn = !vei ? fil : vei === '/' ? '.' : sti.normalize(vei.startsWith('/') ? vei.slice(1) : sti.join(sti.dirname(fil), vei)).replace(/\/$/, '');
    if (!filer.has(navn) && !mapper.has(navn)) feil.push(sted + 'lenke til ukjent fil ' + maal);
    else if (anker && overskrifter.has(navn) && !overskrifter.get(navn).has(anker)) feil.push(sted + 'ukjent overskrift ' + maal);
}

// En kortform med mappe må treffe hele stien. Et enslig filnavn kan ligge i flere mapper.
function finnes(fil, navn) {
    return filer.has(navn) || filer.has(sti.join(sti.dirname(fil), navn)) || filer.has('Source/Gardsspill/' + navn) || korte.has(navn);
}
const filnavn = /(?<![\p{L}\p{N}_.*/$<>-])(?:\.{1,2}\/|\.github\/)?(?:[\p{L}\p{N}_.-]+\/)*[\p{L}\p{N}_-][\p{L}\p{N}_.-]*\.(?:cpp|h|js|md|sh|ps1|cs|uproject|bat|json|yml|yaml|ini|txt|bin|png|wav)\b/gu;
for (const [fil, tekst] of linjer) {
    for (const [i, linje] of tekst.entries()) {
        const sted = fil + ':' + (i + 1) + ': ';
        const rest = linje.replace(/\[[^\]]*\]\(\s*(?:<([^>]+)>|([^\s)]*))(?:\s+"[^"]*")?\s*\)/g, (_, a, b) => {
            lenke(fil, sted, a ?? b);
            return '';
        }).replace(/^\s*\[[^\]]+\]:\s*<?([^>\s]+)>?/, (_, maal) => { lenke(fil, sted, maal); return ''; });
        for (const [, stamme] of rest.matchAll(/`([\w/-]+)\.\*`/g)) {
            if (['h', 'cpp', 'txt', 'png'].some(type => finnes(fil, stamme + '.' + type))) ++antall;
            else if (fil !== 'Dokumenter/Codexoppgaver.md') feil.push(sted + 'ukjent filgruppe ' + stamme + '.*');
        }
        for (const [navn] of rest.replace(/(?:https?:\/\/|\/mnt\/)[^\s`]+/g, '').matchAll(filnavn)) {
            if (finnes(fil, navn)) ++antall;
            else if (fil === 'Dokumenter/Utviklingsplan.md' && ['Tester/Feil/innestengt-mellom-hus.md', 'andre-byer/allianser-og-erobring.md'].includes(navn))
                console.warn(sted + 'meldt i C58, mangler i repoet: ' + navn);
            else if (!utenfor(fil, linje, navn)) feil.push(sted + 'ukjent fil ' + navn);
        }
    }
}
for (const melding of feil) console.error(melding);
console.log(`${dokumenter.length} dokumenter, ${lenker} lokale lenker, ${antall} filnavn, ${feil.length} feil.`);
if (feil.length) process.exitCode = 1;
