// Prøver liv, død og uvennskap inne i bygda: varsler før døden, varene til den døde, barn som får en verge, mord fra forhistorie til dom, og lagring midt i alt.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <cstdio>
using namespace gard; using namespace gard::stat;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static Bygd Tomt() { Bygd g; g.Start(40, 30); g.NyTing(Slag::Baal, 20, 12); return g; }
static int Antall(const Bygd& g, Hendelse::Slag s) { int n = 0; for (auto& h : g.hendelser) n += h.slag == s; return n; }
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v];
	for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke");
}
static Folk& Ny(Bygd& g, const std::string& navn, int x, int y) { return *g.Finn(g.NyFolk(navn, x, y)); }

static void Sulten()
{
	Bygd g = Tomt(); for (int i = 0; i < 5; ++i) { Folk& f = Ny(g, "F" + std::to_string(i), 16 + i, 14); f.sult = 0; f.doegn.maaltider = 0; }
	const int l = g.NyTing(Slag::Lager, 4, 4, 3, 2); std::map<int, int> varslet; int doede = 0;
	for (int d = 0; d < 8 && g.folk.size() > 3; ++d)
	{
		if (!d) { g.folk[0].vare = VED; g.folk[0].antall = 3; g.laget[VED] = 3; }
		const size_t foer = g.folk.size(); std::vector<int> her; for (auto& f : g.folk) her.push_back(f.id);
		for (int t = 0; t < DOGN; ++t) g.Tikk();
		int naa = 0; for (auto& h : g.hendelser) if (h.slag == Hendelse::Varsel) ++varslet[h.folk]; for (int id : her) if (!g.Finn(id)) { ++naa; KREV(varslet[id] >= 2, "sult: døde uten to varsler"); }
		KREV(naa <= 1 && g.folk.size() == foer - size_t(naa) && Antall(g, Hendelse::Dod) == naa && int(g.graver.size()) == (doede += naa), "sult: høyst én om dagen, og alle får en grav"); KREV(!Antall(g, Hendelse::Dro), "sult: ingen skal dra"); Regnskap(g, "sult"); g.hendelser.clear();
	}
	KREV(doede == 2 && g.graver[0].av == person::Dodsfall::Sult && !g.graver[0].historie.empty(), "sult: skal dø til slutt"); int sorg = 0; for (auto& f : g.folk) for (auto& m : f.person.historie) sorg += m.slag == person::Minne::Dode; (void)sorg;
	g.GiVarer(l, KAAL, 100); for (auto& f : g.folk) f.neste = 0; for (int t = 0; t < 4 * DOGN; ++t) g.Tikk(); KREV(g.folk.size() >= 3 && g.graver.size() == 2, "sult: mat i tide redder resten"); Regnskap(g, "sult etter mat");
}

static void Foreldreloes()
{
	Bygd g = Tomt(); const int a = Ny(g, "Ida", 16, 14).id, b = Ny(g, "Bo", 18, 14).id; for (int i = 0; i < 3; ++i) Ny(g, "F" + std::to_string(i), 20 + i, 14); { Folk& k = Ny(g, "Pip", 17, 14); k.barn = true; k.alder = 3; k.figur = "barn1"; k.mor = a; k.far = b; } const int pip = g.folk.back().id;
	g.Finn(a)->partner = b; g.Finn(b)->partner = a; g.GiVarer(g.NyTing(Slag::Lager, 4, 4, 3, 2), KAAL, 200); g.tikk = DOGN - 1;
	for (int id : {a, b}) { Folk& f = *g.Finn(id); f.liv.sult = livslop::KRITISK; f.sult = 0; f.doegn.sulten = DOGN; f.doegn.maaltider = 0; f.vare = VED; f.antall = 2; g.laget[VED] += 2; g.tikk = g.tikk / DOGN * DOGN + DOGN - 1; g.Tikk(); KREV(!g.Finn(id), "verge: forelderen skulle dø"); Regnskap(g, "død med varer"); if (id == a) KREV(g.Finn(b)->partner == -1 && person::Sorger(g.Finn(b)->person, g.Dag()), "verge: enken sørger"); }
	const Folk* p = g.Finn(pip); KREV(p && p->verge >= 0 && g.Finn(p->verge) && !g.Finn(p->verge)->barn, "verge: barnet skal bli, og få en voksen"); KREV(person::Sorger(p->person, g.Dag()), "verge: barnet sørger");
	const int v = p->verge; g.Finn(v)->liv.kulde = livslop::KRITISK; g.Finn(v)->frost = g.Finn(v)->doegn.kald = tall::KALD_NATT; g.tikk = g.tikk / DOGN * DOGN + DOGN - 1; g.Tikk(); KREV(!g.Finn(v) && g.Finn(pip)->verge != v && g.Finn(pip)->verge >= 0, "verge: får en ny når den første dør");
}

// En død stopper ikke livet for resten: den samme morgenen kan det bli født et barn eller komme en ny
static void Dodsmorgen()
{
	int fodt = 0, kom = 0; for (int i = 0; i < 60; ++i)
	{
		Bygd g = Tomt(); const int a = Ny(g, "Ida", 16, 14).id, b = Ny(g, "Bo", 18, 14).id; for (int k = 0; k < 3; ++k) Ny(g, "F" + std::to_string(k), 20 + k, 14); g.Finn(a)->partner = b; g.Finn(b)->partner = a;
		for (int k = 0; k < 6; ++k) Juks::Sett(g, Slag::Hus, 2 + 5 * k, 20); g.GiVarer(g.NyTing(Slag::Lager, 4, 4, 3, 2), KAAL, 200); for (int t = 0; t < 20 * i; ++t) g.Tikk(); g.tikk = 2 * DOGN - 1; // litt ulik tid først, så terningen ikke er den samme
		Folk& f = g.folk.back(); const int id = f.id; f.liv.sult = livslop::KRITISK; f.sult = 0; f.doegn.sulten = DOGN; f.doegn.maaltider = 0; KREV(g.Sengene() >= 10, "dødsmorgen: ikke nok senger til prøven"); g.hendelser.clear(); g.Tikk();
		KREV(!g.Finn(id) && Antall(g, Hendelse::Dod) == 1, "dødsmorgen: en skulle dø"); fodt += Antall(g, Hendelse::Fodt); kom += Antall(g, Hendelse::Kom); Regnskap(g, "dødsmorgen");
	}
	printf("60 morgener med et dødsfall: %d fødsler og %d innflyttere\n", fodt, kom); KREV(fodt > 0, "dødsmorgen: ingen blir født når noen dør"); KREV(kom > 0, "dødsmorgen: ingen kommer når noen dør");
}

// Slektsboken og statistikken skal ikke vite mer enn bygda: et skjult drap er en savnet person til noen finner graven
static void Skjult(const Bygd& g, const Statistikk& s, int b, int& savnet, int& funnet)
{
	const auto er = [&](const std::vector<livslop::Grav>& v) { return std::any_of(v.begin(), v.end(), [&](const auto& x) { return x.hvem.id == b; }); }; const slekt::Blad* a = s.bok.Finn(b); if (!a) return;
	const std::string t = slekt::Skjebnen(*a, 1); KREV(s.Alt(R_DODE + int(person::Dodsfall::Drap)) == g.dode[int(person::Dodsfall::Drap)], "skjult: statistikken teller et drap ingen vet om");
	if (er(g.savnede)) { ++savnet; KREV(a->skjebne == slekt::Skjebne::Dro && t == "Went missing, year 1", "skjult: boken røper drapet: " + t); for (const auto& l : a->liv) KREV(slekt::Tekst(l).find("urder") == std::string::npos, "skjult: livshistorien røper drapet"); }
	if (er(g.graver)) { funnet += savnet > 0; KREV(a->skjebne == slekt::Skjebne::Dod && t.find("Was murdered") == 0, "skjult: boken rettes ikke når graven kommer: " + t); KREV(std::none_of(a->liv.begin(), a->liv.end(), [](const auto& l) { return l.slag == slekt::Linje::Dro; }), "skjult: den døde står fortsatt som savnet"); }
}

static void Mord()
{
	int skjulte = 0, funne = 0;
	int mord = 0, savnet = 0, domt = 0, varsel = 0, forvist = 0; for (uint32_t fro = 0; fro < 40; ++fro)
	{
		Bygd g; g.NyDal(fro + 1); const int bx = g.folk[0].x, by = g.folk[0].y; for (int i = 0; i < 2; ++i) g.NyFolk("G" + std::to_string(i), bx, by); for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { g.GiVarer(id, KAAL, 100); g.GiVarer(id, VED, 100); break; }
		const int a = g.folk[0].id, b = g.folk[1].id; { const int k = g.NyFolk("Pip", bx, by); Folk& f = *g.Finn(k); f.barn = true; f.alder = 0; f.figur = "barn1"; f.mor = a; f.verge = -1; } const int pip = g.folk.back().id; person::Endre(g.folk[0].person, b, g.folk[1].navn, -95, person::Aarsak::Sjalusi, 1);
		Statistikk s; s.Start(g, g.teller); int skjult = 0, funnet = 0; bool nag = false, varslet = false; // ses hver dag, for bygda husker bare de siste hundre hendelsene
		for (int d = 0; d < 34; ++d)
		{
			if (Folk *x = g.Finn(a), *y = g.Finn(b); x && y) { x->person.kjente[b].tall = std::min(x->person.kjente[b].tall, -95); x->sult = y->sult = tall::METT; if (d < 25) x->naer[b] = NATT; }
			for (int t = 0; t < DOGN; ++t) { if (t % 100 == 0) for (Folk& f : g.folk) { f.sult = std::max(f.sult, 9000); if (d < 25 && f.id == a) f.naer[b] = NATT; if (d < 25 && fro % 2 && f.id == b) f.saaNoen = -DOGN; } g.Tikk(); s.Folg(g, g.teller); }
			Skjult(g, s, b, skjult, funnet); for (auto& h : g.hendelser) { nag |= h.slag == Hendelse::Nytt && h.tekst.find("holds a grudge") != std::string::npos; varslet |= h.slag == Hendelse::Nytt && h.tekst.find("could do something terrible to") != std::string::npos; }
			for (Folk& f : g.folk) { f.liv = {}; if (f.id == pip) f.alder = 0; } // Pip er barn hele tiden
			if (fro == 3 && d % 4 == 1) { Bygd k; const std::string s = g.Lagre(); KREV(k.Last(s) && k.Lagre() == s, "lagring: noe ble borte"); for (int t = 0; t < DOGN; ++t) k.Tikk(); Bygd m; m.Last(s); for (int t = 0; t < DOGN; ++t) m.Tikk(); KREV(k.Lagre() == m.Lagre(), "lagring: går annerledes etter lasting"); }
		}
		varsel += varslet; skjulte += skjult > 0; funne += funnet > 0; KREV(s.Alt(R_OPPKLART) == g.feider[int(feide::Hendelse::Avslort)] && s.Alt(R_DRAPSFORSOK) == g.feider[int(feide::Hendelse::Angrep)] && s.Alt(R_UOPPKLART) == g.feider[int(feide::Hendelse::Uoppklart)], "tall: oppklarte saker");
		for (auto& h : g.hendelser) if (h.slag == Hendelse::Nytt) { const auto har = [&](const char* o) { return h.tekst.find(o) != std::string::npos; }; KREV(h.alvor == 2 || !(har("something terrible") || har(" attacked ") || har("murder")), "alvor: noe som haster, er meldt som en vanlig nyhet: " + h.tekst); KREV(!har("no longer hates") || !h.alvor, "alvor: godt nytt er ikke et varsel"); }
		for (auto& h : g.hendelser) { savnet += h.tekst.find("did not come home") != std::string::npos; domt += h.tekst.find("The town") == 0; }
		{ bool sendt = false, fulgte = false; for (auto& h : g.hendelser) { sendt |= h.slag == Hendelse::Dro && h.folk == a; fulgte |= h.slag == Hendelse::Dro && h.folk == pip; } forvist += sendt; if (sendt || g.Finn(a)) KREV(sendt == fulgte, "forvist: barnet skal dra med den siste forelderen, og ellers bli"); }
		bool dro = false; for (auto& h : g.hendelser) dro |= h.slag == Hendelse::Dro && h.folk == b; // sendt bort for noe annet
		if (!g.Finn(b) && !dro) { ++mord; KREV(nag, "mord: uten forhistorie"); int graver = 0; for (const auto* v : {&g.graver, &g.savnede}) for (auto& x : *v) if (x.hvem.id == b) { ++graver; KREV(x.av == person::Dodsfall::Drap, "mord: graven sier hva som skjedde"); } KREV(graver == 1, "mord: skal få en grav"); long long n = 0; for (long long x : g.dode) n += x; KREV(n == (long long)(g.graver.size()) && Antall(g, Hendelse::Dod) == int(g.graver.size()) && g.feider[int(feide::Hendelse::Nag)] > 0, "tall: statistikken skal stemme"); }
	}
	printf("I 40 bygder der én hater en annen: %d mord, %d savnet først, %d dommer eller tanker fra bygda, %d sendt bort\n", mord, savnet, domt, forvist); KREV(skjulte > 0 && funne > 0, "skjult: ble ikke prøvd"); printf("%d skjulte drap, %d av dem funnet senere\n", skjulte, funne); KREV(forvist > 0, "forvist: ingen ble sendt bort, så det ble ikke prøvd"); KREV(mord > 4 && savnet > 0 && domt > 0 && varsel >= mord, "mord: skal kunne skje i bygda");
}

static void Maaltider()
{
	Bygd g = Tomt(); for (int i = 0; i < 3; ++i) Ny(g, "F" + std::to_string(i), 16 + i, 14).doegn.maaltider = 0; g.GiVarer(g.NyTing(Slag::Lager, 14, 10, 3, 2), KAAL, 100);
	for (int t = 0; t < NATT; ++t) g.Tikk(); int n = 0, spiser = 0; for (Folk& f : g.folk) { KREV(f.doegn.maaltider > 0, "måltider: teller ikke"); n += f.doegn.maaltider; spiser += f.plan.gjor == Gjor::Spis && f.plan.begynt; } KREV(n + spiser == g.brukt[KAAL], "måltider: skal være det samme som ble spist");
	// ett måltid om dagen er nok til at ingen blir verre
	for (Folk& f : g.folk) { f.doegn.sulten = DOGN; f.liv.sult = 1; } g.tikk = DOGN - 1; g.Tikk(); for (Folk& f : g.folk) KREV(f.liv.sult == 1 && !f.doegn.maaltider && f.doegn.sulten <= 1, "måltider: ett måltid skal holde sulten i ro, og telleren begynne på nytt");
}

static void Matrasjonene()
{
	using rasjon::Porsjon; int spist[3] = {}, barnet[3] = {};
	for (Porsjon p : {Porsjon::Full, Porsjon::Halv, Porsjon::BarnaForst})
	{
		Bygd g = Tomt(); for (int i = 0; i < 6; ++i) Ny(g, "F" + std::to_string(i), 14 + i, 14); { Folk& k = Ny(g, "Pip", 17, 13); k.barn = true; k.alder = 0; k.figur = "barn1"; k.mor = g.folk[0].id; } const int pip = g.folk.back().id;
		const int l = g.NyTing(Slag::Lager, 14, 10, 3, 2); g.GiVarer(l, KAAL, p == Porsjon::BarnaForst ? 8 : 100); KREV(p == Porsjon::Full || g.VelgPorsjon(p), "rasjon: skal kunne velges"); KREV(p == Porsjon::Full || !g.VelgPorsjon(Porsjon::Full), "rasjon: bare ett valg om dagen");
		const auto har = [&] { for (auto& x : g.Grunner(g.folk[0])) if (const auto h = rasjon::Humor(g.porsjon, false, true, g.Dag()); x.tekst == h.tekst && x.poeng == h.poeng) return true; return false; }; KREV(har() == (p != Porsjon::Full), "rasjon: skal merkes på humøret");
		for (int d = 0; d < 4; ++d) { for (int t = 0; t < DOGN - 1; ++t) { g.porsjon.nok = 0; g.Tikk(); } /* porsjonen skal vare, selv om det er nok mat */ if (!d) barnet[int(p)] += g.Finn(pip) ? g.Finn(pip)->doegn.maaltider : 0; for (Folk& f : g.folk) if (p == Porsjon::Halv) KREV(f.doegn.maaltider >= 1 && f.doegn.maaltider <= rasjon::Maaltider(p, f.barn, f.id, g.Dag()), "rasjon: ett måltid til alle, og ikke mer enn porsjonen"); g.Tikk(); Regnskap(g, "rasjon"); }
		spist[int(p)] = int(g.brukt[KAAL]);
		{ Bygd k; const std::string s = g.Lagre(); KREV(k.Last(s) && k.Lagre() == s && k.porsjon == g.porsjon, "rasjon: lagring"); }
		if (p == Porsjon::Halv) { g.GiVarer(l, KAAL, 50); Folk& f = g.folk[1]; f.sult = 0; f.doegn.maaltider = 9; const int id = f.id; KREV(g.GiOrdre(id, behov::Ordre::Spis), "rasjon: spilleren kan gi en ekstra mat"); const long long foer = g.brukt[KAAL]; for (int t = 0; t < 3600 && g.Finn(id)->doegn.maaltider == 9; ++t) g.Tikk(); KREV(g.brukt[KAAL] > foer && g.Finn(id)->doegn.maaltider == 10, "rasjon: ordren skal gå foran porsjonen"); }
	}
	printf("Fire dager: %d måltider med full porsjon, %d med halv. Med åtte måltider til sju fikk barnet %d den første dagen når barna kom først\n", spist[0], spist[1], barnet[2]); KREV(spist[1] < spist[0] * 3 / 4, "rasjon: halv porsjon skal spare mat"); KREV(barnet[2] >= 1, "rasjon: de voksne tok det barnet trengte");
	Bygd g = Tomt(); g.tikk = (4 * AARSDAGER - 1) * DOGN; KREV(g.Tid() == Aarstid::Vinter && g.Matbod().tilVaar == 1, "rasjon: dager til våren");
	// to dager før vinteren sies det fra hvis maten ikke rekker til våren, og det foreslås en porsjon som rekker. Dagen før det er for tidlig
	for (int v = 0; v < 3; ++v)
	{
		Bygd h = Tomt(); h.vanskelighet = Vanskelighet(v); h.tikk = (4 * AARSDAGER - h.Vinterdager() - rasjon::VARSEL) * DOGN; const int l = h.NyTing(Slag::Lager, 14, 10, 3, 2); for (const char* n : {"Bo", "Ida", "Tor", "Liv"}) h.NyFolk(n, 20, 14);
		rasjon::Bygda b = h.Matbod(); KREV(h.Tid() != Aarstid::Vinter && h.DagerTilVinter() == rasjon::VARSEL && b.tilVaar == rasjon::VARSEL + h.Vinterdager() && b.overVinter == b.tilVaar, "rasjon: varselet før vinteren");
		const int dagen = (b.voksne * rasjon::Behov(Porsjon::Full, false) + b.barn * rasjon::Behov(Porsjon::Full, true) + 1) / 2; h.GiVarer(l, KAAL, dagen * b.tilVaar - 1); b = h.Matbod();
		KREV(rasjon::Raadet(h.porsjon, b) == rasjon::Raad::Spar && rasjon::DagerMat(rasjon::Forslag(b), b) >= b.tilVaar, "rasjon: rådet kommer før vinteren"); h.GiVarer(l, KAAL, 1); KREV(rasjon::Raadet(h.porsjon, h.Matbod()) == rasjon::Raad::Ingen, "rasjon: maten rekker akkurat");
		h.tikk -= DOGN; KREV(!h.Matbod().tilVaar && h.Matbod().overVinter == rasjon::VARSEL + 1 + h.Vinterdager(), "rasjon: for tidlig å si fra");
	}
}

// Bygda går selv tilbake til fulle måltider, og sier fra når nesten ingen skaffer mat
static void Nok()
{
	using rasjon::Porsjon; const auto teller = [](Bygd& g, const std::string& s) { int n = 0; for (auto& h : g.hendelser) n += h.slag == Hendelse::Nytt && h.tekst == s; return n; };
	const std::string FULLT = "There is enough food. Everyone gets full meals again", INGEN = "Nobody is making food", EN = "Only one person is making food";
	for (Porsjon p : {Porsjon::Halv, Porsjon::BarnaForst})
	{
		Bygd g = Tomt(); for (int i = 0; i < 6; ++i) { Ny(g, "F" + std::to_string(i), 16 + i, 14); g.folk.back().barn = i == 5; } g.GiVarer(g.NyTing(Slag::Lager, 14, 10, 3, 2), KAAL, 24); KREV(g.VelgPorsjon(p), "nok: skal kunne velges");
		for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(g.porsjon.valg == p && !teller(g, FULLT), "nok: ikke mens det er lite"); g.GiVarer(g.Alle(Slag::Lager)[0], KAAL, 126);
		for (int t = 0; t < DOGN - 700; ++t) g.Tikk(); KREV(g.porsjon.valg == p && g.porsjon.nok > 0, "nok: først etter en hel dag"); { Bygd k; KREV(k.Last(g.Lagre()), "nok: lagring"); for (Bygd* x : {&g, &k}) for (int t = 0; t < 1400; ++t) x->Tikk(); KREV(k.Lagre() == g.Lagre(), "nok: likt etter lasting"); }
		KREV(g.porsjon.valg == Porsjon::Full && teller(g, FULLT) == 1, "nok: tilbake, og én beskjed"); for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(g.porsjon.valg == Porsjon::Full && teller(g, FULLT) == 1, "nok: hopper fram og tilbake"); Regnskap(g, "nok");
	}
	Bygd g = Tomt(); for (int i = 0; i < 6; ++i) Ny(g, "F" + std::to_string(i), 16 + i, 14); const int l = g.NyTing(Slag::Lager, 14, 10, 3, 2); g.GiVarer(l, KAAL, 60);
	KREV(g.Matvarsel() == INGEN, "matvarsel: ingen"); for (int t = 0; t < DOGN / 2; ++t) g.Tikk(); KREV(!teller(g, INGEN), "matvarsel: ikke før spilleren har rukket å gi jobber"); for (int t = 0; t < DOGN / 2; ++t) g.Tikk(); KREV(teller(g, INGEN) == 1 && g.Mat() > 0, "matvarsel: den første dagen, mens det er mat igjen"); for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(teller(g, INGEN) == 2, "matvarsel: én gang om dagen");
	g.folk[0].jobb = Jobb::Dyrk; KREV(g.Matvarsel() == EN && g.Matfolk() == 1, "matvarsel: én av seks er for lite"); g.folk[1].jobb = Jobb::Sank; KREV(g.Matvarsel().empty() && g.Matfolk() == 2, "matvarsel: to av seks holder"); g.folk[2].barn = true; g.folk[2].jobb = Jobb::Fiske; KREV(g.Matfolk() == 2, "matvarsel: barn teller ikke");
	g.tikk = (4 * AARSDAGER - 1) * DOGN; KREV(!g.Matfolk() && g.Matvarsel() == INGEN, "matvarsel: åkeren gir ingenting om vinteren"); g.folk[0].jobb = g.folk[1].jobb = Jobb::Ingen; g.GiVarer(l, KAAL, 90); KREV(g.Matvarsel().empty(), "matvarsel: ikke når det er nok mat"); KREV(Bygd().Matvarsel().empty(), "matvarsel: tom bygd");
}

static void Gammel()
{
	Bygd g = Tomt(); const int a = Ny(g, "Ida", 16, 14).id, b = Ny(g, "Bo", 18, 14).id; g.GiVarer(g.NyTing(Slag::Lager, 14, 10, 3, 2), KAAL, 100); g.Finn(a)->alder = familie::ALDER_GAMMEL - 2; g.Finn(b)->alder = familie::ALDER_VOKSEN;
	for (int d = 0; d < 2; ++d) { KREV(!g.Finn(a)->gammel, "alder: gammel for tidlig"); for (int t = 0; t < DOGN; ++t) g.Tikk(); } KREV(g.Finn(a)->gammel && !g.Finn(b)->gammel, "alder: den som blir gammel i bygda, skal regnes som gammel");
}

// Etter to år står bare det viktigste igjen på graven, men statistikken har fortsatt hele livet
static void Gammelgrav()
{
	Bygd g = Tomt(); for (int i = 0; i < 6; ++i) Ny(g, "F" + std::to_string(i), 14 + i, 14); g.GiVarer(g.NyTing(Slag::Lager, 14, 10, 3, 2), KAAL, 100); const int id = g.folk[0].id; { person::Person& p = g.folk[0].person; p.historie.clear(); person::Husk(p, person::Minne::Kom, 0); for (int i = 0; i < 9; ++i) person::Husk(p, person::Minne::Uvenn, i, "Bo"); person::Husk(p, person::Minne::Barn, 1, "Pip"); }
	Statistikk s; s.Start(g, g.teller); g.folk[0].liv.kulde = livslop::KRITISK; g.folk[0].frost = g.folk[0].doegn.kald = tall::KALD_NATT; g.tikk = DOGN - 1; g.Tikk(); s.Folg(g, g.teller); KREV(!g.Finn(id) && g.graver.size() == 1, "gammel grav: ingen døde"); if (g.graver.empty()) return;
	const size_t hele = g.graver[0].historie.size(), boken = s.bok.Finn(id)->liv.size(); KREV(hele > 9, "gammel grav: ny grav har alt"); const auto dager = [&](int n) { for (int t = 0; t < n * DOGN; ++t) { if (t % 500 == 0) for (Folk& f : g.folk) { f.sult = tall::METT; f.liv = {}; } g.Tikk(); s.Folg(g, g.teller); } };
	dager(2 * AARSDAGER * 4 - 2); KREV(g.graver[0].historie.size() == hele, "gammel grav: for tidlig"); dager(4); const auto& h = g.graver[0].historie; KREV(h.size() == 3 && h[0].slag == person::Minne::Kom && std::any_of(h.begin(), h.end(), [](const auto& m) { return m.slag == person::Minne::Barn; }), "gammel grav: det viktigste skal stå"); KREV(s.bok.Finn(id)->liv.size() == boken, "gammel grav: slektsboken mistet noe");
}

static void Vaaren()
{
	for (int voksne : {2, 3, 4, 6})
	{
		Bygd g = Tomt(); for (int i = 0; i < voksne; ++i) Ny(g, "F" + std::to_string(i), 14 + i, 14); g.tikk = 4 * AARSDAGER * DOGN - 1; for (Folk& f : g.folk) f.neste = 0;
		g.Tikk(); KREV(g.Tid() == Aarstid::Vaar && int(g.folk.size()) == voksne + livslop::NyeOmVaaren(voksne) && Antall(g, Hendelse::Kom) == livslop::NyeOmVaaren(voksne), "våren: feil antall nye med " + std::to_string(voksne) + " voksne");
	}
}

// Den skyldige drar på handel rett etter drapet, og kommer hjem igjen
static void Paareise()
{
	int proevd = 0; for (uint32_t fro = 1; fro <= 12; ++fro) for (const Juks::Drap slag : {Juks::Drap::Kjent, Juks::Drap::Ukjent})
	{
		Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, fro); const int by = Juks::NaermesteBy(g); int id = -1, o = -1; for (const Folk& f : g.folk) if (!f.barn && !f.gammel && f.partner < 0 && id < 0 && (o = Juks::Offer(g, f.id)) >= 0) id = f.id;
		if (id < 0 || by < 0 || !Juks::Allier(g, by) || !Juks::Drep(g, id, o, slag)) continue;
		const auto i = std::find_if(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == id; }); if (i == g.folk.end()) continue;
		int fiende = -1; for (Folk& f : g.folk) if (!f.barn && f.id != id) { fiende = f.id; break; } g.uvenner.feider.push_back({fiende, id, person::Trussel::Hat, 4, {0, g.Dag(), g.Dag(), 0}}); { person::Bekjent& k = g.Finn(fiende)->person.kjente[id]; k.tall = -95; k.nivaa = person::Forhold::Fiende; k.navn = i->navn; k.hat = 5; k.aarsak = person::Aarsak::Sjalusi; }
		// alle andre er opptatt, så det er den skyldige som går
		int gods[nabo::GODS] = {}; gods[nabo::Ved] = 4; Juks::Ved(g, 5); byskjerm::Svar w; w.hva = byskjerm::Svar::Sendt; w.by = by; w.flokk = g.utland.nesteFlokk; w.folk = 1; std::copy_n(gods, int(nabo::GODS), w.tar); for (Folk& f : g.folk) if (f.id != id && !f.barn) f.jobb = Jobb::Fiske; g.Finn(id)->jobb = Jobb::Ingen;
		if (!nabo::Handle(g.utland, g.Vi(), by, gods, 1, nabo::Mat)) continue; g.Gjennomfor(w); if (!g.Borte(id)) continue;
		++proevd; const std::string hvor = "reise: land " + std::to_string(fro); bool hjem = false; for (int d = 0; d < 6 && !hjem; ++d)
		{
			const int dag = g.Dag(); while (g.Dag() == dag) g.Tikk(); hjem = !g.Borte(id); if (hjem) break;
			KREV(g.uvenner.saker.size() == 1 && g.uvenner.gamle.empty(), hvor + ": saken ble lagt bort mens den skyldige var på reise"); KREV(std::any_of(g.uvenner.feider.begin(), g.uvenner.feider.end(), [&](const feide::Feiden& x) { return x.fra == fiende && x.mot == id; }) || !g.Finn(fiende), hvor + ": fiendskapet ble glemt"); Bygd k; const std::string l = g.Lagre(); KREV(k.Last(l) && k.Lagre() == l, hvor + ": lagringen");
		}
	}
	KREV(proevd >= 8, "reise: for få bygder å prøve i, " + std::to_string(proevd));
}

// En bygd fra før folk begynte å merke noe ved de farlige (DRAP versjon 1), åpnes og er den samme
static void GammelDrap()
{
	Bygd g, k; g.NyVerden(7919); for (int i = 0; i < 2 * DOGN; ++i) g.Tikk(); for (int s = 0; s < feide::Hendelse::Uro; ++s) g.feider[s] = s + 1; g.feider[feide::Hendelse::Uro] = 0; const std::string ny = g.Lagre(), merke = "DEL DRAP 2 "; const size_t p = ny.find(merke), a = p + merke.size(), b = ny.find(' ', a); KREV(p != std::string::npos, "gammel lagring: fant ikke delen"); if (p == std::string::npos) return;
	const size_t n = std::stoul(ny.substr(a, b - a)); std::string del = ny.substr(b + 1, n); del.resize(del.find_last_of(' ', del.size() - 2) + 1); std::string u = ny.substr(0, p) + "DEL DRAP 1 " + std::to_string(del.size()) + ' ' + del + ny.substr(b + 1 + n);
	u.resize(u.rfind("SUM ")); uint64_t h = 1469598103934665603ull; for (const char c : u) { h ^= uint8_t(c); h *= 1099511628211ull; } u += "SUM " + std::to_string(h) + " KNAUS SLUTT"; // kontrollsummen må stemme
	KREV(k.Last(u) && k.Lagre() == ny, "gammel lagring: skal åpnes, og bli den samme bygda");
}

int main() { GammelDrap(); Paareise(); Sulten(); Foreldreloes(); Dodsmorgen(); Maaltider(); Matrasjonene(); Nok(); Gammel(); Gammelgrav(); Vaaren(); Mord(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
