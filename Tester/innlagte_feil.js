// node Tester/innlagte_feil.js [antall samtidige jobber] [valg av vilkår, 0 er opprinnelig utvalg]
// Bygg én gang. Hver prøve kjører i en ny prosess med høyst én endret sammenligning.
'use strict';
const fs = require('node:fs'), sti = require('node:path'), os = require('node:os');
const {execFile, execFileSync} = require('node:child_process');
const rot = sti.resolve(__dirname,'..'), k = 'Source/Gardsspill/Kjerne';
const jobber = Number(process.argv[2] || 3);
if (!Number.isInteger(jobber) || jobber < 1 || jobber > 16) throw Error('Velg 1–16 jobber');
const valg = Number(process.argv[3] ?? 0);
if (!Number.isSafeInteger(valg) || valg < 0) throw Error('Velg et heltall fra 0');
const cxx = process.env.CXX || 'g++', flagg = ['-std=c++20','-O2','-pthread'];
const mappe = fs.mkdtempSync(sti.join(os.tmpdir(),'gard-feil-'));
const feil = [], bytt = {'<':'<=','>':'>=','>=':'>','<=':'<','==':'!=','!=':'=='};

function kopier() {
    // Bruk innholdet fra Git med LF. utseende_test lager selv Windows-linjeskift.
    const prefiks = mappe.split(sti.sep).join('/') + '/';
    execFileSync('git',['-c','core.autocrlf=false','-c','core.eol=lf','checkout-index','--all','--prefix='+prefiks],{cwd:rot});
    fs.mkdirSync(sti.join(mappe,'bygg'));
}

// Referansekjøringen registrerer hvilke utslag som kan endre en prøve.
// Første forskjell må også oppstå på den opprinnelige kjøreveien.
const maal = [
    '#include <atomic>', '#include <cstdio>', '#include <cstdlib>',
    'namespace innlagt {',
    'inline int valgt(){ static const char* s = std::getenv("GARD_PROVENR"); static int n = s ? std::atoi(s) : 0; return n; }',
    'template<int N> bool velg(bool foer, bool etter){',
    '    if (foer == etter) return foer;',
    '    if (valgt() == 0) { static std::atomic_flag sett{}; if (!sett.test_and_set()) std::fprintf(stderr,"[treff=%d]\\n",N); }',
    '    return valgt() == N ? etter : foer;',
    '}', '}'
].join('\n');

function endre(fil) {
    const full = sti.join(mappe,k,fil), s = fs.readFileSync(full,'utf8');
    // Rene uttrykk uten funksjonskall eller sidevirkninger. La løkkevilkår stå.
    const treff = [];
    for (const m of s.matchAll(/\/\/[^\n]*|\/\*[\s\S]*?\*\/|"(?:\\.|[^"\\])*"|if \(([\w.]+) (<=|>=|<|>|==|!=) (-?[\w:]+)(?=\)| &&| \|\|)/g)) {
        if (!m[1] || m[2] === '==' && m[3] === 'std::string::npos') continue; // npos+1 kan starte lesingen på nytt
        const [,a,op,b] = m;
        treff.push({i:m.index+4,fra:a+' '+op+' '+b,til:a+' '+bytt[op]+' '+b});
    }
    if (fil === 'Syn.cpp') {
        for (const [fra,til] of [['dx * dx + dy * dy > n * n','dx * dx + dy * dy >= n * n'],['!Vokser()','Vokser()']])
            if (s.includes(fra)) treff.push({i:s.indexOf(fra),fra,til});
    }
    if (!treff.length) throw Error('Mangler vilkår i ' + fil);
    // Flytt begge stedene like langt. Da kommer alle vilkårene med i løpet av treff.length runder.
    const sted = del=>treff[(Math.floor(del*treff.length/3) + valg%treff.length)%treff.length];
    const valgte = new Set([sted(1),sted(2)]);
    let ut = '', start = 0;
    for (const {i,fra,til} of [...valgte].sort((a,b)=>a.i-b.i)) {
        const nr = feil.length+1, linje = s.slice(0,i).split('\n').length;
        feil.push({nr,navn:fil+':'+linje+' '+fra+' -> '+til,prover:[]});
        ut += s.slice(start,i)+'innlagt::velg<'+nr+'>('+fra+', '+til+')';
        start = i+fra.length;
    }
    fs.writeFileSync(full,maal+'\n#line 1\n'+ut+s.slice(start));
}

function kjor(fil,args,nr=0) {
    return new Promise((ok,nei) => {
        execFile(fil,args,{cwd:mappe,env:{...process.env,GARD_PROVENR:String(nr)},windowsHide:true,
            timeout:900000,maxBuffer:16*1024*1024},(e,ut,logg)=>{
            if (e && (!nr || e.killed || (!e.signal && typeof e.code !== 'number')))
                return nei(Error([fil,e.message.slice(0,240),ut.slice(-500),logg.slice(-900)].join('\n')));
            ok({logg,status:e ? e.signal || e.code : 0});
        });
    });
}
async function fordel(liste,jobb) {
    const koe = [...liste];
    let feil;
    await Promise.all(Array.from({length:jobber},async()=>{
        while (koe.length && !feil) {
            try { await jobb(koe.shift()); } catch(e) { feil = e; }
        }
    }));
    if (feil) throw feil;
}
function prioritet(f,e) {
    if (e.navn.toLowerCase().startsWith(f.replace('_test.cpp','.cpp:'))) return 0;
    return /^(folk|land|spiller|arbeidsplass|verden|ytelse|stor)_/.test(f) ? 2 : 1;
}
async function hoved() {
    kopier();
    const filer = fs.readdirSync(sti.join(mappe,k)).filter(f=>f.endsWith('.cpp')).sort();
    for (const f of filer) if (!['Klang.cpp','Stemme.cpp','Miks.cpp','Lydbilde.cpp'].includes(f)) endre(f);
    console.log('Valg '+valg);
    if (feil.length < 60) throw Error('For få feil');
    console.log(filer.length+' filer, '+feil.length+' feil');
    const objekt = filer.map(f=>'bygg/'+f+'.o');
    await fordel(filer, f=>kjor(cxx,[...flagg,'-c',k+'/'+f,'-o','bygg/'+f+'.o']));
    const tester = fs.readdirSync(sti.join(mappe,'Tester')).filter(f=>f.endsWith('_test.cpp')).sort();
    tester.sort((a,b)=>Number(b.startsWith('utseende_'))-Number(a.startsWith('utseende_')));
    if (!tester.length) throw Error('Mangler prøver');
    const program = f=>sti.join(mappe,'bygg',f+'.exe');
    const args = f=>f==='lyd_test.cpp' ? [sti.join(mappe,'bygg')] : [];
    await fordel(tester,async f=>{
        await kjor(cxx,[...flagg,'Tester/'+f,...objekt,'-o',program(f)]);
        const {logg} = await kjor(program(f),args(f));
        for (const [,nr] of logg.matchAll(/\[treff=(\d+)\]/g)) feil[Number(nr)-1].prover.push(f);
        console.log('OK '+f);
    });
    await fordel(feil,async e=>{
        for (const f of e.prover.sort((a,b)=>prioritet(a,e)-prioritet(b,e)||a.localeCompare(b))) {
            const {status} = await kjor(program(f),args(f),e.nr);
            if (status) { e.funnet = f+' ('+status+')'; break; }
        }
        console.log(e.nr,e.navn,e.funnet || 'ikke fanget');
    });
    const fri = feil.filter(e=>!e.funnet);
    console.log(tester.length+' prøver, '+(feil.length-fri.length)+' fanget, '+fri.length+' ikke fanget');
    for (const e of fri) console.log(e.navn,e.prover.length ? e.prover.join(', ') : 'ingen forskjell i vilkåret');
}

hoved().catch(e=>{ console.error(e); process.exitCode = 1; }).finally(()=>fs.rmSync(mappe,{recursive:true,force:true}));
