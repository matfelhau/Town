// Prøver liv og død inne i bygda: varsler før døden, varene til den døde, barn som får en verge, matrasjoner, nye om våren, og lagring.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
using namespace gard;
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

static void Vaaren()
{
	for (int voksne : {2, 3, 4, 6})
	{
		Bygd g = Tomt(); for (int i = 0; i < voksne; ++i) Ny(g, "F" + std::to_string(i), 14 + i, 14); g.tikk = 4 * AARSDAGER * DOGN - 1; for (Folk& f : g.folk) f.neste = 0;
		g.Tikk(); KREV(g.Tid() == Aarstid::Vaar && int(g.folk.size()) == voksne + livslop::NyeOmVaaren(voksne) && Antall(g, Hendelse::Kom) == livslop::NyeOmVaaren(voksne), "våren: feil antall nye med " + std::to_string(voksne) + " voksne");
	}
}

int main() { Sulten(); Foreldreloes(); Maaltider(); Matrasjonene(); Nok(); Gammel(); Vaaren(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
