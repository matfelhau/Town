// Kjør med node Tester/bildeark.js
'use strict';
const fs = require('node:fs'), sti = require('node:path'), zlib = require('node:zlib');
const HOYEST = 2048; // rader. Arket er det som bruker mest minne på skjermkortet: hver rad koster 0,14 MB, også når ingen av bildene vises. Er det nesten fullt, se først om noe på det aldri tegnes. Slik ble det plass til 0.11: de ferdige figurene fikk sitt eget ark (folkeark), som spillet bare leser når delene folk settes sammen av, mangler. Må grensen opp, så gjør det med vilje, og skriv hvorfor i pull requesten
const feil = new Set();

function sjekk(arket) {
    const fil = navn => sti.resolve(__dirname, '../Content/Bilder/' + arket + '.' + navn);
    const png = fs.readFileSync(fil('png')), B = png.readUInt32BE(16), H = png.readUInt32BE(20);
    if (png.toString('hex', 0, 8) !== '89504e470d0a1a0a' || png[24] !== 8 || png[25] !== 6 || png[28]) throw Error('Ventet RGBA8 uten fletting');
    const deler = [];
    for (let i = 8; i < png.length;) {
        const n = png.readUInt32BE(i);
        if (png.toString('ascii', i+4, i+8) === 'IDAT') deler.push(png.subarray(i+8, i+8+n));
        i += n + 12;
    }
    const data = zlib.inflateSync(Buffer.concat(deler)), alfa = Buffer.alloc(B*H);
    if (data.length !== (4*B+1)*H) throw Error('Feil PNG-lengde');
    // Bare alfa trengs, og PNG filtrerer hver kanal for seg.
    for (let y = 0; y < H; y++) {
        const rad = y*(4*B+1), filter = data[rad];
        if (filter > 4) throw Error('Ukjent PNG-filter');
        for (let x = 0; x < B; x++) {
            const i = y*B+x, a = x ? alfa[i-1] : 0, b = y ? alfa[i-B] : 0, c = x && y ? alfa[i-B-1] : 0;
            const p = a+b-c, u = Math.abs(p-a), v = Math.abs(p-b), w = Math.abs(p-c);
            const paeth = u <= v && u <= w ? a : v <= w ? b : c;
            alfa[i] = data[rad+4*x+4] + [0,a,b,(a+b)>>1,paeth][filter];
        }
    }
    const navn = new Map(), ruter = [], steder = new Map(), eier = new Uint32Array(B*H);
    if (H > HOYEST) feil.add(arket + ' er ' + H + ' rader høyt, og grensen er ' + HOYEST);
    for (const linje of fs.readFileSync(fil('txt'), 'utf8').trim().split(/\r?\n/)) {
        const [n,...felt] = linje.trim().split(/\s+/), tall = felt.map(Number), [x,y,b,h,fx,fy,kx=0,ky=0,hb=b,hh=h] = tall;
        if (navn.has(n)) feil.add('Dobbelt navn ' + n);
        if (n.startsWith('f_') !== (arket === 'folkeark')) feil.add(n + ' ligger på feil ark: ' + arket + ' har den, men bare de ferdige figurene (f_) hører til på folkeark');
        if ((tall.length !== 6 && tall.length !== 10) || ![x,y,b,h,kx,ky,hb,hh].every(Number.isSafeInteger) || !tall.every(Number.isFinite) || x < 0 || y < 0 || b <= 0 || h <= 0 || x+b > B || y+h > H || kx < 0 || ky < 0 || kx+b > hb || ky+h > hh) {
            feil.add('Ugyldig rute ' + linje); continue;
        }
        // Målet og fotpunktet bildet ble tegnet med. Arket har bare det som synes
        navn.set(n, [hb,hh,fx+kx,fy+ky].join(' '));
        // Like bilder deler rute
        const sted = [x,y,b,h].join(' '); if (steder.has(sted)) continue; steder.set(sted, n);
        const id = ruter.push(n);
        let synlig = false;
        for (let j = y; j < y+h; j++) for (let i = j*B+x; i < j*B+x+b; i++) {
            if (eier[i]) feil.add('Overlapp ' + n + ' og ' + ruter[eier[i]-1]);
            eier[i] = id;
            if (alfa[i]) synlig = true;
        }
        // skog.js lager vogn som en gjennomsiktig plassholder.
        if (!synlig && n !== 'vogn') feil.add('Tom ' + n);
    }
    // Tette utsnitt er tillatt. Synlig blekk i mellomrommet betyr at utsnittet kutter bildet.
    let utenfor = 0;
    for (let i = 0; i < alfa.length; i++) if (!eier[i] && alfa[i]) {
        if (++utenfor <= 5) feil.add('Piksel utenfor rutene ved ' + i%B + ',' + Math.floor(i/B));
    }
    for (const [n, form] of navn) {
        let grunn = n;
        if (n.endsWith('_v')) grunn = n.slice(0,-2);
        // _k er omriss som skog.js beskjærer tett rundt hver stilling.
        if (n.startsWith('f_') && !n.endsWith('_k')) grunn = n.split('_').slice(0,2).join('_');
        if (navn.get(grunn) !== form) feil.add(n + ' har annet mål eller fotpunkt enn ' + grunn);
    }
    console.log(arket + ': ' + navn.size + ' bilder i ' + steder.size + ' ruter, ' + H + ' rader, ' + utenfor + ' piksler utenfor');
}
sjekk('ark'); sjekk('folkeark');
console.log(feil.size + ' avvik');
for (const f of feil) console.error(f);
if (feil.size) process.exitCode = 1;
