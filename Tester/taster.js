// Kjør med node Tester/taster.js. Siden «Controls» i Meny.cpp skal ha alle tastene som virker i spillet, og ingen andre.
const fs = require('node:fs'), sti = require('node:path');
const mappe = sti.resolve(__dirname, '../Source/Gardsspill');
// Navnet på skjermen der det ikke er det samme som i Unreal. null: skal ikke stå på siden, for den sier det med ord, eller en annen tast gjør det samme
const navn = {
    Escape: 'Esc', SpaceBar: 'Space', LeftAlt: 'Alt', RightAlt: 'Alt', LeftShift: 'Shift', RightShift: 'Shift', MouseScrollUp: 'Mouse wheel', MouseScrollDown: 'Mouse wheel',
    One: '1', Two: '2', Three: '3', Four: '4', Five: '5', Six: '6', Seven: '7', Eight: '8', Nine: '9', Zero: '0',
    LeftMouseButton: null, RightMouseButton: null, Home: null, Up: null, Down: null, Left: null, Right: null,
};
const feil = [];
// Selvtestene trykker på taster, menyen har sine egne når man skriver et navn, og testpanelet er ikke for spilleren
const spill = new Map();
for (const fil of fs.readdirSync(mappe)) {
    if (!/\.(cpp|h)$/.test(fil) || /^(Selvtest|Meny|Utvikler)|test\.cpp$/.test(fil)) continue;
    const kode = fs.readFileSync(sti.join(mappe, fil), 'utf8').replace(/\/\/[^\n]*|\/\*[\s\S]*?\*\//g, '').replace(/\b(Tast|CreateSimulated)\(\s*EKeys::\w+/g, '');
    for (const [, t] of kode.matchAll(/\bEKeys::(\w+)/g)) { const n = t in navn ? navn[t] : t; if (n !== null && !spill.has(n)) spill.set(n, fil); }
}
const meny = fs.readFileSync(sti.join(mappe, 'Meny.cpp'), 'utf8'), tabell = /\bTastene\[\]\s*=\s*\{([\s\S]*?)\};/.exec(meny);
const side = new Set();
for (const [, , taster] of (tabell ? tabell[1] : '').matchAll(/\{TEXT\("([^"]*)"\), TEXT\("([^"]*)"\), TEXT\("[^"]*"\)\}/g))
    for (const t of taster.split('|')) {
        const fraTil = /^(\d) - (\d)$/.exec(t), alle = fraTil ? Array.from({length: fraTil[2] - fraTil[1] + 1}, (_, i) => String(+fraTil[1] + i)) : [t];
        for (const a of alle) { if (side.has(a)) feil.push(`${a} står to ganger på siden med taster`); side.add(a); }
    }
if (side.size < 10 || spill.size < 10) feil.push('Fant ikke tastene. Er tabellen Tastene eller EKeys skrevet på en ny måte?');
for (const [t, fil] of spill) if (!side.has(t)) feil.push(`${t} virker i ${fil}, men mangler i Tastene øverst i Meny.cpp`);
for (const t of side) if (!spill.has(t)) feil.push(`${t} står i Tastene øverst i Meny.cpp, men ingen kode bruker den`);
console.log(`${spill.size} taster i spillet, ${side.size} på siden, ${feil.length} avvik`);
for (const f of feil) console.error(f);
if (feil.length) process.exitCode = 1;
