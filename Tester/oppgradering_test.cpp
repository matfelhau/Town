// Prøver lageret og hyttene i større utgaver: at de virker mens de bygges, at varene og materialene holdes fra hverandre, å angre, lagring og veden til vinteren.
// Kjøres fra prosjektroten.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <cstdio>
#include <random>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static void Hel(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": regnskapet stemmer ikke for vare " + std::to_string(v));
	for (const auto& [id, t] : g.ting)
	{
		for (int v = 0; v < VARER; ++v) KREV(t.varer[v] >= 0 && (t.slag != Slag::Lager || t.varer[v] <= g.Rommer(t)), hvor + ": for lite eller for mye på lageret");
		if (Bygd::Plassen(t.slag)) KREV(t.sum() <= g.Rommer(t) && int(g.Arbeidere(id).size()) <= g.Folkeplass(id), hvor + ": hytta er overfylt");
	}
	for (const auto& [id, s] : g.trinn)
	{
		const auto t = g.ting.find(id); KREV(t != g.ting.end() && Bygd::Tallene(t->second.slag, s.nivaa), hvor + ": et trinn uten bygning"); if (t == g.ting.end()) continue;
		KREV(s.bygger || (s.nivaa > 1 && !s.ved && !s.stein && !s.igjen), hvor + ": rester etter arbeidet"); if (s.bygger) { const auto k = g.Trengs(t->second); KREV(s.ved >= 0 && s.ved <= k.ved && s.stein >= 0 && s.stein <= k.stein && s.igjen > 0 && s.igjen <= k.arbeid, hvor + ": for mye materialer eller arbeid"); if (s.igjen < k.arbeid) KREV(s.ved == k.ved && s.stein == k.stein, hvor + ": arbeidet begynte uten materialer"); }
	}
}
static bool Lik(const Bygd& g) { const std::string s = g.Lagre(); Bygd k; return k.Last(s) && k.Lagre() == s; }
static int Meldt(const Bygd& g) { int n = 0; for (auto& h : g.hendelser) n += h.slag == Hendelse::Utbygd; return n; }

struct Prove { Bygd g; int lager = 0, bygger = 0; };
static Prove Lag(int ved = 80, int stein = 80)
{
	Prove p; Bygd& g = p.g; g.Start(40, 24); g.NyTing(Slag::Baal, 18, 14); p.lager = g.NyTing(Slag::Lager, 20, 9, 3, 2); g.GiVarer(p.lager, VED, ved); g.GiVarer(p.lager, STEIN, stein); g.GiVarer(p.lager, KAAL, 140);
	p.bygger = g.NyFolk("Ida", 17, 12); g.GiJobb(p.bygger, Jobb::Bygg); return p;
}
// En ledig henter stein når den mangler til en utbygging, også før byggingen er i gang, og ikke når alt er levert
static void Ledige()
{
	for (const bool levert : {false, true})
	{
		const int har = 4; Prove p = Lag(20, har); Bygd& g = p.g; for (int i = 0; i < 8; ++i) { const int s = g.NyTing(Slag::Berg, 27 + i, 12); g.ting[s].mengde = 20; } g.Oppgrader(p.lager); const int trengs = g.Trengs(g.ting[p.lager]).stein; KREV(trengs > har && trengs <= 2 * har, "ledige: det mangler litt stein, prisen er " + std::to_string(trengs));
		if (levert) { const int n = trengs - har; g.GiVarer(p.lager, STEIN, n); for (int i = 0; i < DOGN && g.Trinnet(p.lager).stein < trengs; ++i) g.Tikk(); KREV(g.Trinnet(p.lager).stein == trengs && g.Trinnet(p.lager).bygger, "ledige: alt er levert"); }
		const int bo = g.NyFolk("Bo", 25, 11); g.Finn(bo)->evne[int(Jobb::Gruve)] = 200; bool grov = false; for (int i = 0; i < 200 && g.Trinnet(p.lager).bygger; ++i) { g.Tikk(); const Folk& f = *g.Finn(bo); grov |= f.plan.gjor == Gjor::Arbeid && f.plan.jobb == Jobb::Gruve; }
		KREV(grov == !levert, levert ? "ledige: henter stein som ikke trengs" : "ledige: ser ikke at det mangler stein"); Hel(g, "ledige");
	}
}
static bool Bygg(Bygd& g, int id, const std::string& hvor, int mest = 4 * DOGN) { for (int i = 0; i < mest && g.Trinnet(id).bygger; ++i) { g.Tikk(); if (i % 50 == 0) Hel(g, hvor); if (i % 900 == 0) KREV(Lik(g), hvor + ": lagringen ble endret underveis"); } Hel(g, hvor); return !g.Trinnet(id).bygger; }

static void Lageret()
{
	Prove p = Lag(); Bygd& g = p.g; const Ting foer = g.ting[p.lager]; int ved = 0, stein = 0;
	KREV(g.Rommer(foer) == Bygd::Rom() && g.Trinnet(p.lager).nivaa == 1, "lager: et nytt lager er på nivå 1");
	for (int nivaa = 2; nivaa <= Bygd::NIVAAER; ++nivaa)
	{
		const std::string hvor = "lager " + std::to_string(nivaa); const int rom = g.Rommer(foer); const long long b0 = g.brukt[VED]; g.hendelser.clear();
		KREV(g.HindringOpp(p.lager) == Oppfeil::Ingen && g.Oppgrader(p.lager), hvor + ": skulle gått"); KREV(g.HindringOpp(p.lager) == Oppfeil::Opptatt && !g.Oppgrader(p.lager), hvor + ": én ting om gangen"); const auto k = g.Trengs(g.ting[p.lager]); KREV(k == Bygd::Tallene(Slag::Lager, nivaa)->kost, hvor + ": feil pris"); ved += k.ved; stein += k.stein;
		KREV(g.Rommer(foer) == rom && g.Bygges(g.ting[p.lager]), hvor + ": plassen kommer når det er ferdig"); KREV(Bygg(g, p.lager, hvor), hvor + ": ble ikke ferdig"); KREV(Meldt(g) == 1, hvor + ": skal meldes én gang"); KREV(g.brukt[VED] - b0 == k.ved && g.byggved == ved && g.brukt[STEIN] == stein, hvor + ": feil forbruk");
		KREV(g.Trinnet(p.lager).nivaa == nivaa && g.Rommer(foer) > rom && g.Lagerplass() == g.Rommer(foer), hvor + ": lageret ble ikke større"); KREV(g.ting[p.lager].b == foer.b && g.ting[p.lager].x == foer.x && g.Fri(20, 9), hvor + ": lageret skal stå der det sto");
	}
	KREV(std::string(g.Navnet(g.ting[p.lager])) == "Warehouse" && g.HindringOpp(p.lager) == Oppfeil::Hoyest && !g.Oppgrader(p.lager), "lager: tre nivåer"); KREV(Juks::Gi(g, VED, 5000) > 500 && g.Antall(VED) == g.Lagerplass(), "lager: det skal gå an å fylle hele"); Hel(g, "fylt");
	KREV(g.HindringOpp(12345) == Oppfeil::Finnes && !g.Oppgrader(g.Alle(Slag::Baal)[0]), "lager: et bål kan ikke oppgraderes");
}

// Varer går inn og ut mens det bygges, også av samme slag som materialene
static void Imens()
{
	Prove p = Lag(20, 4); Bygd& g = p.g; for (int i = 0; i < 8; ++i) { g.NyTing(Slag::Tre, 27 + i, 6); const int s = g.NyTing(Slag::Berg, 27 + i, 12); g.ting[s].mengde = 20; } const int bo = g.NyFolk("Bo", 25, 8), ada = g.NyFolk("Ada", 25, 11); g.GiOppgave(bo, 27, 6); g.GiOppgave(ada, 27, 12); gard::stat::Statistikk s; s.Folg(g);
	g.Oppgrader(p.lager); int mest = 0; for (int i = 0; i < 3 * DOGN && g.Trinnet(p.lager).bygger; ++i) { g.Tikk(); s.Folg(g); Hel(g, "imens"); mest = std::max(mest, g.Kommet(g.ting[p.lager], STEIN)); const auto& b = s.folk.at(p.bygger); KREV(b.levert <= b.Laget(), "imens: materialene byggeren bar fram, er ikke levert til lageret"); }
	KREV(mest == 6 && g.Trinnet(p.lager).nivaa == 2, "imens: ble ikke ferdig med steinen Ada hentet"); KREV(g.laget[VED] > 20 && g.laget[STEIN] > 4, "imens: lageret skal være i bruk"); KREV(g.Antall(VED) > 0, "imens: varene på lageret er bygd inn");
	const auto& l = s.steder.at(p.lager); KREV(g.ting[p.lager].sum() - (20 + 4 + 140) == l.inn - l.ut, "imens: statistikken teller materialene som varer på lager"); // mangler det stein, henter byggeren litt selv, og bare det er levert
}

static void Hyttene()
{
	for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte})
	{
		Prove p = Lag(); Bygd& g = p.g; const Arbeidsplass& a = *Bygd::Plassen(s); const std::string hvor = a.navn; const int h = g.NyTing(s, 28, 9, 3, 2); int inn = 0; g.GiVarer(h, a.vare, 30);
		for (int nivaa = 1; nivaa <= Bygd::NIVAAER; ++nivaa)
		{
			if (nivaa > 1) { const long long spist = g.brukt[a.vare] - (a.vare == VED ? g.byggved : 0); KREV(g.Oppgrader(h) && Bygg(g, h, hvor), hvor + ": ble ikke oppgradert"); KREV(g.ting[h].sum() == 30 - (g.brukt[a.vare] - (a.vare == VED ? g.byggved : 0) - spist), hvor + ": varene i hytta skal ligge i fred"); }
			while (inn < 10) { const int f = g.NyFolk("F" + std::string(1, char('a' + inn)), 27 + inn % 4, 13); g.Finn(f)->sult = tall::METT; if (!g.GiOppgave(f, 29, 10)) break; ++inn; } KREV(inn == g.Folkeplass(h) && inn == Bygd::Tallene(s, nivaa)->folk, hvor + ": feil antall arbeidere på nivå " + std::to_string(nivaa));
			const int foer = g.ting[h].sum(); g.GiVarer(h, a.vare, g.Rommer(g.ting[h]) - a.gir - foer); KREV(!g.VenterBud(h), hvor + ": det er plass til mer"); g.GiVarer(h, a.vare, 1); KREV(g.VenterBud(h), hvor + ": hytta er full"); { Ting& t = g.ting[h]; g.brukt[a.vare] += t.varer[a.vare] - 30; t.varer[a.vare] = 30; }
			std::vector<int> bort; for (int f : g.Arbeidere(h)) bort.push_back(f); for (int f : bort) g.GiJobb(f, Jobb::Ingen); inn = 0;
		}
	}
}

static void Angre()
{
	for (int etter : {0, 40, 80, 200, 500}) for (int ved : {80, 150})
	{
		const std::string hvor = "angre etter " + std::to_string(etter); Prove p = Lag(ved); Bygd& g = p.g; KREV(!g.StansOpp(p.lager), hvor + ": ingenting å angre"); g.Oppgrader(p.lager); for (int i = 0; i < etter; ++i) g.Tikk(); if (etter == 200) KREV(g.brukt[VED] > 0, hvor + ": ingen materialer er kommet"); if (ved == 150) g.GiVarer(p.lager, VED, 150 - g.ting[p.lager].varer[VED]);
		KREV(g.StansOpp(p.lager) && g.trinn.empty(), hvor + ": skulle gått"); Hel(g, hvor); KREV(!g.brukt[VED] && !g.brukt[STEIN] && !g.byggved, hvor + ": materialer ble borte"); for (auto& f : g.folk) KREV(f.tilTomt != p.lager, hvor + ": noen bygger fortsatt"); for (int i = 0; i < 1500; ++i) g.Tikk(); Hel(g, hvor); KREV(Lik(g) && g.Oppgrader(p.lager), hvor + ": skal kunne begynne på nytt");
	}
	// de som henter noe på lageret til et annet sted, skal ikke miste det de holder på med når lageret blir ferdig
	Prove p = Lag(); Bygd& g = p.g; g.Bygg(Slag::Hus, 6, 6); int hos = 0; for (int i = 0; i < DOGN && !hos; ++i) { g.Tikk(); const Folk& f = *g.Finn(p.bygger); if (f.plan.gjor == Gjor::Hent && f.tilTomt >= 0) hos = f.tilTomt; } g.Oppgrader(p.lager); g.StansOpp(p.lager); KREV(hos && g.Finn(p.bygger)->tilTomt == hos, "angre: den som hentet til huset, ble avbrutt");
}

static void Lagringen()
{
	Prove p = Lag(); Bygd& g = p.g; g.Oppgrader(p.lager); for (int i = 0; i < 4 * DOGN && g.Trinnet(p.lager).igjen >= Bygd::Tallene(Slag::Lager, 2)->kost.arbeid - 9000; ++i) g.Tikk(); KREV(g.Trinnet(p.lager).bygger, "midt i: arbeidet er ikke i gang"); Bygd k; KREV(k.Last(g.Lagre()) && k.Trinnet(p.lager) == g.Trinnet(p.lager), "midt i: kan ikke lastes"); for (int i = 0; i < DOGN; ++i) { g.Tikk(); k.Tikk(); } KREV(g.Lagre() == k.Lagre(), "midt i: går annerledes etter lasting"); KREV(g.Trinnet(p.lager).nivaa == 2, "midt i: ble ikke ferdig");
	for (int hva = 0; hva < 7; ++hva) { Bygd q = Lag().g; const int l = q.Alle(Slag::Lager)[0]; Trinn t{2, true, 1, 1, 100}; if (hva == 1) t.nivaa = 3; if (hva == 2) t.nivaa = 0; if (hva == 3) t.ved = 99; if (hva == 4) t.igjen = 0; if (hva == 5) t = {1, false, 0, 0, 0}; if (hva == 6) t.stein = -1; q.trinn[l] = t; Bygd r; KREV(r.Last(q.Lagre()) == !hva, "ødelagt lagring " + std::to_string(hva)); }
	{ // uten oppgradering skrives ingenting, så en eldre utgave åpner bygda. Med oppgradering står nivåene i en egen del, som en eldre utgave kjenner igjen som nyere
		Prove p = Lag(); Bygd r; KREV(p.g.Lagre().find("DEL NIVAA ") == std::string::npos && r.Last(p.g.Lagre()) && r.trinn.empty(), "lagring: nivåene skrives uten at noe er oppgradert"); KREV(p.g.Oppgrader(p.lager), "lagring: ble ikke bestilt"); const std::string s = p.g.Lagre();
		KREV(s.find("DEL NIVAA 1 ") != std::string::npos && r.Last(s) && r.trinn == p.g.trinn && r.Lagre() == s, "lagring: nivåene mangler"); KREV(p.g.StansOpp(p.lager) && p.g.Lagre().find("DEL NIVAA ") == std::string::npos, "lagring: nivåene står igjen etter angring"); }
	{ Bygd q = Lag().g; q.trinn[q.Alle(Slag::Baal)[0]] = {2, false, 0, 0, 0}; Bygd r; KREV(!r.Last(q.Lagre()), "ødelagt lagring: et bål på nivå 2"); }
}

// Fra høsten går veden til nettene foran, og resten av året gjør den ikke det
static void Veden()
{
	for (bool host : {false, true}) { Prove p = Lag(20, 60); Bygd& g = p.g; g.NyTing(Slag::Hus, 12, 6, 4, 3); if (host) while (g.Tid() != Aarstid::Host) g.Tikk(); else g.Tikk(); g.Oppgrader(p.lager); const int ved = g.Antall(VED); for (int i = 0; i < 1500; ++i) g.Tikk(); KREV((g.brukt[VED] == 0) == host, "veden: feil om den ble tatt"); if (host) KREV(g.Antall(VED) == ved && !g.Kommet(g.ting[p.lager], VED) && g.Kommet(g.ting[p.lager], STEIN) > 0, "veden: steinen kan hentes likevel"); Hel(g, "veden"); }
}

static void Jukset() { Prove p = Lag(0, 0); Bygd& g = p.g; const int h = g.NyTing(Slag::Sankerhytte, 28, 9, 3, 2); g.Oppgrader(p.lager); g.Oppgrader(h); KREV(Juks::Ferdigstill(g) == 2 && g.Trinnet(p.lager).nivaa == 2 && g.Trinnet(h).nivaa == 2, "juks: ble ikke ferdig"); KREV(g.trinn.size() == 2, "juks: feil trinn"); Hel(g, "juks"); }

// Bygder der noen bestiller og angrer i hytt og vær
static void Tilfeldig(int fro)
{
	const std::string hvor = "tilfeldig " + std::to_string(fro); std::mt19937 r{unsigned(fro)}; const auto T = [&](int n) { return int(r() % unsigned(n)); }; Bygd g; g.NyDal(uint32_t(fro)); const int l0 = g.Alle(Slag::Lager)[0]; g.GiVarer(l0, VED, 90); g.GiVarer(l0, STEIN, 90); g.GiVarer(l0, KAAL, 100);
	for (int i = 0; i < 6 * DOGN; ++i)
	{
		if (i % 300 == 0) { std::vector<int> alle; for (Slag s : {Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte}) for (int id : g.Alle(s)) alle.push_back(id); const int id = alle[size_t(T(int(alle.size())))]; if (T(4)) g.Oppgrader(id); else g.StansOpp(id); g.GiJobb(g.folk[size_t(T(int(g.folk.size())))].id, Jobb(T(int(Jobb::Antall)))); if (!T(3)) g.Bygg(std::array{Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Hus}[size_t(T(4))], T(g.B - 4), T(g.H - 3)); }
		g.Tikk(); if (i % 40 == 0) Hel(g, hvor); if (i % 2500 == 0) KREV(Lik(g), hvor + ": lagringen ble endret");
	}
}

int main()
{
	Ledige(); Lageret(); Imens(); Hyttene(); Angre(); Lagringen(); Veden(); Jukset(); for (int i = 1; i <= 10; ++i) Tilfeldig(i);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
