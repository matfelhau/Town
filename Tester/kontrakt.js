// node Tester/kontrakt.js [kopi av Kontrakt.md]. Sjekker navn, ikke verdier eller signaturer.
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(__dirname, '..'), kilde = sti.join(rot, 'Source/Gardsspill');
const les = fil => fs.readFileSync(fil, 'utf8');
const dokument = les(process.argv[2] || sti.join(rot, 'Dokumenter/Kontrakt.md'));
const navn = new Set(), grupper = new Map(), filer = new Set();
function legg(til, tekst) {
    for (const ord of tekst.match(/[A-Za-z_]\w*/g) || []) til.add(ord);
}

// Finn innholdet i navnerom, typer og enum. Like korte typenavn kan finnes i flere moduler.
for (const fil of fs.readdirSync(kilde, {recursive:true})) {
    if (!/\.(?:cpp|h)$/.test(fil)) continue;
    filer.add(sti.parse(fil).name);
    const kode = les(sti.join(kilde, fil)).replace(/\/\/[^\n]*|\/\*[\s\S]*?\*\/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])'/g, ' ');
    legg(navn, kode);
    const klammer = new Map(), stabel = [];
    for (const m of kode.matchAll(/[{}]/g)) {
        if (m[0] === '{') stabel.push(m.index);
        else klammer.set(stabel.pop(), m.index);
    }
    for (const m of kode.matchAll(/\b(namespace|enum(?:\s+class)?|struct|class)\s+(?:\w+_API\s+)?(\w+(?:::\w+)*)\s*(?::[^;{}]+)?\{/g)) {
        const start = m.index + m[0].length - 1, slutt = klammer.get(start);
        if (!slutt) continue;
        const navn = m[2].split('::');
        for (const del of navn) if (!grupper.has(del)) grupper.set(del, new Set());
        for (let j = 1; j < navn.length; ++j) grupper.get(navn[j-1]).add(navn[j]);
        let innhold = kode.slice(start + 1, slutt);
        if (m[1] === 'namespace') {
            // Ikke ta med felter fra typene inni navnerommet.
            let direkte = '', fra = start + 1;
            for (let i = fra; i < slutt; ++i) {
                if (kode[i] !== '{' || !klammer.has(i)) continue;
                direkte += kode.slice(fra, i) + ' ';
                i = klammer.get(i);
                fra = i + 1;
            }
            innhold = direkte + kode.slice(fra, slutt);
        }
        legg(grupper.get(navn.at(-1)), innhold);
    }
}

// Spilltekst, grafikk, lagringsmerker og eksempler på framtidige funksjoner.
const unntak = /^(?:GARD\d*|barn[07]|Edda|_v|_sno|baat_[12]|ulv_[jfbred]|ulv_bit|Wounds|BREDD|branntomt|NYLAND|VANER|GRAVPLASS|FEBER|DRAP|AAND|FODEBY|bygd|BYBOK1|REKHVEM1|MUR|NIVAA|SKOLE|GRUVE|SUM|VILLMARK|DODE|MERKET|SkrivNoe|LesNoe|PRESS_|_s|brygge_paal|brygge_lykt|fiskekasse|tonne|garnstativ|fiskestativ|boye|kro_lys|Uovd)$/;
// Navnene på delene i lagringen er tekst i koden, så de hentes derfra.
const deler = new Set([...fs.readFileSync(rot + '/Source/Gardsspill/Kjerne/Deler.cpp', 'utf8').matchAll(/\{"([A-Z]+)"/g)].map(m => m[1]));
const eier = {f:'Folk', plan:'Plan', ting:'Ting', person:'Person', ulver:'Ulvene', utland:'Verden', skoledag:'Skoledag'};
const feil = new Map(), sjekket = new Set();
function sjekk(linje, ord, type) {
    if (!type && (unntak.test(ord) || deler.has(ord))) return;
    const fullt = type ? type+'::'+ord : ord;
    sjekket.add(fullt);
    if (type ? grupper.get(type)?.has(ord) : navn.has(ord) || filer.has(ord)) return;
    if (!feil.has(fullt)) feil.set(fullt, linje);
}

for (const [nr, rad] of dokument.split(/\r?\n/).entries()) {
    const linje = nr + 1;
    for (const [, del] of rad.matchAll(/\x60([^\x60\n]+)\x60/g)) {
        if (del.startsWith('.town.') || /\.(?:h|cpp|js|png|txt|town|md)$/.test(del)) continue;
        if (/^\w+_test$/.test(del)) {
            if (!fs.existsSync(sti.join(rot, 'Tester', del+'.cpp'))) sjekk(linje, del);
            continue;
        }
        if (del === 'HOYEST' && /\bconst HOYEST\b/.test(les(sti.join(rot, 'Tester/bildeark.js')))) navn.add(del);
        const enkelt = del.match(/^(?:\+\+|enum )?([A-Za-z_]\w*)(?:\{\}|<T>|\[.*\]| = .+)?$/);
        if (enkelt) sjekk(linje, enkelt[1]);
        if (/^\{?\w+, \w+\}?$/.test(del)) for (const ord of del.match(/\w+/g)) sjekk(linje, ord);
        for (const [, type] of del.matchAll(/\bstruct (\w+)/g)) sjekk(linje, type);
        for (const m of del.matchAll(/\b\w+(?:::\w+)+/g)) {
            const deler = m[0].split('::');
            if (deler[0] === 'std') continue;
            for (let i = 1; i < deler.length; ++i) sjekk(linje, deler[i], deler[i-1]);
        }
        for (const [, a, b] of del.matchAll(/\b(\w+)(?:\.|->)([A-Za-z_]\w*)/g)) sjekk(linje, b, Object.hasOwn(eier, a) ? eier[a] : undefined);
        for (const [, kall] of del.matchAll(/(?<![\w:.>])([a-zA-Z_]\w*)\(/g)) sjekk(linje, kall);
        // Korte deklarasjoner i Bygd.h, også flere felt på én linje og nestede enum.
        for (const [, type, verdier] of del.matchAll(/enum (?:class )?(\w+)[^{}]*\{([^{}]*)\}/g)) {
            sjekk(linje, type);
            for (const v of verdier.split(',')) sjekk(linje, v.trim(), type);
        }
        const utenParametre = del.replace(/\([^()]*\)/g, '()');
        for (const [, felt] of utenParametre.matchAll(/\b(?:int|bool|std::string|std::vector<\w+>|Tellere)\s+(\w+(?:,\s*\w+)*)/g)) {
            const type = rad.includes('Folk får') ? 'Folk' : del.includes('struct Hendelse') ? 'Hendelse' : undefined;
            for (const f of felt.split(/,\s*/)) sjekk(linje, f, type);
        }
    }
}
// Feil i dokumentet skal vises til det er rettet. Da må listen ryddes samtidig.
const kjente = new Map([
    ['person::kjente', 'person::Person::kjente'],
    ['Krigsfolk::Kalt', 'krigsfolk::Kalt'],
]);
for (const [ord, rett] of kjente) {
    if (!sjekket.has(ord) && process.argv[2]) continue;
    if (feil.has(ord)) {
        console.log('Kontrakt.md:'+feil.get(ord)+': kjent avvik '+ord+' (se '+rett+')');
        feil.delete(ord);
    } else {
        console.error('Fjern rettet avvik fra listen: '+ord);
        process.exitCode = 1;
    }
}
for (const [ord, linje] of feil) console.error('Kontrakt.md:'+linje+': mangler '+ord);
console.log(sjekket.size+' navn og felt sjekket, '+feil.size+(feil.size === 1 ? ' nytt avvik.' : ' nye avvik.'));
if (feil.size) process.exitCode = 1;
