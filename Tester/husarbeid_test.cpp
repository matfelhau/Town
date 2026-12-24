// Prøver husene i bygda: å bygge ut, angre, reparere og holde av ved, at gamle bygder får husene sine som før, og at ingen varer forsvinner.
// Hva hver del koster og gir, prøves i husbygg_test. Kjøres fra prosjektroten.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <sstream>
using namespace gard; using husbygg::Del; using husbygg::Feil;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

// Regnskapet stemmer, hvert hus har én oppføring, og rutene på kartet er de huset dekker
static void Hel(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; std::vector<int> dekker(size_t(g.B) * g.H);
	for (auto& [id, t] : g.ting)
	{
		for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; KREV(t.varer[v] >= 0, hvor + ": mindre enn ingenting"); }
		for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { KREV(x >= 0 && x < g.B && !dekker[size_t(y) * g.B + x], hvor + ": to ting på samme rute"); dekker[size_t(y) * g.B + x] = id; }
		if (t.slag != Slag::Hus) continue;
		KREV(g.hus.count(id), hvor + ": et hus mangler oppføring"); const auto& h = g.Huset(id); const auto r = husbygg::Plass(h, h.bygger, 0, 0); KREV(t.b == husbygg::HUS_B + husbygg::ROM_B * (h.hoyre + h.venstre) + r.b, hvor + ": huset har feil bredde"); if (!g.Bygges(t)) KREV(!t.sum(), hvor + ": varer i et ferdig hus");
	}
	for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall;
	for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke for vare " + std::to_string(v));
	for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) { const Ting* t = g.Paa(x, y); KREV((t ? t->id : 0) == dekker[size_t(y) * g.B + x], hvor + ": kartet viser noe annet enn det som står der"); if (t && t->slag == Slag::Hus) KREV(!g.Fri(x, y), hvor + ": man kan gå gjennom huset"); if (!t) KREV(g.Fri(x, y) == !g.Vann(x, y), hvor + ": en tom rute er stengt"); }
	for (auto& [id, h] : g.hus) { const auto t = g.ting.find(id); KREV(t != g.ting.end() && (t->second.slag == Slag::Hus || t->second.slag == Slag::Tomt), hvor + ": et hus som er borte"); }
}
static bool Lik(const Bygd& g) { const std::string s = g.Lagre(); Bygd k; return k.Last(s) && k.Lagre() == s; }
static std::string Fil(const char* navn) { std::ifstream i(std::string("Tester/lagringer/") + navn, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }

struct Prove { Bygd g; int lager = 0, hus = 0, bygger = 0; };
static void Uovd(Bygd& g) { for (Folk& f : g.folk) { f.person.ferdighet[int(person::Fag::Bygg)] = 0; Bygd::Vis(f); } } // ingen kan bygge, så de rekker ikke å lære å spare materialer. Da kan prisen regnes ut. Sparingen prøves i bonus_test
static Prove Lag(int ved = 100, int stein = 100)
{
	Prove p; Bygd& g = p.g; g.Start(40, 24); g.NyTing(Slag::Baal, 18, 14); p.lager = g.NyTing(Slag::Lager, 20, 9, 3, 2); g.GiVarer(p.lager, VED, ved); g.GiVarer(p.lager, STEIN, stein); g.GiVarer(p.lager, KAAL, 140);
	p.hus = g.NyTing(Slag::Hus, 12, 6, 4, 3); g.hus[p.hus] = husbygg::Nytt(0); p.bygger = g.NyFolk("Ida", 17, 12); Uovd(g); g.GiJobb(p.bygger, Jobb::Bygg); return p;
}
static void Kjor(Bygd& g, int tikk, const std::string& hvor) { for (int i = 0; i < tikk; ++i) { g.Tikk(); if (i % 50 == 0) Hel(g, hvor); } Hel(g, hvor); }
static int Meldt(const Bygd& g, Hendelse::Slag s) { int n = 0; for (auto& h : g.hendelser) n += h.slag == s; return n; }
static void TilDag(Bygd& g, int dag) { while (g.Dag() < dag) g.Tikk(); }

static void Utbygging()
{
	{ // et nytt hus er lite, og får to senger til med hvert rom
		Bygd g = Lag().g; const int id = g.Bygg(Slag::Hus, 26, 6); KREV(id > 0 && g.Trengs(g.ting[id]).ved == husbygg::HUS_VED && g.ting[id].arbeid == husbygg::ARBEID_HUS, "nytt: feil pris"); Kjor(g, 3500, "nytt"); KREV(g.ting[id].slag == Slag::Hus && husbygg::Senger(g.Huset(id)) == husbygg::SENGER, "nytt: huset er ikke ferdig med to senger"); KREV(g.brukt[VED] == husbygg::HUS_VED && g.brukt[STEIN] == husbygg::HUS_STEIN, "nytt: feil forbruk");
	}
	for (Del d : {Del::RomHoyre, Del::RomVenstre, Del::Etasje, Del::Puss, Del::Stein})
	{
		const std::string hvor = "utbygging " + std::to_string(int(d)); Prove p = Lag(); Bygd& g = p.g; const auto k = husbygg::Koster(g.Huset(p.hus), d); const int senger = g.Sengene(); const bool rom = d == Del::RomHoyre || d == Del::RomVenstre;
		KREV(g.HindringUt(p.hus, d) == Feil::Ingen && g.ByggUt(p.hus, d), hvor + ": skulle gått"); Hel(g, hvor); const Ting t = g.ting[p.hus];
		KREV(t.b == (rom ? 6 : 4) && t.x == (d == Del::RomVenstre ? 10 : 12), hvor + ": plassen skal tas med en gang"); KREV(g.Sengene() == senger, hvor + ": sengene skal ikke komme før det er ferdig"); KREV(g.JobbPaa(13, 7) == Jobb::Bygg, hvor + ": skal kunne sette folk på huset"); KREV(g.HindringUt(p.hus, Del::Etasje) == Feil::Opptatt && !g.ByggUt(p.hus, Del::Etasje), hvor + ": én ting om gangen");
		g.hendelser.clear(); for (int i = 0; i < 3 * DOGN && g.Bygges(g.ting[p.hus]); ++i) { g.Tikk(); if (i % 100 == 0) { Hel(g, hvor); Uovd(g); } if (i % 900 == 0) KREV(Lik(g), hvor + ": lagringen ble endret underveis"); }
		Hel(g, hvor); KREV(!g.Bygges(g.ting[p.hus]) && Meldt(g, Hendelse::Utbygd) == 1, hvor + ": ble ikke ferdig, eller ble ikke meldt én gang"); KREV(g.brukt[VED] == k.ved && g.brukt[STEIN] == k.stein && g.byggved == k.ved, hvor + ": feil forbruk"); KREV(g.Sengene() == senger + (rom || d == Del::Etasje ? 2 : 0), hvor + ": feil antall senger"); KREV(g.JobbPaa(13, 7) == Jobb::Ingen, hvor + ": ingen jobb i et ferdig hus");
	}
	{ // lagret midt i arbeidet går det videre på samme måte
		Prove p = Lag(); p.g.ByggUt(p.hus, Del::RomVenstre); for (int i = 0; i < 1000; ++i) p.g.Tikk(); Bygd k; KREV(k.Last(p.g.Lagre()), "midt i: kan ikke lastes"); KREV(k.Huset(p.hus) == p.g.Huset(p.hus) && k.Huset(p.hus).igjen > 0 && k.Huset(p.hus).igjen < husbygg::ARBEID_ROM, "midt i: arbeidet er ikke kommet i gang, eller ble borte"); for (int i = 0; i < DOGN; ++i) { p.g.Tikk(); k.Tikk(); } KREV(k.Lagre() == p.g.Lagre(), "midt i: går annerledes etter lasting");
	}
	{ // høyst fire bygger på samme hus, og flere blir fortere ferdig
		int brukt[2] = {}; for (int mange : {0, 1}) { Prove p = Lag(); if (mange) for (int i = 0; i < 6; ++i) p.g.GiJobb(p.g.NyFolk("Jo" + std::string(1, char('a' + i)), 16 + i, 13), Jobb::Bygg); for (Folk& f : p.g.folk) { f.person = person::Person(); Bygd::Vis(f); } /* alle er like flinke, så bare antallet teller */ p.g.ByggUt(p.hus, Del::Etasje); int flest = 0; while (p.g.Bygges(p.g.ting[p.hus]) && brukt[mange] < 3 * DOGN) { p.g.Tikk(); ++brukt[mange]; int n = 0; for (auto& f : p.g.folk) n += f.plan.gjor == Gjor::Arbeid && f.plan.maal == p.hus && (mange || f.jobb == Jobb::Bygg); /* en ledig hjelper til av seg selv */ flest = std::max(flest, n); } KREV(flest == (mange ? husbygg::BYGGERE : 1), "byggere: " + std::to_string(flest) + " på samme hus"); } KREV(brukt[1] * 2 < brukt[0], "byggere: flere skal gå mye fortere");
	}
}

static void Angre()
{
	for (Del d : {Del::RomHoyre, Del::RomVenstre, Del::Etasje}) for (int etter : {0, 60, 300, 1000})
	{
		const std::string hvor = "angre " + std::to_string(int(d)) + " etter " + std::to_string(etter); Prove p = Lag(); Bygd& g = p.g; const Ting foer = g.ting[p.hus]; const auto hus = g.Huset(p.hus); KREV(!g.StansUt(p.hus), hvor + ": ingenting å angre"); g.ByggUt(p.hus, d); for (int i = 0; i < etter; ++i) g.Tikk();
		KREV(g.StansUt(p.hus), hvor + ": skulle gått"); Hel(g, hvor); KREV(g.ting[p.hus].x == foer.x && g.ting[p.hus].b == foer.b && g.Huset(p.hus) == hus, hvor + ": huset er ikke som før"); KREV(!g.brukt[VED] && !g.brukt[STEIN], hvor + ": materialer ble borte"); KREV(g.Fri(16, 7) && g.Fri(11, 7), hvor + ": plassen ble ikke fri"); for (auto& f : g.folk) KREV(f.tilTomt != p.hus && f.plan.maal != p.hus, hvor + ": noen bygger videre");
		Kjor(g, 1500, hvor); KREV(g.ByggUt(p.hus, d), hvor + ": skal kunne begynne på nytt");
	}
}

static void Plassen()
{
	{ Prove p = Lag(); p.g.NyTing(Slag::Tre, 17, 7); KREV(p.g.HindringUt(p.hus, Del::RomHoyre) == Feil::IngenPlass && !p.g.ByggUt(p.hus, Del::RomHoyre) && p.g.ting[p.hus].b == 4, "plass: et tre står i veien"); KREV(p.g.HindringUt(p.hus, Del::RomVenstre) == Feil::Ingen, "plass: den andre siden er fri"); }
	{ Prove p = Lag(); p.g.NyTing(Slag::Spire, 17, 7); KREV(p.g.ByggUt(p.hus, Del::RomHoyre), "plass: en stubbe skal bort"); Hel(p.g, "stubbe"); }
	{ Prove p = Lag(); const int kant = p.g.NyTing(Slag::Hus, 0, 2, 4, 3), ost = p.g.NyTing(Slag::Hus, 36, 2, 4, 3); KREV(p.g.HindringUt(kant, Del::RomVenstre) == Feil::IngenPlass && p.g.HindringUt(ost, Del::RomHoyre) == Feil::IngenPlass, "plass: utenfor kartet"); KREV(p.g.HindringUt(kant, Del::Etasje) == Feil::Ingen, "plass: en etasje trenger ingen plass"); KREV(p.g.HindringUt(p.lager, Del::Etasje) != Feil::Ingen && p.g.HindringUt(99999, Del::Etasje) != Feil::Ingen, "plass: bare hus kan bygges ut"); }
	{ // en smal passasje mellom huset og vannet: rommet ville stengt noen ute
		Bygd g; g.Start(30, 12);
		for (int y = 0; y < 12; ++y) for (int x = 0; x < 30; ++x) g.vann[size_t(y) * 30 + x] = y < 2 || y >= 8 || (x >= 18 && y < 5); // nord for huset er det åpent, og veien østover går langs sørsiden
		g.NyTing(Slag::Baal, 3, 5); g.NyTing(Slag::Lager, 5, 4, 3, 2); const int id = g.NyTing(Slag::Hus, 12, 5, 4, 3); g.NyFolk("Bo", 4, 6); g.NyFolk("Ned", 25, 6);
		KREV(g.HindringUt(id, Del::RomHoyre) == Feil::Stenger && !g.ByggUt(id, Del::RomHoyre), "plass: rommet ville stengt Ned ute"); KREV(g.HindringUt(id, Del::RomVenstre) == Feil::Ingen, "plass: på den andre siden stenger det ingen");
	}
	{ Prove p = Lag(); Folk& f = p.g.folk[0]; f.x = f.tx = 17; f.y = f.ty = 7; KREV(p.g.ByggUt(p.hus, Del::RomHoyre), "plass: folk går unna"); p.g.Tikk(); const Folk& q = p.g.folk[0]; KREV(p.g.Fri(q.x, q.y), "plass: noen ble stående inne i rommet"); }
}

static void Slitasje()
{
	for (bool bygger : {true, false})
	{
		const std::string hvor = bygger ? "slitasje med bygger" : "slitasje uten"; Prove p = Lag(); Bygd& g = p.g; if (!bygger) g.GiJobb(p.bygger, Jobb::Ingen); g.hus[p.hus].slitt = husbygg::SLITT - 10; TilDag(g, 2); KREV(Meldt(g, Hendelse::Slitt) == 1 && !Meldt(g, Hendelse::Lekk), hvor + ": skal meldes når huset blir slitt"); KREV(g.Bygges(g.ting[p.hus]) == bygger, hvor + ": den som bygger, ser etter husene selv");
		Kjor(g, 3000, hvor); KREV((husbygg::Standen(g.Huset(p.hus)) == husbygg::Stand::Helt) == bygger && Meldt(g, Hendelse::Utbygd) == 0, hvor + ": feil stand etterpå"); if (!bygger) { TilDag(g, 14); KREV(Meldt(g, Hendelse::Lekk) == 1 && g.Raad(p.hus) == Del::Reparasjon, hvor + ": skal bli lekk, og rådet skal være å reparere"); }
	}
	{ // reparasjonen går foran et nytt rom
		Prove p = Lag(); Bygd& g = p.g; const int to = g.NyTing(Slag::Hus, 30, 18, 4, 3); g.hus[to].slitt = husbygg::HELT; /* like mye arbeid som etasjen, og lenger unna */ g.ByggUt(p.hus, Del::Etasje); g.ByggUt(to, Del::Reparasjon); while (g.Bygges(g.ting[p.hus]) && g.Bygges(g.ting[to])) g.Tikk(); KREV(!g.Bygges(g.ting[to]), "rekkefølge: reparasjonen skulle vært ferdig først");
	}
	{ // et slitt hus bruker mer ved, og et lekt enda mer
		Prove p = Lag(); Bygd& g = p.g; int foer = g.VedPerNatt(); for (int slitt : {husbygg::SLITT, husbygg::LEKK}) { g.hus[p.hus].slitt = slitt; const int n = g.VedPerNatt(); KREV(n > foer, "ved: et slitt hus skal bruke mer"); foer = n; }
		for (int slitt : {0, husbygg::LEKK}) { Prove q = Lag(140); Bygd& b = q.g; b.GiJobb(q.bygger, Jobb::Ingen); b.tikk = 9 * DOGN + NATT - 1; b.hus[q.hus].slitt = slitt; const int n = b.VedPerNatt(); while (b.Dag() < 11) b.Tikk(); KREV(b.brukt[VED] == n, "ved: anslaget er " + std::to_string(n) + ", men huset brente " + std::to_string(b.brukt[VED])); }
	}
	{ // folk merker hvordan de bor
		Prove p = Lag(); Bygd& g = p.g; const int to = g.NyFolk("Bo", 16, 12); g.Finn(to)->partner = p.bygger; g.Finn(p.bygger)->partner = to; g.hus[p.hus].slitt = husbygg::LEKK; bool lekk = false; for (auto& x : g.Grunner(*g.Finn(to))) lekk |= x.tekst == "The roof leaks"; KREV(lekk && g.Bor(p.hus) == 2, "trivsel: taket lekker, og ingen sier fra");
	}
	{ Prove p = Lag(); KREV(p.g.Stell(p.hus, husbygg::Tak::Rosa, husbygg::Dor::Lilla, 7, true) && p.g.Huset(p.hus).tak == husbygg::Tak::Rosa && Lik(p.g), "utseende: skal kunne velges og lagres"); KREV(p.g.stelt == std::set<int>{p.hus}, "utseende: valget skal huskes"); { const int to = p.g.NyTing(Slag::Hus, 30, 18, 4, 3); p.g.hus[to] = husbygg::Nytt(0); Bygd k; KREV(k.Last(p.g.Lagre()) && k.stelt == p.g.stelt, "utseende: valget skal lagres, og andre hus er ikke valgt"); std::string s = p.g.Lagre(); const size_t a = s.find("DEL HUSVALG"); KREV(a != std::string::npos, "utseende: delen mangler"); } KREV(!p.g.Stell(p.hus, husbygg::Tak::Antall, husbygg::Dor::Rod, 0, false) && !p.g.Stell(p.hus, husbygg::Tak::Rod, husbygg::Dor::Rod, 8, false) && !p.g.Stell(p.lager, husbygg::Tak::Rod, husbygg::Dor::Rod, 0, false), "utseende: godtok noe som ikke finnes"); }
}

// Veden til nettene går foran nye rom om høsten og vinteren
static void Veden()
{
	const auto dag = [](int d, int ved, Del del) { Prove p = Lag(ved); p.g.tikk = d * DOGN; if (del == Del::Reparasjon) p.g.hus[p.hus].slitt = 900; KREV(p.g.ByggUt(p.hus, del), "ved: skulle gått"); return p; };
	const int natt = Lag().g.VedPerNatt();
	for (int d : {7, 9, 11})
	{
		const std::string hvor = "ved, dag " + std::to_string(d + 1); Prove p = dag(d, natt, Del::Etasje); Bygd& g = p.g; for (int i = 0; i < 1500; ++i) g.Tikk(); KREV(g.Antall(VED) == natt && !g.ting[p.hus].varer[VED], hvor + ": tok veden til natten"); KREV(g.Finn(p.bygger)->grunn == Grunn::SparerVed || g.Finn(p.bygger)->plan.gjor != Gjor::Ingenting, hvor + ": sier ikke hvorfor"); KREV(g.ting[p.hus].varer[STEIN] == husbygg::ETASJE_STEIN, hvor + ": steinen kan hentes likevel");
		Prove q = dag(d, 3 * natt + 40, Del::Etasje); for (int i = 0; i < 1500; ++i) q.g.Tikk(); KREV(q.g.ting[q.hus].varer[VED] + q.g.brukt[VED] >= husbygg::ETASJE_VED, hvor + ": med nok ved skal det bygges");
	}
	{ Prove p = dag(1, 35, Del::Etasje); for (int i = 0; i < 1500; ++i) p.g.Tikk(); KREV(p.g.ting[p.hus].varer[VED] == husbygg::ETASJE_VED, "ved: om våren trenger ingen å spare"); }
	{ // et lekt tak kan repareres med det som sparer inn igjen, der et nytt rom må vente
		Prove p = dag(9, 3 * natt + 18, Del::Reparasjon), q = dag(9, 3 * natt + 14, Del::Etasje); q.g.hus[q.hus].slitt = 900; p.g.folk[0].evne[int(Jobb::Bygg)] = 200; Bygd::Husker(p.g.folk[0]); for (int i = 0; i < 4000; ++i) { p.g.Tikk(); q.g.Tikk(); } KREV(husbygg::Standen(p.g.Huset(p.hus)) == husbygg::Stand::Helt && p.g.Antall(VED) >= 3 * natt, "ved: taket skulle vært reparert"); KREV(!q.g.ting[q.hus].varer[VED], "ved: å bygge ut skal vente når taket lekker og veden er knapp");
	}
	// en hel vinter med akkurat nok ved, der alle husene skal bygges ut og ingen hogger: ingen skal fryse
	for (Vanskelighet v : {Vanskelighet::Rolig, Vanskelighet::Vanlig, Vanskelighet::Hard}) for (int slitt : {0, husbygg::SLITT, husbygg::LEKK}) for (int ekstra : {0, 10, 40})
	{
		Bygd g; g.Start(40, 24); g.vanskelighet = v; g.NyTing(Slag::Baal, 18, 14); const int l = g.NyTing(Slag::Lager, 20, 9, 3, 2), l2 = g.NyTing(Slag::Lager, 24, 9, 3, 2); g.GiVarer(l, KAAL, 150); g.GiVarer(l2, KAAL, 150); g.GiVarer(l, STEIN, 100); for (int x : {28, 32}) g.NyTing(Slag::Lager, x, 9, 3, 2); // plass til all veden en hard vinter krever
		for (int i = 0; i < 3; ++i) g.hus[g.NyTing(Slag::Hus, 4 + 8 * i, 4, 4, 3)].slitt = slitt; for (int i = 0; i < 12; ++i) { const int f = g.NyFolk("F" + std::string(1, char('a' + i)), 12 + i, 12); if (i < 3) g.GiJobb(f, Jobb::Bygg); }
		g.tikk = (4 * AARSDAGER - g.Vinterdager() - 1) * DOGN; for (int id : g.Alle(Slag::Hus)) g.ByggUt(id, Del::Etasje);
		const int ved = g.Vedreserve(g.ting[g.Alle(Slag::Hus)[0]]) + ekstra; KREV(ved >= g.VedPerNatt() * g.Vinterdager() + ekstra, "vinter: reserven dekker ikke nettene"); g.GiVarer(l, VED, std::min(ved, 150)); if (ved > 150) g.GiVarer(l2, VED, ved - 150);
		while (g.Dag() <= 4 * AARSDAGER) { g.Tikk(); if (g.Alle(Slag::Tomt).empty() && g.tikk % 900 == 0) for (int id : g.Alle(Slag::Hus)) g.ByggUt(id, Del::Etasje); }
		Hel(g, "vinter"); KREV(!Meldt(g, Hendelse::Kaldt), "vinter " + std::to_string(int(v)) + ", slitt " + std::to_string(slitt) + ", ekstra " + std::to_string(ekstra) + ": " + std::to_string(Meldt(g, Hendelse::Kaldt)) + " frøs fordi veden gikk til hus");
	}
}

static void Gamle()
{
	for (int v = 2; v <= 15; ++v)
	{
		const std::string hvor = "GARD" + std::to_string(v); Bygd g; KREV(g.Last(Fil((hvor + ".txt").c_str())), hvor + ": kan ikke lastes"); if (g.Alle(Slag::Hus).size() != 1) { KREV(false, hvor + ": huset er borte"); continue; }
		const int id = g.Alle(Slag::Hus)[0]; KREV(g.Huset(id) == husbygg::Gammelt() && g.Sengene() == 4 && husbygg::VedPerNatt(g.Huset(id)) == tall::VED_HUS && g.ting[id].b == 4, hvor + ": huset er ikke som før"); KREV(g.ByggUt(id, Del::Etasje) && Lik(g), hvor + ": gamle hus skal også kunne bygges ut");
	}
	// en bygd med to fulle hus og en tomt som var i gang
	Bygd g; const bool ok = g.Last(Fil("GARD12-tomt.txt")); KREV(!ok || g.stelt.size() == g.hus.size(), "gammel bygd: husene skal se ut som før"); KREV(ok && g.Alle(Slag::Hus).size() == 2 && g.Alle(Slag::Tomt).size() == 1 && g.folk.size() == 8, "gammel bygd: kan ikke lastes"); if (!ok) return;
	Uovd(g); const int tomt = g.Alle(Slag::Tomt)[0]; const auto k = g.Trengs(g.ting[tomt]); KREV(k.ved == tall::HUS_VED && k.stein == tall::HUS_STEIN && Lik(g), "gammel bygd: tomta skal koste det den kostet"); KREV(g.Sengene() == 8, "gammel bygd: noen mistet sengen");
	const auto iSeng = [&] { int n = 0; for (auto& f : g.folk) if (f.plan.gjor == Gjor::Sov && g.ting.count(f.plan.maal)) n += g.ting[f.plan.maal].slag == Slag::Hus; return n; };
	while (g.tikk % DOGN != NATT + 600) { g.Tikk(); if (g.tikk % 100 == 0) Hel(g, "gammel bygd"); } KREV(iSeng() == 8, "gammel bygd: bare " + std::to_string(iSeng()) + " av 8 sover i en seng"); KREV(g.ting[tomt].slag == Slag::Hus && husbygg::Senger(g.Huset(tomt)) == 4 && g.brukt[STEIN] == tall::HUS_STEIN, "gammel bygd: tomta skal bli et hus med fire senger");

	const std::string s = g.Lagre(); const auto bytt = [&](const std::string& fra, const std::string& til) { std::string t = s; const size_t p = t.find(fra); if (p == std::string::npos) return std::string(); t.replace(p, fra.size(), til); return t; };
	std::string hus = " 3 "; for (int id : g.Alle(Slag::Hus)) { std::ostringstream o; o << id << ' '; husbygg::Skriv(o, g.Huset(id)); hus += o.str(); }
	KREV(s.find(hus) != std::string::npos, "ødelagt: fant ikke husene i lagringen"); Bygd n; KREV(!n.Last(bytt(hus, " 0 ")), "ødelagt: et hus uten oppføring ble godtatt"); std::string feilId = hus; feilId.replace(3, feilId.find(' ', 3) - 3, "99999"); KREV(!n.Last(bytt(hus, feilId)), "ødelagt: en oppføring uten hus ble godtatt");
}

// Alt om hverandre mens bygda går
static void Tilfeldig(int fro)
{
	std::mt19937 r{uint32_t(fro)}; const auto T = [&](int n) { return int(r() % uint32_t(n)); }; Bygd g; Juks::Lag(g, Juks::Oppsett(fro % 3), uint32_t(fro), 0); const std::string start = "tilfeldig " + std::to_string(fro);
	for (int i = 0; i < 250; ++i)
	{
		const std::string hvor = start + ", steg " + std::to_string(i); const auto alle = g.Alle(Slag::Hus); const int id = alle.empty() ? 0 : alle[size_t(T(int(alle.size())))], x = T(g.B), y = T(g.H);
		switch (T(9))
		{
		case 0: case 1: g.ByggUt(id, Del(1 + T(int(Del::Antall) - 1))); break;
		case 2: g.StansUt(id); break;
		case 3: g.Bygg(T(3) ? Slag::Hus : Slag::Lager, x, y); break;
		case 4: if (id) g.hus[id].slitt = T(1001); if (id && g.hus[id].bygger == Del::Reparasjon) g.hus[id].slitt = std::max(g.hus[id].slitt, g.hus[id].fra); break;
		case 5: if (T(4) == 0 && id) Juks::Rydd(g, g.ting[id].x, g.ting[id].y); break;
		case 6: if (T(5) == 0) Juks::Ferdigstill(g); else for (Vare v : {VED, STEIN, KAAL}) Juks::Gi(g, v, 40); break;
		case 7: g.GiJobb(g.folk[size_t(T(int(g.folk.size())))].id, T(2) ? Jobb::Bygg : Jobb::Baer); break;
		default: if (id) KREV(g.Raad(id) == Del::Ingen || g.HindringUt(id, g.Raad(id)) == Feil::Ingen, hvor + ": rådet går ikke an"); break;
		}
		Hel(g, hvor); for (int k = T(150); k > 0; --k) g.Tikk(); Hel(g, hvor + " etterpå"); if (i % 20 == 0) KREV(Lik(g), hvor + ": lagringen ble endret");
	}
}

int main()
{
	Utbygging(); Angre(); Plassen(); Slitasje(); Veden(); Gamle(); printf("Enkeltprøver ferdige\n");
	for (int fro = 1; fro <= 18; ++fro) Tilfeldig(fro);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
