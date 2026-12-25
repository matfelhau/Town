// node Tester/ordliste.js [rot til prøvekopi]
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(process.argv[2] || sti.join(__dirname, '..'));
const les = fil => fs.readFileSync(sti.join(rot, fil), 'utf8');
const linjer = les('Dokumenter/Sprak.md').split(/\r?\n/);
const start = linjer.findIndex(l => /^\|\s*Norsk\s*\|\s*Bruk\s*\|\s*Ikke\s*\|/.test(l));
if (start < 0) throw Error('Fant ikke ordlisten');
const regler = new Map();
for (let i = start+2; linjer[i]?.startsWith('|'); ++i) {
    const [, , bruk, ikke] = linjer[i].split('|');
    for (const ord of ikke.split(/,\s*bortsett fra/)[0].toLowerCase().split(',')) {
        if (ord.trim()) regler.set(ord.trim(), bruk.trim());
    }
}
if (!regler.size) throw Error('Tom ordliste');
const vern = s => s.replace(/[.*+?^$()|[\]\\]/g, '\\$&').replace(/ /g, '\\s+');
const uttrykk = new RegExp('(?<![\\p{L}\\d_])(' + [...regler.keys()].map(vern).join('|') + ')(?![\\p{L}\\d_])', 'giu');

// Én oppføring per kjent tekst og fil, også når det er flere like.
const kjent = [
    "Gardsspill/Aandflate.cpp | nobody | Nobody changed sides",
    "Gardsspill/Aandflate.cpp | nobody | Nobody",
    "Gardsspill/Analyseflate.cpp | nobody | Nobody needs care",
    "Gardsspill/Analyseflate.cpp | old people | Old people",
    "Gardsspill/Analyseflate.cpp | nobody | Nobody has worked yet",
    "Gardsspill/Analyseflate.cpp | nobody | Nobody has had to wait",
    "Gardsspill/Analyseflate.cpp | nobody | Nobody has gone anywhere yet",
    "Gardsspill/Analyseflate.cpp | nobody | nobody died",
    "Gardsspill/Byggflate.cpp | right click | Click to place, hold Shift for more, right click to cancel",
    "Gardsspill/Byggflate.cpp | right click | Ready to harvest! Right click again to remove",
    "Gardsspill/Byggflate.cpp | right click | Something grows here. Right click again to remove",
    "Gardsspill/Byggflate.cpp | nobody | Nobody is on the way",
    "Gardsspill/Byggflate.cpp | nobody | Nobody is a builder yet",
    "Gardsspill/Husflate.cpp | nobody | Nobody is a builder yet",
    "Gardsspill/Kjerne/Aand.cpp | nobody | Nobody looks for signs during an attack",
    "Gardsspill/Kjerne/Aand.cpp | nobody | Nobody can see a bird in the dark",
    "Gardsspill/Kjerne/Aand.cpp | nobody | Nobody is there to see it",
    "Gardsspill/Kjerne/Aand.cpp | nobody | Nobody is asleep to dream",
    "Gardsspill/Kjerne/Aand.cpp | nobody | Nobody is by the fire",
    "Gardsspill/Kjerne/Bygd.cpp | farm | Farm",
    "Gardsspill/Kjerne/Bygd.cpp | haul | Haul",
    "Gardsspill/Kjerne/Bygd.cpp | nobody | Nobody needs care right now",
    "Gardsspill/Kjerne/Byoversikt.cpp | nobody | Nobody works as a healer",
    "Gardsspill/Kjerne/Byoversikt.cpp | nobody | Nobody works as a builder",
    "Gardsspill/Kjerne/Bytrinn.cpp | village | Village",
    "Gardsspill/Kjerne/Fangeleir.cpp | nobody | Wounded and getting worse. Nobody helps them",
    "Gardsspill/Kjerne/Kronike.cpp | settlement | our settlement",
    "Gardsspill/Kjerne/Livsgang.cpp | ill | Gravely ill",
    "Gardsspill/Kjerne/Livsgang.cpp | nobody | Nobody is making food",
    "Gardsspill/Kjerne/Livsgang.cpp | meals | There is enough food. Everyone gets full meals again",
    "Gardsspill/Kjerne/Bystyre.cpp | meals | The folk went back to full meals",
    "Gardsspill/Kjerne/Oppgradering.cpp | warehouse | Warehouse",
    "Gardsspill/Kjerne/Person.cpp | idle | Works faster, but eats more and hates being idle",
    "Gardsspill/Kjerne/Rasjon.cpp | meals | Full meals",
    "Gardsspill/Kjerne/Replikk.cpp | farm | I'd love to farm.",
    "Gardsspill/Kjerne/Seilas.cpp | nobody | Nobody sails out in a storm",
    "Gardsspill/Kjerne/Statistikk.cpp | meals | meals",
    "Gardsspill/Kjerne/Sykdom.cpp | ill | Very ill",
    "Gardsspill/Kjerne/Sykdom.cpp | ill |  is very ill",
    "Gardsspill/Kjerne/Veiledning.cpp | farm |  or farm",
    "Gardsspill/Legeflate.cpp | nobody | Nobody needs care",
    "Gardsspill/Meny.cpp | file | Damaged. This file can't be opened",
    "Gardsspill/Murverktoy.cpp | nobody | Nobody could get out. Leave room for a gate",
    "Gardsspill/Nettflate.cpp | nobody | Nobody here has anything against anyone",
    "Gardsspill/Nettflate.cpp | nobody | Nobody has made friends yet",
    "Gardsspill/Kroflate.cpp | meals | Food is short, so there are no meals",
    "Gardsspill/Kroflate.cpp | meals | meals",
    "Gardsspill/Pekeflate.cpp | nobody | Nobody is a farmer yet",
    "Gardsspill/Pekeflate.cpp | nobody | Nobody works here yet",
    "Gardsspill/Rasjonflate.cpp | meals | Meals",
    "Gardsspill/Rasjonflate.cpp | meals | There is enough for full meals again",
    "Gardsspill/Skoleflate.cpp | farm | Farm",
    "Gardsspill/Statistikkflate.cpp | illness | Illness and wounds",
    "Gardsspill/Statistikkflate.cpp | meals | Meals",
    "Gardsspill/Statistikkflate.cpp | meals | Meals",
    "Gardsspill/Utvikler.cpp | vegetables | Vegetables",
    "Gardsspill/Utvikler.cpp | nobody | Nobody here fits",
    "Gardsspill/Utvikler.cpp | ill | Very ill",
    "Gardsspill/Utvikler.cpp | nobody |  knows nobody",
    "Gardsspill/Utvikler.cpp | illness | Of illness",
    "Gardsspill/Utvikler.cpp | meals | Meals for everyone",
    "Gardsspill/Utvikler.cpp | nobody | Nobody has died here",
    "Gardsspill/Utvikler.cpp | nobody | %d new graves. Nobody here died",
    "Gardsspill/Utvikler.cpp | nobody | Year %d, day %d. Nobody got older",
    "Gardsspill/Utvikler.cpp | nobody | Nobody is attacking",
    "Gardsspill/Utvikler.cpp | ill | Very ill",
    "Gardsspill/Utvikler.cpp | nobody | Nobody saw it",
    "Gardsspill/Utvikler.cpp | file | Could not open your town. The file is untouched",
    "Gardsspill/Utvikler.cpp | file | Could not read the file",
    "Gardsspill/Utvikler.cpp | meals | Meals for everyone",
    "Gardsspill/Utvikler.cpp | meals | Meals for everyone",
    "Gardsspill/Utvikler.cpp | meals | Full meals",
    "Gardsspill/Utvikler.cpp | ill | Very ill",
    "Gardsspill/Utvikler.cpp | nobody | Nobody saw it",
    "Gardsspill/Utvikler.cpp | nobody | Nobody is on the road",
    "Gardsspill/Utvikler.cpp | ill | Very ill",
    "Gardsspill/Verktoyflate.cpp | nobody | Nobody is a woodcutter yet",
    "Gardsspill/Verktoyflate.cpp | nobody | Nobody is a miner yet",
    "Gardsspill/Verktoyflate.cpp | nobody | Nobody is a farmer yet",
    "Gardsspill/Verktoyflate.cpp | nobody | Nobody is a builder yet",
    "Gardsspill/Verktoyflate.cpp | nobody | Nobody is a builder yet",
    "Gardsspill/Verktoyflate.cpp | right click | . Right click to stop",
];
const igjen = kjent.slice();
let nye = 0;
function sjekk(fil, linje, tekst) {
    for (const treff of tekst.replace(/\\[nrt]/g, ' ').matchAll(uttrykk)) {
        const ord = treff[0].toLowerCase().replace(/\s+/g, ' ');
        // Ordlisten tillater meals om spising. Andre tvilstilfeller vurderes i gjennomgangen.
        if (ord === 'meals' && /\b(?:meals eaten|ate %d meals today)\b/i.test(tekst)) continue;
        const sted = fil + ':' + linje;
        const nokkel = fil + ' | ' + ord + ' | ' + tekst;
        const i = igjen.indexOf(nokkel);
        if (i >= 0) { igjen.splice(i,1); continue; }
        ++nye;
        console.error(sted, 'Bruk', regler.get(ord), 'i stedet for', ord, JSON.stringify(nokkel));
    }
}

for (const navn of fs.readdirSync(sti.join(rot,'Source'), {recursive:true}).sort()) {
    if (!/\.(h|hpp|cpp|inl)$/.test(navn)) continue;
    const fil = navn.replaceAll('\\','/');
    if (/^Gardsspill\/(Selvtest|Menytest\.|Testdata\.)/.test(fil)) continue;
    const kode = les('Source/'+fil);
    const deler = /^\s*#\s*include[^\n]*|\/\/[^\n]*|\/\*[\s\S]*?\*\/|'(?:\\.|[^'\\\n])*'|"(?:\\.|[^"\\])*"/gm;
    let linje = 1, fra = 0;
    for (const t of kode.matchAll(deler)) {
        if (!t[0].startsWith('"')) continue;
        linje += kode.slice(fra,t.index).split('\n').length-1;
        fra = t.index;
        sjekk(fil,linje,t[0].slice(1,-1));
    }
}
for (const tekst of igjen) console.error('Fjernet avvik, stryk fra listen',tekst);
console.log(regler.size,'uttrykk,',kjent.length-igjen.length,'kjente,',nye,'nye,',igjen.length,'fjernet');
if (nye || igjen.length) process.exitCode = 1;
