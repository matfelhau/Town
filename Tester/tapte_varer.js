// Lag en egen kopi med tellere ved hvert uttak. Ingen endringer i Kjerne.
const fs = require('node:fs'), path = require('node:path'), os = require('node:os')
const rot = path.join(__dirname, '../Source/Gardsspill/Kjerne')
const kopi = fs.mkdtempSync(path.join(os.tmpdir(), 'tapte-varer-'))
const maal = {
    'Bygd.cpp': [
        ['++brukt[p.vare];', 'tap226::Spist,p.vare,1'],
        ['++brukt[VED];', 'tap226::Varme,VED,1'],
        ['brukt[v] += n; return;', 'tap226::IngenPlass,v,n']
    ],
    'Haandverk.cpp': [['brukt[VED] += u.ved;', 'tap226::Gruve,VED,u.ved'], ['brukt[v] += n;', 'tap226::Smie,v,n']],
    'Husarbeid.cpp': [['brukt[v] += t.varer[v];', 'tap226::Bygg,v,t.varer[v]']],
    'Oppgradering.cpp': [['brukt[v] += n;', 'tap226::Bygg,v,n'], ['brukt[v] -= varer[k];', 'tap226::Bygg,v,-varer[k]']],
    'Naboskap.cpp': [['brukt[v] += k;', 'solgt ? tap226::Salg : tap226::Sendt,v,k']],
    'Slagene.cpp': [['brukt[v] += u.stjaalet[g];', 'tap226::Ran,v,u.stjaalet[g]']],
    'Vakthold.cpp': [['brukt[VED] += tar;', 'tap226::Fakkel,VED,tar'], ['brukt[v] += tar;', 'tap226::Ulver,v,tar']],
    'Vinterfarene.cpp': [['brukt[v] += n;', 's == Fare::Rotter ? tap226::Rotter : tap226::Brann,v,n']]
}
for (const fil of Object.keys(maal)) if (!fs.existsSync(path.join(rot,fil))) throw Error(fil)
for (const fil of fs.readdirSync(rot).filter(f => f.endsWith('.cpp'))) {
    let s = fs.readFileSync(path.join(rot,fil),'utf8')
    for (const [sted,tell] of maal[fil] || []) {
        if (s.split(sted).length !== 2) throw Error(fil + ' mangler entydig målepunkt ' + sted)
        s = s.replace(sted, 'tap226::Tell(' + tell + '); ' + sted)
    }
    if (maal[fil]) s = '#include "Tap226.h"\n' + s
    fs.writeFileSync(path.join(kopi,fil),s)
}
fs.copyFileSync(path.join(__dirname,'Tap226.h'),path.join(kopi,'Tap226.h'))
console.log(kopi)
