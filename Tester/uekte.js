// Lager overskriftene i Tester/uekte/ som egne filer med samme stier som i Unreal, og *.generated.h for klassene i spillet: node Tester/uekte.js <mappe>
// Se Dokumenter/Uekte-unreal.md. Skriver ut filene i Source/Gardsspill som skal kompileres mot dem, regnet fra roten av repoet.
const fs = require('fs'), path = require('path');
const rot = path.resolve(__dirname, '..'), kilde = path.join(rot, 'Source', 'Gardsspill'), ut = path.resolve(process.argv[2] || '');
if (!process.argv[2]) { console.error('Bruk: node Tester/uekte.js <mappe>'); process.exit(2); }
const skriv = (navn, tekst) => { const f = path.join(ut, navn); fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, tekst); };

for (const fil of ['Kjerne.h', 'Motor.h'])
{
	const hele = fs.readFileSync(path.join(__dirname, 'uekte', fil), 'utf8').replace(/\r/g, ''), deler = hele.split(/^\/\/@ (.+)\n/m);
	for (let i = 1, linje = deler[0].split('\n').length + 1; i < deler.length; i += 2)
	{
		skriv(deler[i].trim(), `#pragma once\n#line ${linje} "uekte/${fil}"\n${deler[i + 1]}`); // feil peker på linjen i samlefilen
		linje += deler[i + 1].split('\n').length;
	}
}

for (const fil of fs.readdirSync(kilde).filter((f) => f.endsWith('.h')))
{
	const navn = fil.slice(0, -2), linjer = fs.readFileSync(path.join(kilde, fil), 'utf8').split(/\r?\n/), har = linjer.findIndex((l) => l.includes(`#include "${navn}.generated.h"`));
	const brukt = linjer.findIndex((l) => /^\s*U(CLASS|STRUCT|ENUM)\(/.test(l)), feil = (n, t) => { console.error(`${fil}:${n + 1}: ${t}`); process.exitCode = 1; };
	if (har < 0) { if (brukt >= 0) feil(brukt, `mangler #include "${navn}.generated.h"`); continue; }
	const senere = linjer.findIndex((l, n) => n > har && /^\s*#include/.test(l)); if (senere >= 0) feil(senere, `${navn}.generated.h må være den siste #include`);
	let t = `#pragma once\n#undef GARD_FIL\n#define GARD_FIL GardBody_${navn}_\n`, klasse = null, mor = null, merket = false;
	linjer.forEach((l, n) =>
	{
		if (/^\s*UCLASS\(/.test(l)) merket = true;
		const m = l.match(/^\s*(class|struct)\s+(?:[A-Z]+_API\s+)?(\w+)(?:\s*:\s*public\s+(\w+))?\s*(\{|$)/); if (m) { [, , klasse, mor] = m; if (merket && !/^[UA][A-Z]/.test(klasse)) feil(n, `${klasse} må begynne med U eller A`); merket = false; }
		if (!/^\s*GENERATED_(U?CLASS_)?BODY\(/.test(l)) return;
		t += `#define GardBody_${navn}_${n + 1} public: ${mor ? `using Super = ${mor}; ` : ''}using ThisClass = ${klasse}; static UClass* StaticClass() { return ${mor || 'UObject'}::StaticClass(); } private:\n`;
	});
	skriv(`${navn}.generated.h`, t);
}
for (const f of fs.readdirSync(kilde).filter((n) => n.endsWith('.cpp')).sort()) console.log(path.relative(rot, path.join(kilde, f)));
