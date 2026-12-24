// node Tester/lange_tekster.js [--alle] [--person=Navn] [--by=Navn]
// Statisk gjennomgang av C++ uten bygg. Tell Unicode-tegn, ikke byte eller piksler.
// Ukjente uttrykk vises med […] og teller null. Tekster som bygges over flere
// setninger, kan bli lengre i spillet. Bruk --alle for å se også korte maksimum.
const fs = require('node:fs'), sti = require('node:path');
const rot = sti.resolve(__dirname, '..');
const les = fil => fs.readFileSync(sti.join(rot, fil), 'utf8');
const lengde = s => [...s].length;
const lengst = liste => liste.reduce((a,b) => lengde(a) >= lengde(b) ? a : b);
const valg = navn => process.argv.slice(2).find(x => x.startsWith('--'+navn+'='))?.slice(navn.length+3);
// Folkelag kan føye til løpenummer når alle grunnnavn er brukt.
// Velg et slikt navn med --person om også suffikset skal prøves.
const folk = les('Content/Bilder/folk.txt').split(/\r?\n/).filter(s => /^navn\s/.test(s));
const navn = folk.flatMap(s => [...s.matchAll(/\b(?:kvinner|menn)=([^\s#]+)/g)].flatMap(m => m[1].split(',')));
const nabo = les('Source/Gardsspill/Kjerne/Nabo.cpp');
function tabell(id, kode = nabo) {
    const t = kode.match(new RegExp('\\b'+id+'\\s*\\[[^;]*?=\\s*\\{([^;]+)\\};'));
    if (!t) throw Error('Fant ikke navnetabellen '+id);
    return [...t[1].matchAll(/"([^"]+)"/g)].map(m => m[1]);
}
const person = valg('person') || lengst(navn);
const by = valg('by') || lengst([...tabell('NAVN'), lengst(tabell('FORST')) + lengst(tabell('SIST'))]);
const grunn = lengst(tabell('N', les('Source/Gardsspill/Kjerne/Person.cpp').split('const char* Aarsaktekst(')[1]));
const hopp = new Set(['static_assert','UE_LOG','UE_LOGFMT','Logg','Sjekk','Param','CreateDefaultSubobject','FName','Strncmp','ensureMsgf','checkf']);
const ukjent = '\u0000';
const maal = s => lengde(s.replaceAll(ukjent,''));
const tekster = new Map();

function undersok(fil, kode) {
    // Behold linjenummer og parenteser, men aldri navn eller tekst fra kommentarer.
    const ord = /^\s*#\s*include[^\n]*|\/\/[^\n]*|\/\*[\s\S]*?\*\/|'(?:\\.|[^'\\\n])*'|"(?:\\.|[^"\\])*"|\w+|->|::|\+\+|\+=|[^\s]/gm;
    const t = [], par = new Map(), stakk = [];
    let linje = 1, fra = 0;
    for (const m of kode.matchAll(ord)) {
        const s = m[0];
        linje += kode.slice(fra,m.index).split('\n').length-1;
        fra = m.index;
        if (/^\s*#|^\/\/|^\/\*/.test(s)) continue;
        if (s === '(' || s === '[') stakk.push(t.length);
        if ((s === ')' || s === ']') && stakk.length) {
            const start = stakk.pop();
            par.set(start,t.length); par.set(t.length,start);
        }
        t.push({s,linje,skjul: stakk.some(i => hopp.has(t[i-1]?.s))});
    }
    const tegn = i => t[i]?.s || '';
    const streng = i => tegn(i).startsWith('"');
    function verdi(s) {
        return s.slice(1,-1).replace(/\\(["'\\nrt])/g, (_,c) => ({n:'\n',r:'\r',t:'\t'}[c] || c))
            .replaceAll('@',person).replace(/%%|%[-+.\d]*[sdiuf]/g, m => m === '%%' ? '%' : ukjent);
    }
    // Lokale navn i modulenes Tekst-funksjoner.
    const filnavn = sti.basename(fil,'.cpp');
    function felt(a,b) {
        const s = t.slice(a,b).map(x => x.s).join('').toLowerCase();
        if (s === 'fordi' && filnavn === 'Feide') return ' '+grunn;
        if (s.startsWith('aarsaktekst(')) return grunn;
        if (s === 'by' || (s === 'annen' && filnavn === 'Allianse')) return by;
        if (/^[abc]$/.test(s) && ['Feide','Hevn','Krigsfolk','Skole','Smie'].includes(filnavn)) return person;
        if (/(?:bynavn|by\.navn|byer\[.*\]\.navn|stednavn|townname)/.test(s)) return by;
        if (/(?:navn|name)$/.test(s) || /^(?:navn|personnavn|name)\(/.test(s)) return person;
        if (/^\d+$/.test(s)) return s;
        return ukjent;
    }
    // Les en streng, et felt eller et parentesuttrykk. Velg den lengste
    // armen i et betinget uttrykk, uten å lime alternative svar sammen.
    function lesLedd(i) {
        const start = i;
        if (streng(i)) {
            let s = '';
            while (streng(i)) s += verdi(tegn(i++));
            return {s,i};
        }
        if (tegn(i) === '(' && par.has(i)) {
            const slutt = par.get(i);
            let fra = i+1, beste = '';
            for (let j = fra; j <= slutt; ++j) {
                if (['(','['].includes(tegn(j)) && par.has(j)) { j = par.get(j); continue; }
                if (tegn(j) === '?') fra = j+1;
                if (tegn(j) === ':' || j === slutt) {
                    const arm = kjede(fra,j);
                    if (arm.i === j && maal(arm.s) > maal(beste)) beste = arm.s;
                    fra = j+1;
                }
            }
            return {s:beste || ukjent,i:slutt+1};
        }
        if (!/^\w+$/.test(tegn(i))) return {s:ukjent,i};
        ++i;
        while (true) {
            if (['.','->','::'].includes(tegn(i)) && /^\w+$/.test(tegn(i+1))) { i += 2; continue; }
            if (!['(','['].includes(tegn(i)) || !par.has(i)) break;
            const slutt = par.get(i);
            if (['TEXT','FString','string','UTF8_TO_TCHAR','FraUtf8'].includes(tegn(i-1))) {
                const inn = kjede(i+1,slutt);
                if (inn.i === slutt) return {s:inn.s,i:slutt+1};
            }
            i = slutt+1;
        }
        return {s:felt(start,i),i};
    }
    function kjede(i,slutt) {
        let s = '';
        while (i < slutt) {
            const ledd = lesLedd(i);
            if (ledd.i <= i || ledd.i > slutt) break;
            s += ledd.s; i = ledd.i;
            if (tegn(i) !== '+' || i+1 >= slutt) break;
            ++i;
        }
        return {s,i};
    }
    for (let i = 0; i < t.length; ++i) {
        if (t[i].skjul || (!streng(i) && !/^\w+$/.test(tegn(i)) && tegn(i) !== '(')) continue;
        if (!streng(i) && !['return','=','+=',',','(','{','?',':'].includes(tegn(i-1))) continue;
        const del = kjede(i,t.length);
        if (!/\p{L}{2}/u.test(del.s) || (!/\s/.test(del.s) && /[_.\/]/.test(del.s)) || !t.slice(i,del.i).some(x => x.s.startsWith('"'))) continue;
        for (const s of del.s.split(/\r?\n/)) {
            if (!s.trim() || !/\p{L}/u.test(s)) continue;
            const modul = fil.replace(/\.(cpp|h)$/,'');
            if (!tekster.has(modul)) tekster.set(modul,new Map());
            const funn = tekster.get(modul);
            if (!funn.has(s)) funn.set(s,{fil,linje:t[i].linje,s,n:maal(s)});
        }
        i = del.i-1;
    }
}

if (process.argv.includes('--prov')) {
    const krev = require('node:assert/strict');
    const a = 'Å'.repeat(60), b = 'Æ'.repeat(61);
    undersok('Prove.cpp', [
        '// "'+b+' skjult"',
        'UE_LOG(Logg, Warning, TEXT("'+b+' logg"));',
        'return "'+a+'"; return "'+b+'";',
        'return f.navn + " and " + g.navn + (v ? " rest" : " sail away");',
        'return TEXT("Welcome to ") + by;',
        'return "A " "message " + std::to_string(n) + " here";',
    ].join('\n'));
    const svar = tekster.get('Prove');
    krev.equal(svar.size,5);
    krev.equal(svar.get(a).n,60);
    krev.equal(svar.get(b).n,61);
    krev.equal(svar.get(person+' and '+person+' sail away').linje,4);
    krev.ok(svar.has('Welcome to '+by));
    krev.equal(svar.get('A message '+ukjent+' here').n,15);
    console.log('Tekstprøvene besto.');
    process.exit(0);
}

for (const mappe of ['Source/Gardsspill','Source/Gardsspill/Kjerne']) {
    for (const fil of fs.readdirSync(sti.join(rot,mappe)).sort()) {
        if (!/\.(cpp|h)$/.test(fil) || /^(Selvtest|Ytelse\.|Menytest\.|Testdata\.|Nyheter\.)/.test(fil)) continue;
        undersok(mappe+'/'+fil,les(mappe+'/'+fil));
    }
}
console.log('Person '+person+', by '+by+'. […] er ukjent tekst og teller null tegn.');
let antall = 0;
for (const modul of [...tekster.keys()].sort()) {
    const liste = [...tekster.get(modul).values()].sort((a,b) => b.n-a.n);
    for (const q of liste) {
        if (q.n <= 60 && !(process.argv.includes('--alle') && q === liste[0])) break;
        console.log(q.fil+':'+q.linje+'  '+q.n+'  '+q.s.replaceAll(ukjent,'[…]'));
        if (q.n > 60) ++antall;
    }
}
console.log(antall+' tekster over 60 tegn.');
