// Prøver at statistikken stemmer med det som faktisk skjer i bygda, at historiene aldri mister noe eller vokser, og at den tåler lagring.
// g++ -std=c++20 -O2 -pthread Tester/statistikk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/statistikk && /tmp/statistikk
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Byskjerm.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::stat;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static int Lager(const Bygd& g) { return g.Alle(Slag::Lager)[0]; }

// Det en person har laget, også de som har dratt
struct Regnskap
{
	std::map<int, Ferd> sist; Ferd borte; long long gitt[VARER] = {}, foerLaget[VARER], foerBrukt[VARER]; int foerFolk; std::map<int, long long> egne;
	Regnskap(const Bygd& g) { for (int v = 0; v < VARER; ++v) { foerLaget[v] = g.laget[v]; foerBrukt[v] = g.brukt[v]; } foerFolk = int(g.folk.size()); }
	long long ulvene = 0; void Ulver(const Bygd& g) { for (const auto& h : g.hendelser) if ((h.slag == Hendelse::Ulver && h.hva == int(ulv::Hendelse::Tok)) || h.slag == Hendelse::Nytt) ulvene += h.tall; } // maten ulver, rotter og brann tok
	void Etter(const Statistikk& s) { for (auto& [id, f] : sist) if (!s.folk.count(id)) { for (int v = 0; v < VARER; ++v) borte.laget[v] += f.laget[v]; borte.levert += f.levert; borte.maaltid += f.maaltid; borte.skritt += f.skritt; for (int v = 0; v < VARER; ++v) borte.spist[v] += f.spist[v]; } sist = s.folk; }
	void Se(const Bygd& g, const Statistikk& s, const std::string& hvor)
	{
		long long borteMat = 0; Ferd a = borte; for (auto& [id, f] : s.folk) { for (int v = 0; v < VARER; ++v) a.laget[v] += f.laget[v]; a.levert += f.levert; a.maaltid += f.maaltid; a.skritt += f.skritt; for (int v = 0; v < VARER; ++v) a.spist[v] += f.spist[v]; }
		for (int v = 0; v < VARER; ++v) if (Mat(v)) { const long long rest = s.Alt(R_BRUKT + v) - a.spist[v]; KREV(rest >= 0, hvor + ": folkene har spist " + std::to_string(a.spist[v]) + " " + Varenavn(v)); borteMat += rest; } KREV(!borteMat, hvor + ": " + std::to_string(borteMat) + " mat ble brukt, men ikke spist"); KREV(s.Alt(R_TAPT + int(FISK)) + s.Alt(R_TAPT + int(KAAL)) + s.Alt(R_TAPT + int(BAER)) == ulvene, hvor + ": ulvene tok " + std::to_string(ulvene));
		for (auto& [id, f] : s.folk)
		{
			long long j = 0; for (long long t : f.jobbtid) j += t; KREV(j == f.arbeid, hvor + ": tiden i hver jobb"); KREV(f.dager.size() <= DAGBOK && f.Dagene(D_METT).size() == f.dager.size() + 1, hvor + ": dagboken"); for (double p : f.Dagene(D_METT)) KREV(p >= 0 && p <= 100, hvor + ": metthet"); for (double p : f.Dagene(D_ARBEID)) KREV(p >= 0 && p <= 100, hvor + ": arbeid");
			if (f.dager.size() < DAGBOK) { double n = 0; for (double p : f.Dagene(D_SKRITT)) n += p; KREV(n == double(f.skritt), hvor + ": skrittene i dagboken"); }
		}
		for (int v = 0; v < VARER; ++v)
		{
			KREV(s.Alt(R_LAGET + v) == g.laget[v] - foerLaget[v], hvor + ": laget stemmer ikke for " + Varenavn(v)); KREV(s.Alt(R_BRUKT + v) + s.Alt(R_TAPT + v) == g.brukt[v] - foerBrukt[v], hvor + ": brukt stemmer ikke for " + Varenavn(v));
			KREV(a.laget[v] + gitt[v] == s.Alt(R_LAGET + v), hvor + ": folkene har laget " + std::to_string(a.laget[v]) + " av " + std::to_string(s.Alt(R_LAGET + v) - gitt[v]) + " " + Varenavn(v));
		}
		long long dode = 0; for (int d = 0; d < DODSFALL; ++d) { KREV(s.Alt(R_DODE + d) == g.dode[d], hvor + ": de døde"); dode += g.dode[d]; }
		KREV(int(g.folk.size()) == foerFolk + s.Alt(R_FODT) + s.Alt(R_KOM) - s.Alt(R_DRO) - dode, hvor + ": folketallet går ikke opp"); KREV(s.folk.size() == g.folk.size(), hvor + ": feil antall personer");
		KREV(a.levert == s.Alt(R_LEVERT), hvor + ": levert"); KREV(a.maaltid == s.Alt(R_MAALTID), hvor + ": måltider"); KREV(a.skritt == s.Alt(R_SKRITT), hvor + ": skritt"); KREV(s.Alt(R_MAALTID) == s.Alt(R_BRUKT + int(FISK)) + s.Alt(R_BRUKT + int(KAAL)) + s.Alt(R_BRUKT + int(BAER)), hvor + ": hvert måltid er én vare");
	}
};

static void Styr(Bygd& g, Regnskap& r, std::mt19937& t)
{
	for (Folk& f : g.folk) if (!f.barn && t() % 3 == 0) g.GiJobb(f.id, Jobb(t() % JOBBER));
	const Slag S[] = {Slag::Hus, Slag::Lager, Slag::Aaker, Slag::Aaker, Slag::Aaker, Slag::Sankerhytte}; for (int i = 0; i < 6; ++i) g.Bygg(S[t() % 6], 10 + int(t() % 24), 8 + int(t() % 20));
	if (t() % 2) for (int v : {int(KAAL), int(VED), int(STEIN)}) { const int n = 10 + int(t() % 40); g.GiVarer(Lager(g), Vare(v), n); r.gitt[v] += n; }
}

static void Husk(const Statistikk& s, long long* sett) { for (int k = 0; k < REKKER; ++k) { const auto a = s.Kurve(k, ALT); sett[k] += Rekker()[size_t(k)].type == Type::Nivaa ? *std::max_element(a.begin(), a.end()) > 0 : s.Alt(k); } }

// Hyttene i skogen: planting, trær som vokser opp, og varene gjennom hyttene, talt på nytt her ved å se på alle tingene før og etter hvert tikk
static void Skogen(long long* sett)
{
	Bygd g; g.NyDal(3); int hytte = -1, sank = -1; for (Slag s : {Slag::Skogvokterhytte, Slag::Sankerhytte}) { int id = -1; for (int y = 4; y < g.H - 8 && id < 0; ++y) for (int x = 4; x < g.B - 8 && id < 0; ++x) if (g.Skogen(s, x, y).gamle > 25) id = g.Bygg(s, x, y); (s == Slag::Sankerhytte ? sank : hytte) = id; } KREV(hytte >= 0 && sank >= 0, "hyttene kan ikke bygges");
	Statistikk s; s.Start(g, g.teller); const int start = g.ting.at(Lager(g)).sum(); std::map<int, Slag> foer; for (auto& [id, t] : g.ting) foer[id] = t.slag; long long plantet = 0, vokst = 0, felt = 0; g.GiVarer(Lager(g), KAAL, 100); g.GiVarer(Lager(g), VED, 60); g.GiVarer(Lager(g), STEIN, 60);
	for (int i = 0; i < 24 * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 60) g.GiVarer(Lager(g), KAAL, 60); const Jobb J[] = {Jobb::Skog, Jobb::Sank, Jobb::Baer, Jobb::Skog}; int n = 0; for (Folk& f : g.folk) if (!f.barn) { g.GiJobb(f.id, g.Alle(Slag::Tomt).empty() ? J[n % 4] : Jobb::Bygg); ++n; } }
		g.Tikk(); g.hendelser.clear(); s.Folg(g, g.teller);
		for (auto& [id, t] : g.ting) { const auto q = foer.find(id); if (q == foer.end()) { plantet += t.slag == Slag::Plante; foer[id] = t.slag; } else if (q->second != t.slag) { vokst += q->second == Slag::Plante && t.slag == Slag::Tre; felt += q->second == Slag::Tre && t.slag == Slag::Spire; q->second = t.slag; } }
	}
	long long p = 0, f = 0; for (auto& [id, a] : s.folk) { p += a.plantet; f += a.felt; } KREV(s.Alt(R_DRO) == 0, "noen dro fra skogen, så tallene kan ikke sammenlignes");
	KREV(plantet > 5 && s.Alt(R_PLANTET) == plantet && p == plantet, "plantede trær: " + std::to_string(plantet) + ", talt " + std::to_string(s.Alt(R_PLANTET)) + ", av folkene " + std::to_string(p));
	KREV(vokst > 0 && s.Alt(R_VOKST) == vokst, "trær som har vokst opp: " + std::to_string(vokst)); KREV(s.Alt(R_FELT) == felt && f == felt, "felte trær: " + std::to_string(felt) + ", av folkene " + std::to_string(f)); KREV(s.Alt(R_BYGDHYTTE) == 2 && s.Verdi(R_HYTTER, DOGNET) == 2, "to hytter er bygget"); KREV(s.Hendt(R_VENTVED) && s.Alt(R_HYTTEBAER) == s.steder[sank].inn && s.Alt(R_HYTTEVED) == s.steder[hytte].inn && s.Alt(R_HYTTEHENT) == s.steder[sank].ut + s.steder[hytte].ut && s.Alt(R_HYTTEHENT) > 0, "varene gjennom hyttene");
	KREV(s.steder[Lager(g)].inn - s.steder[Lager(g)].ut == g.ting.at(Lager(g)).sum() - start, "lageret: inn minus ut er ikke det som ligger der");
	for (int id : {hytte, sank}) { const Ting& t = g.ting.at(id); const Sted& q = s.steder[id]; KREV(q.inn > 0 && q.inn - q.ut == t.sum(), "hytta: inn " + std::to_string(q.inn) + ", ut " + std::to_string(q.ut) + ", ligger der " + std::to_string(t.sum())); }
	KREV(s.Alt(R_LAGET + BAER) == g.laget[BAER] && s.Alt(R_LAGET + BAER) > 0, "bær");
	for (Folk& q : g.folk) if (!q.barn) g.GiJobb(q.id, Jobb::Ingen); g.GiVarer(sank, BAER, g.Rommer(g.ting.at(sank)) - g.ting.at(sank).sum()); for (int i = 0; i < 2 * STEG; ++i) { g.Tikk(); g.hendelser.clear(); s.Folg(g); } KREV(s.Hendt(R_FULLHYTTE), "en full hytte telles ikke"); Husk(s, sett);
	{ const Ting h = g.ting.at(sank); KREV(Juks::Rydd(g, h.x, h.y) && !g.Alle(Slag::Haug).empty(), "bærene ligger ikke igjen på bakken"); s.Folg(g); for (int i = 0; i < STEG; ++i) { g.Tikk(); g.hendelser.clear(); s.Folg(g); } Husk(s, sett); }
}

// Gruven og smien: varene som kommer opp av fjellet, blir skrevet på dem som hentet dem, og det smeden bruker, telles
static void Berget(long long* sett)
{
	Bygd g; g.Start(40, 24); g.NyTing(Slag::Baal, 10, 12); const int l = g.NyTing(Slag::Lager, 6, 8, 3, 2), gruve = g.NyTing(Slag::Gruvehus, 24, 8, 3, 2), smia = g.NyTing(Slag::Smie, 14, 7, 4, 3); g.GiVarer(l, VED, 140); g.GiVarer(l, KAAL, 140);
	for (int i = 0; i < 7; ++i) { const int id = g.NyFolk("F" + std::to_string(i), 9 + i, 14); if (i < 3) g.GiOppgave(id, 24, 8); else if (i < 5) g.GiOppgave(id, 14, 7); else g.GiJobb(id, Jobb::Baer); }
	smie::Gruve& b = g.gruver[gruve] = smie::NyGruve(5); b.dybde = 4; for (int d = 0; d < 3; ++d) b.fjell[size_t(d)] = {}; // nede ved krystallene
	Statistikk s; s.Start(g, g.teller); for (int i = 0; i < 12 * DOGN; ++i) { if (i % DOGN == 0) { if (g.Mat() < 80) g.GiVarer(l, KAAL, 60); if (g.Antall(VED) < 60) g.GiVarer(l, VED, 60); } g.Tikk(); g.hendelser.clear(); s.Folg(g, g.teller); }
	if (int& k = g.ting.at(l).varer[KRYSTALL]; k > 0) { --k; ++g.brukt[KRYSTALL]; s.Folg(g, g.teller); } // ingenting bruker krystaller ennå, så prøven tar én
	for (int v : {int(STEIN), int(JERN), int(KULL), int(KRYSTALL)}) { long long n = 0; for (auto& [id, f] : s.folk) n += f.laget[v]; KREV(n == g.laget[v] && s.Alt(R_LAGET + v) == n && n > 0, std::string("gruven: ") + Varenavn(v) + " " + std::to_string(g.laget[v]) + ", av folkene " + std::to_string(n)); }
	KREV(s.Alt(R_BRUKT + JERN) == g.brukt[JERN] && g.brukt[JERN] > 0 && s.Verdi(R_HYTTER, DOGNET) == 2 && s.Alt(R_GRUVEUT) > 0, "smien: jernet som er brukt"); (void)smia; Husk(s, sett);
}

// Hver person, talt på nytt her: skritt, mat, sult, kulde og sykdom dag for dag
static void Personene()
{
	Bygd g; g.NyDal(4); Statistikk s; s.Start(g, g.teller); struct Egen { int x, y; long long sulten = 0, kald = 0, skritt = 0, syk = 0; std::vector<long long> dag; }; std::map<int, Egen> e; for (const Folk& f : g.folk) e[f.id] = {f.x, f.y}; const int syk = g.folk[0].id; int dag = g.Dag();
	for (int i = 0; i < 30 * DOGN; ++i)
	{
		if (i % DOGN == 0) { for (Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, Jobb((i / DOGN + f.id) % JOBBER)); if (g.Mat() < 20 && i / DOGN % 6) g.GiVarer(Lager(g), KAAL, 20); }
		if (i == 1000) g.folk[0].syk = {40, 0}; if (i == 9000) if (Folk* f = g.Finn(syk)) f->syk = {}; // feberen går som i spillet imens
		g.Tikk(); g.hendelser.clear(); s.Folg(g, g.teller);
		for (const Folk& f : g.folk) { const auto q = e.find(f.id); if (q == e.end()) { e[f.id] = {f.x, f.y}; continue; } Egen& a = q->second; const int n = std::max(std::abs(f.x - a.x), std::abs(f.y - a.y)); if (n <= 2) a.skritt += n; a.x = f.x; a.y = f.y; a.sulten += f.sult < tall::SULT_SPISER; a.kald += f.kald(); a.syk += f.syk.tyngde > 0; }
		if (g.Dag() != dag) { dag = g.Dag(); for (auto& [id, a] : e) { long long n = a.skritt; for (long long d : a.dag) n -= d; a.dag.push_back(n); } }
	}
	int fulgt = 0; for (auto& [id, f] : s.folk)
	{
		const Egen& a = e[id]; KREV(f.skritt == a.skritt && f.sulten == a.sulten && f.kald == a.kald && f.syk == a.syk, "tallene for " + f.navn); if (f.Tid() < 30 * DOGN) continue; ++fulgt; KREV(f.dager.size() == DAGBOK, "24 dager i dagboken"); const auto d = f.Dagene(D_SKRITT); for (size_t k = 0; k < DAGBOK; ++k) KREV(d[k] == double(a.dag[a.dag.size() - DAGBOK + k]), "dagboken for " + f.navn);
	}
	KREV(fulgt > 0 && s.folk[syk].syk == e[syk].syk && s.folk[syk].syk > 1000 && s.Alt(R_SYKE) > 0 && s.Alt(R_BLESYK) > 0 && s.Alt(R_BLEFRISK) > 0 && s.Verdi(R_SYKE, DOGNET) == double(std::count_if(g.folk.begin(), g.folk.end(), [](const Folk& f) { return f.syk.tyngde > 0; })), "sykdom");
	const std::string L = g.Lagre() + s.Lagre(); Statistikk q; KREV(q.Last(L, g) && q.folk == s.folk, "personene etter lasting");
}

// Sår, stell, redskap og ulver, talt på nytt her av det bygda melder. Statistikken ser ikke hendelsene, så de to vet ikke om hverandre
static void Virkene(long long* sett)
{
	Bygd g; g.Start(60, 50); g.fare = 0; g.NyTing(Slag::Baal, 30, 25); const int l = g.NyTing(Slag::Lager, 22, 22, 3, 2), smia = g.NyTing(Slag::Smie, 36, 20, 4, 3), hytta = g.NyTing(Slag::Legehytte, 18, 28, 3, 2); const Vare gods[] = {KAAL, VED, JERN, KULL}; for (Vare v : gods) g.GiVarer(l, v, 120); const int ute = g.NyTing(Slag::Lager, 46, 25, 3, 2); // og et som ligger mørkt
	for (int i = 0; i < 12; ++i) { const int id = g.NyFolk("V" + std::to_string(i), 28 + i % 6, 28 + i / 6); if (i == 0) g.GiOppgave(id, 37, 21); else if (i == 1) g.GiOppgave(id, 19, 28); else g.GiJobb(id, i < 5 ? Jobb::Vakt : i < 9 ? Jobb::Hogg : Jobb::Baer); }
	// en skole med lærer, og barn i alle aldre. Dagene leses fra barna selv
	const int skole = g.NyTing(Slag::Skole, 24, 36, 4, 3); std::vector<int> barna; for (int i = 0; i < 6; ++i) { barna.push_back(Juks::NyttBarn(g, -1, 27 + i, 31)); g.folk.back().alder = skole::SKOLE_FRA - 2 + i; g.VelgDag(barna.back(), i % 3 == 2 ? skole::Vil::Arbeid : skole::Vil::Skole, Jobb::Baer); } g.VelgLaerer(skole, g.folk[11].id); std::map<int, int> skoledager; std::set<int> voksne; int flest = 0;
	Statistikk s; s.Start(g, g.teller); std::map<int, long long> smidd, ulv; long long saar = 0, stelt = 0, netter = 0; std::set<int> var; std::map<int, int> lapper; (void)smia; (void)hytta;
	for (int i = 0; i < 36 * DOGN; ++i) // tolv netter med ulver, for med åtte kan alle gå fri
	{
		if (i % DOGN == 0) { g.GiVarer(ute, KAAL, std::max(0, 40 - g.ting.at(ute).varer[KAAL])); for (Vare v : gods) if (g.Antall(v) < 60) g.GiVarer(l, v, 60); if (g.verksted.ko.empty()) for (smie::Slag v : {smie::Slag::Spyd, smie::Slag::Skjold}) g.Bestill({smie::Bestilling::Smi, v, g.folk[size_t(2 + i / DOGN % 3)].id}); }
		if (i % (6 * DOGN) == 300 && g.folk.size() > 6) { lege::Saaret(g.folk[6].saar, 60); ++saar; } // ett sår som ulvene ikke har skylden for
		if (i % (5 * DOGN) == 4 * DOGN && !g.verksted.ting.empty()) for (auto& r : g.verksted.ting) if (r.eier >= 0) { if (r.id % 2) r.liv = 1; r.sloev = smie::SLOVT_ETTER; } // slitt nok til at noe skjer
		if (i % (3 * DOGN) == NATT + 20) { const bool vakt = i / (3 * DOGN) % 2; for (int k = 2; k < 5; ++k) g.GiJobb(g.folk[size_t(k)].id, vakt ? Jobb::Vakt : Jobb::Hogg); netter += Juks::Ulver(g); if (vakt) for (auto& u : g.ulver.ulver) u.liv = 1; s.Folg(g, g.teller); } // annenhver gang uten vakter, så ulvene slipper til
		if (const int n = i % (3 * DOGN) - NATT; n > 20 && n < 800 && n % 20 == 0 && !g.ulver.ulver.empty() && g.ulver.rapport.bitt + g.ulver.rapport.felt == 0) { Juks::Flytt(g, g.folk[2].id, g.ulver.ulver[0].x + 1, g.ulver.ulver[0].y); s.Folg(g, g.teller); } // og én møter dem, så det ikke er tilfeldig om noen blir bitt
		var.clear(); for (const Folk& f : g.folk) if (f.stelt) var.insert(f.id);
		g.Tikk(); for (const auto& h : g.hendelser) { if (h.slag == Hendelse::Verksted) ++smidd[h.hva]; if (h.slag == Hendelse::Ulver) { ulv[h.hva] += h.hva == int(ulv::Hendelse::Tok) ? h.tall : 1; } }
		for (const Folk& f : g.folk) stelt += f.stelt && !var.count(f.id); g.hendelser.clear(); s.Folg(g, g.teller); for (const auto& r : g.verksted.ting) lapper[r.id] = r.lapper;
		int inne = 0; for (const Folk& f : g.folk) { inne += f.barn && f.skoledag.gjor == skole::Gjor::Skole; if (f.skolegang.dager) skoledager[f.id] = f.skolegang.dager; if (!f.barn && f.skolegang.dager) voksne.insert(f.id); } flest = std::max(flest, inne);
	}
	using S = smie::Hendelse; using U = ulv::Hendelse; const auto lik = [&](int r, long long n) { KREV(s.Alt(r) == n && n > 0, "virket: " + Rekker()[size_t(r)].navn + " " + std::to_string(s.Alt(r)) + ", bygda sier " + std::to_string(n)); };
	KREV(s.Alt(R_SMIDD) + s.Alt(R_VAAPEN) == smidd[int(S::Laget)] + smidd[int(S::Mester)], "det som er smidd"); long long lappet = 0; for (const auto& [id, n] : lapper) lappet += n; lik(R_LAPPET, lappet); lik(R_BRAKK, smidd[int(S::Brakk)]); KREV(s.Alt(R_SLIPT) > 0, "det som er slipt");
	lik(R_ULVENETTER, netter); lik(R_ULVEMAT, ulv[int(U::Tok)]); lik(R_ULVEBITT, ulv[int(U::Bitt)]); lik(R_ULVEFELT, ulv[int(U::Felt)]); lik(R_STELT, stelt); KREV(s.Alt(R_BLESAARET) >= saar && s.Alt(R_BLESAARET) <= saar + ulv[int(U::Bitt)], "nye sår");
	long long dagene = 0; for (const auto& [id, n] : skoledager) dagene += n; lik(R_SKOLEDAGER, dagene); lik(R_UTLAERT, (long long)(voksne.size())); KREV(flest > 1 && s.Alt(R_HYTTER) >= 0, "ingen gikk på skolen");
	const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(L) && q.Last(L, h, h.teller) && q.Lagre() == s.Lagre(), "virket etter lasting"); for (int i = 0; i < DOGN; ++i) { g.Tikk(); s.Folg(g, g.teller); h.Tikk(); q.Folg(h, h.teller); } KREV(q.Lagre() == s.Lagre(), "virket går annerledes etter lasting");
	{ std::string X = L; for (const Virkerekke& r : Virkerekker()) if (r.nr != R_SYKE) if (const size_t p = X.rfind(" " + std::string(r.noekkel) + " "); p != std::string::npos) X[p + 1] = 'Q'; Bygd k; Statistikk u; KREV(k.Last(X) && u.Last(X, k, k.teller) && u.Alt(R_MAALTID) > 0 && !u.Alt(R_STELT), "en fil fra før disse ble talt"); }
	Husk(s, sett);
}

// Det store kartet: landet folk ser, talt rute for rute
static void Landet(long long* sett)
{
	Bygd g; g.NyVerden(5, 9); Statistikk s; s.Start(g, g.teller); const auto tell = [&] { long long n = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) n += g.Kjent(x, y); return n; }; const long long fra = tell(); const Ting baal = g.ting.at(g.Alle(Slag::Baal)[0]); int lengst = 0;
	for (int i = 0; i < 6 * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 60) g.GiVarer(Lager(g), KAAL, 60); for (Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, Jobb::Utforsk); }
		g.Tikk(); g.hendelser.clear(); s.Folg(g, g.teller); for (const Folk& f : g.folk) lengst = std::max({lengst, std::abs(f.x - baal.x), std::abs(f.y - baal.y)});
		if (i % (DOGN / 3) == 0) { const long long n = tell(); KREV(s.Alt(R_NYTTLAND) == n - fra && g.Sett() == n, "nytt land: " + std::to_string(n - fra) + ", talt " + std::to_string(s.Alt(R_NYTTLAND))); }
	}
	const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(L) && q.Last(L, h, h.teller) && q.Lagre() == s.Lagre(), "det store kartet etter lasting"); h.Tikk(); q.Folg(h, h.teller); g.Tikk(); s.Folg(g, g.teller); KREV(q.Lagre() == s.Lagre(), "det store kartet går annerledes etter lasting");
	KREV(s.Alt(R_NYTTLAND) > 500 && s.rekorder[REK_LAND].tall > 0 && s.rekorder[REK_LENGST].tall >= lengst - 1 && s.rekorder[REK_LENGST].tall <= lengst + 1 && s.Verdi(R_BIOMER, DOGNET) >= 1, "utforsking: lengst " + std::to_string(lengst) + ", rekorden " + std::to_string(s.rekorder[REK_LENGST].tall)); Husk(s, sett);
}

// Det reglene forteller gjennom Tellere: dødsfall, handel, krig og vær. Her er det prøven som gjør det reglene skal gjøre
static void Fortalt(long long* sett)
{
	Bygd g; g.NyDal(4); Tellere t; Statistikk s; s.Start(g, t); const int L = Lager(g); long long start[VARER]; for (int v = 0; v < VARER; ++v) start[v] = g.laget[v]; for (int v = 0; v < VARER; ++v) g.GiVarer(L, Vare(v), 60);
	const auto ut = [&](int v, int n) { g.ting.at(L).varer[v] -= n; g.brukt[v] += n; }; const auto foer = s; int dode = 0;
	for (const Rekke& r : Rekker()) { const int nr = int(&r - Rekker().data()); KREV(s.Hendt(nr) == !r.sent, "det som ikke har hendt, skal ikke vises: " + r.navn); }
	for (int i = 0; i < 3 * DOGN; ++i)
	{
		g.Tikk(); g.hendelser.clear(); t.vaer = i < DOGN ? Vaer::Klart : Vaer(i / 100 % 4);
		if (i % 500 == 300) { for (int v = 0; v < VARER; ++v) { g.GiVarer(L, Vare(v), 9); t.kjopt[v] += 9; if (g.ting.at(L).varer[v] > 12) { ut(v, 5); t.solgt[v] += 5; ut(v, 2); t.tapt[v] += 2; } } ++t.handler; }
		if (i % DOGN == 700) { ++t.drapsforsok; ++t.oppklart; ++t.uoppklart; ++t.angrep; ++t.vunnet; t.fiender += 2; ++t.husbrent; ++t.lyn; }
		if (i % DOGN == 900) for (int k = 0; k < (DODSFALL + 2) / 3 && dode < DODSFALL; ++k) { const int id = g.NyFolk("Test", 20, 20); s.Folg(g, t); std::erase_if(g.folk, [&](const Folk& f) { return f.id == id; }); ++t.dode[dode++]; } // kommer, og er borte ved neste tikk
		s.Folg(g, t);
	}
	KREV(dode == DODSFALL && s.Alt(R_KOM) >= DODSFALL && int(g.folk.size()) == int(foer.folk.size()) + s.Alt(R_KOM) + s.Alt(R_FODT) - s.Alt(R_DRO) - DODSFALL, "de døde er ikke de som dro"); for (int d = 0; d < DODSFALL; ++d) KREV(s.Alt(R_DODE + d) == 1, "dødsårsaken");
	for (int v = 0; v < VARER; ++v) { KREV(s.Alt(R_KJOPT + v) == t.kjopt[v] && s.Alt(R_SOLGT + v) == t.solgt[v] && s.Alt(R_TAPT + v) == t.tapt[v], "handel og tap"); KREV(s.Alt(R_BRUKT + v) == g.brukt[v] - t.solgt[v] - t.tapt[v], "det som er solgt, er ikke brukt her"); KREV(s.Alt(R_LAGET + v) == g.laget[v] - start[v] - t.kjopt[v], "det som er kjøpt, er ikke laget her"); }
	KREV(s.Alt(R_HANDLER) == t.handler && s.Alt(R_FIENDER) == 6 && s.Alt(R_ANGREP) == 3 && s.Alt(R_LYN) == 3, "krig"); double vaer = 0; for (int w = 0; w < int(Vaer::Antall); ++w) vaer += s.Verdi(R_VAER + w, DOGNET); KREV(std::abs(vaer - 100) < 0.5, "været skal bli hundre prosent: " + std::to_string(vaer));
	const std::string A = g.Lagre() + s.Lagre(); Statistikk q; KREV(q.Last(A, g, t) && q.Lagre() == s.Lagre(), "etter lasting med tellere"); g.Tikk(); ++t.angrep; s.Folg(g, t); q.Folg(g, t); KREV(q.Lagre() == s.Lagre() && q.Alt(R_ANGREP) == 4, "går annerledes etter lasting med tellere");
	std::ostringstream o; t.Skriv(o); o << "neste"; { std::istringstream i(o.str()); Tellere u; std::string n; KREV(u.Les(i) && (i >> n) && n == "neste", "tellerne kan ikke leses"); std::ostringstream p; u.Skriv(p); KREV(p.str() + "neste" == o.str(), "tellerne er ikke like etter lesing"); }
	{ std::string X = A; X[X.find("TALL2") + 4] = '9'; Statistikk u; KREV(!u.Last(X, g, t), "en nyere fil"); }
	{ std::istringstream i("5 4 18 1 1 2 3 4 5 11 12 13 14 21 22 23 24 31 32 33 34 99 neste"); Tellere u; std::string n; KREV(u.Les(i) && (i >> n) && n == "neste" && u.dode[4] == 5 && u.dode[5] == 0 && u.kjopt[3] == 14 && u.kjopt[4] == 0 && u.solgt[0] == 21 && u.tapt[3] == 34 && u.venner == 99 && u.uvenner == 0 && u.vaer == Vaer::Regn, "en eldre fil med færre tall"); }
	for (const char* X : {"", "6", "6 5 99 0 1", "6 5 33 0 1 2 3", "9 5 36 0", "6 5 33 7", "6 5 3 0"}) { std::istringstream i(X); Tellere u; u.lyn = 7; KREV(!u.Les(i) && u.lyn == 7, "ødelagte tellere skal ikke leses"); }
	Husk(s, sett);
}

// De døde telles rett fra gravene i bygda, også når ingen gir med tellere, og de er ikke dratt
static void Gravene(long long* sett)
{
	Bygd g; g.NyDal(6); while (g.folk.size() < size_t(DODSFALL) + 3) g.NyFolk("Test", 20, 20); Statistikk s; s.Start(g);
	for (int d = 0; d < DODSFALL; ++d) { KREV(Juks::Do(g, g.folk.back().id, person::Dodsfall(d)), "ingen døde"); g.Tikk(); s.Folg(g); KREV(s.Alt(R_DODE + d) == 1 && s.Alt(R_DRO) == 0, "den døde ble telt som en som dro"); }
	const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(L) && q.Last(L, h), "graver etter lasting"); h.Tikk(); q.Folg(h); for (int d = 0; d < DODSFALL; ++d) KREV(q.Alt(R_DODE + d) == 1, "gamle graver telles på nytt etter lasting");
	Statistikk n; n.Start(h); h.Tikk(); n.Folg(h); KREV(n.Alt(R_DODE) == 0, "graver fra før statistikken begynte");
	const int reist = h.folk.back().id; Juks::Reis(h, reist); h.Tikk(); q.Folg(h); KREV(q.Alt(R_DRO) == 1, "den som drar, dør ikke"); Husk(q, sett);
}

// Den som er ute og reiser, bor her fortsatt: ingen har flyttet ut eller inn, tallene beholdes, og boken sier at hen er her
static void Reisende(long long* sett)
{
	using byskjerm::Svar; int reiser = 0, hjemme = 0, dode = 0; size_t nyheter = 0;
	for (uint32_t fro = 1; fro <= 4; ++fro)
	{
		const std::string hvor = "reisende " + std::to_string(fro); std::mt19937 t(fro); const auto kast = [&](int n) { return int(t() % unsigned(n)); }; Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0);
		{ const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int q = 3, n = 0; q < 12 && n < 5; ++q) for (int x = -q; x <= q && n < 5; x += 5) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + q) >= 0) ++n; }
		Statistikk s; s.Start(g, g.teller); std::set<int> alle; for (const Folk& f : g.folk) alle.insert(f.id); int ny = 0, borte = 0, sendt = 0; std::map<int, long long> skritt;
		for (int i = 0; i < 40 * DOGN; ++i)
		{
			if (i % DOGN == 50) for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 20);
			if (const auto kjente = byskjerm::Kjente(g.utland, g.Vi()); i % (DOGN / 2) == 700 && !kjente.empty() && g.folk.size() > 4)
			{
				const nabo::Bygda vi = g.Vi(); int gods[nabo::GODS] = {}; const int gir = kast(nabo::GODS), n = 1 + kast(2), by = kjente[size_t(kast(int(kjente.size())))]; gods[gir] = std::min(vi.lager[gir], 1 + kast(9)); Svar w; w.hva = Svar::Sendt; w.by = by; w.flokk = g.utland.nesteFlokk; w.folk = n; std::copy_n(gods, int(nabo::GODS), w.tar);
				if (nabo::Handle(g.utland, vi, by, gods, n, nabo::Gods((gir + 1) % nabo::GODS))) { g.Gjennomfor(w); ++reiser; ++sendt; }
			}
			if (i == 21 * DOGN && g.Ute()) { const int id = g.ferder[0].folk[0].id; KREV(s.bok.Finn(id)->skjebne == slekt::Skjebne::Her, hvor + ": boken sier at den reisende har dratt"); }
			const int ute = g.Ute(); g.Tikk(); g.hendelser.clear(); g.bynytt.clear(); s.Folg(g, g.teller); hjemme += g.Ute() < ute;
			std::set<int> naa; for (const Folk* f : slekt::Bosatte(g)) naa.insert(f->id); if (naa != alle) { for (int id : naa) ny += !alle.count(id); for (int id : alle) borte += !naa.count(id); alle = naa; }
			if (g.tikk % STEG == 0)
			{
				// boken har det vi har hørt, og ikke noe annet
				int kjente = 0, tomme = 0; for (int by = 0; by < int(g.utland.vet.size()); ++by) { const nabo::Vet& v = g.utland.vet[size_t(by)]; const auto* l = s.bybok.Finn(by); if (v.dag < 0) { KREV(!l, hvor + ": en by ingen har hørt om"); continue; } ++kjente; tomme += !v.lever; KREV(l && !l->empty() && l->back().dag == v.dag && l->back().folk == (v.lever ? v.folk : 0) && l->back().tillit == v.tillit && l->size() <= size_t(BYPUNKTER), hvor + ": den siste nyheten"); if (l) nyheter = std::max(nyheter, l->size()); for (size_t k = 1; l && k < l->size(); ++k) KREV((*l)[k - 1].dag < (*l)[k].dag, hvor + ": nyhetene er ikke i rekkefølge"); }
				const auto L = Storst(g, s.bybok, 3); int vi = 0; KREV(int(L.size()) == kjente - tomme + 1, hvor + ": listen over byer"); for (size_t k = 0; k < L.size(); ++k) { vi += L[k].by < 0 && L[k].folk == int(alle.size()) && L[k].endring == L[k].folk - 3; KREV(!k || L[k - 1].folk >= L[k].folk, hvor + ": de største står ikke først"); } KREV(vi == 1, hvor + ": bygda selv mangler");
			}
			if (i % 200 == 0)
			{
				long long d = 0; for (int k = 0; k < DODSFALL; ++k) d += s.Alt(R_DODE + k); KREV(s.Alt(R_KOM) + s.Alt(R_FODT) == ny && s.Alt(R_DRO) + d == borte, hvor + ": en reisende ble telt som flyttet"); KREV(s.Alt(R_REISER) == sendt && s.Alt(R_HANDLER) == g.teller.handler, hvor + ": reisene og handlene"); KREV(s.folk.size() == alle.size(), hvor + ": tallene til en reisende er borte");
				for (int id : alle) { KREV(s.folk.count(id) && s.folk[id].skritt >= skritt[id], hvor + ": skrittene begynte på nytt"); skritt[id] = s.folk[id].skritt; const auto* a = s.bok.Finn(id); KREV(a && a->skjebne == slekt::Skjebne::Her && std::none_of(a->liv.begin(), a->liv.end(), [](const slekt::Linje& l) { return l.slag == slekt::Linje::Dro; }), hvor + ": boken"); }
			}
			if (i % (5 * DOGN) == 1500) { const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(L) && q.Last(L, h, h.teller) && q.Lagre() == s.Lagre(), hvor + ": ikke lik etter lasting"); Bygd k = g; Statistikk u = s; for (int j = 0; j < 2 * DOGN; ++j) { k.Tikk(); u.Folg(k, k.teller); h.Tikk(); q.Folg(h, h.teller); } KREV(q.Lagre() == u.Lagre(), hvor + ": går annerledes etter lasting"); }
		}
		for (int k = 0; k < DODSFALL; ++k) dode += int(s.Alt(R_DODE + k)); KREV(s.Verdi(R_FOLK, DOGNET) > 0, hvor + ": folk"); Husk(s, sett);
	}
	printf("  %d reiser ut, %d hjem, %d døde\n", reiser, hjemme, dode); KREV(reiser > 20 && hjemme > 15 && nyheter > 5, "for få reiste, eller for få nyheter");
	Bygd g; g.NyVerden(1, 41); KREV(!g.utland.vet.empty(), "ingen byer"); Bybok b; for (int d = 1; d <= 500; ++d) { g.utland.vet[0].dag = d; g.utland.vet[0].lever = true; g.utland.vet[0].folk = d; b.Folg(g); b.Folg(g); } const auto& l = *b.Finn(0); KREV(l.size() <= size_t(BYPUNKTER) && l.size() >= size_t(BYPUNKTER) / 2 && l.back().dag == 500 && l.front().dag == 1, "en lang historie skal bli tynnere, og beholde begge endene"); for (const auto& n : l) KREV(n.folk == n.dag, "et punkt er blitt endret");
	{ Bybok q; for (const char* X : {"", "\nBYBOK1 ", "\nBYBOK1 1 0 1 1 5", "\nBYBOK1 1 9999 1 1 5 0 1 SLUTT", "\nBYBOK1 1 0 2 1 5 0 1 1 5 0 1 SLUTT", "\nBYBOK1 1 0 1 900 5 0 1 SLUTT"}) KREV(!q.Last(X, g) && q.Alle().empty(), "en ødelagt bok ble lest"); }
}

// To som legger fra seg i samme tikk som de bestemmer seg, får hver sitt, også når det er på samme lager (funnet av Codex, PR 150)
static void Samtidig()
{
	for (int delt = 0; delt < 2; ++delt) for (int ida : {2, 3}) for (int vare : {int(VED), int(STEIN)})
	{
		Bygd g; g.Start(12, 12); g.NyTing(Slag::Lager, 2, 2, 3, 2); if (delt) g.NyTing(Slag::Lager, 7, 2, 3, 2); g.NyFolk("Bo", 2, 3); g.NyFolk("Ida", delt ? 7 : 3, 3); const int har[] = {3, ida}; for (size_t i = 0; i < 2; ++i) { Folk& f = g.folk[i]; f.vare = i ? vare : int(VED); f.antall = har[i]; g.laget[f.vare] += har[i]; }
		Statistikk s; s.Start(g); g.Tikk(); s.Folg(g); KREV(g.Antall(VED) + g.Antall(STEIN) == 3 + ida && s.Alt(R_LEVERT) == 3 + ida, "to leverer samtidig: summen"); for (size_t i = 0; i < 2; ++i) KREV(s.folk.at(g.folk[i].id).levert == har[i], "to leverer samtidig: hver sin del"); long long inn = 0; for (const auto& [id, q] : s.steder) inn += q.inn; KREV(inn == 3 + ida, "to leverer samtidig: lagrene");
	}
}

// Hva de voksne bruker dagen til, behovene, humøret og vennskapene, talt på nytt her
static void Dagen(long long* sett)
{
	Bygd g; g.NyDal(6); Statistikk s; s.Start(g); long long bruk[BRUK] = {}, alt = 0, uhell = 0, stupt = 0, venner = 0, uvenner = 0, forsont = 0, prat = 0; std::map<int, bool> sov; const int L = Lager(g);
	const auto er = [&](int a, int b) { const int x = int(person::Til(g.Finn(a)->person, b)), y = int(person::Til(g.Finn(b)->person, a)); return std::min(x, y); };
	std::map<std::pair<int, int>, int> par; const auto ids = [&] { std::vector<int> v; for (const Folk& f : g.folk) v.push_back(f.id); return v; }; auto foer = ids(); for (int a : foer) for (int b : foer) if (a < b) par[{a, b}] = er(a, b);
	for (int i = 0; i < 25 * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 60) g.GiVarer(L, KAAL, 60); if (i == 0) for (int k = 0; k < 8; ++k) g.NyFolk("Test" + std::to_string(k), 20 + k, 20); int n = 0; for (Folk& f : g.folk) { const int j[] = {1, 2, 3, 6}; if (!f.barn) g.GiJobb(f.id, n % 5 == 4 ? Jobb::Ingen : Jobb(j[n % 4])); ++n; } }
		if (i == 5 * DOGN + 50) for (int k : {0, 2, 3, 4}) g.folk[size_t(k)].behov.tall[int(behov::Slag::Do)] = behov::Prosent(1) / 2; if (i == 7 * DOGN + 50) g.folk[1].behov.tall[int(behov::Slag::Sovn)] = 1; // noen som har ventet for lenge
		if (i == 9 * DOGN) for (int k : {0, 1}) person::Endre(g.folk[size_t(k)].person, g.folk[size_t(1 - k)].id, g.folk[size_t(1 - k)].navn, -200, person::Aarsak::Svik, g.Dag()); if (i == 12 * DOGN) for (int k : {0, 1}) person::Endre(g.folk[size_t(k)].person, g.folk[size_t(1 - k)].id, g.folk[size_t(1 - k)].navn, 200, person::Aarsak::Hjelp, g.Dag());
		g.Tikk(); for (const Hendelse& h : g.hendelser) { uhell += h.slag == Hendelse::Uhell; stupt += h.slag == Hendelse::Sovnet; } g.hendelser.clear(); s.Folg(g);
		for (const Folk& f : g.folk) { if (f.barn || std::find(foer.begin(), foer.end(), f.id) == foer.end()) continue; ++alt; const bool sover = f.plan.gjor == Gjor::Sov && f.bane.empty() && !f.steg; bruk[LEDIG] += f.plan.gjor == Gjor::Ingenting && f.fritid != Fritid::Prat; bruk[SOVER] += sover; bruk[ARBEIDER] += f.plan.gjor == Gjor::Arbeid && f.plan.begynt; bruk[FRAKTER] += f.plan.gjor == Gjor::Hent || f.plan.gjor == Gjor::Lever; bruk[STELLER] += f.plan.gjor == Gjor::Dekk && f.plan.begynt && f.plan.behov != int(behov::Slag::Prat); }
		const auto naa = ids(); for (int a : naa) for (int b : naa) if (a < b) { const int n = er(a, b); const auto q = par.find({a, b}); if (q != par.end()) { venner += n > 0 && q->second <= 0; uvenner += n < 0 && q->second >= 0; forsont += n >= 0 && q->second < 0; } par[{a, b}] = n; }
		foer = naa;
	}
	KREV(s.Alt(R_DRO) == 0 && s.Alt(R_FODT) + s.Alt(R_KOM) >= 8, "noen dro, så dagene kan ikke sammenlignes"); long long egen[BRUK] = {}; for (auto& [id, f] : s.folk) if (!g.Finn(id)->barn) { egen[LEDIG] += f.fri; egen[SOVER] += f.sover; egen[ARBEIDER] += f.arbeid; egen[FRAKTER] += f.frakter; egen[STELLER] += f.steller; egen[PRATER] += f.prater; prat += f.prat; }
	double sum = 0; for (int k = 0; k < BRUK; ++k) { sum += s.Verdi(R_TID + k, ALT); if (bruk[k]) KREV(egen[k] == bruk[k] && std::abs(s.Verdi(R_TID + k, ALT) - 100.0 * double(bruk[k]) / double(alt)) < 0.3, "dagen: " + Rekker()[size_t(R_TID + k)].navn + " " + std::to_string(egen[k]) + " av " + std::to_string(bruk[k]) + ", vist " + std::to_string(s.Verdi(R_TID + k, ALT))); }
	KREV(std::abs(sum - 100) < 0.5, "dagen skal bli hundre prosent: " + std::to_string(sum)); for (int rom = 0; rom < TIDSROM; ++rom) { std::vector<double> t; for (int k = 0; k < BRUK; ++k) { const auto v = s.Kurve(R_TID + k, rom); t.resize(v.size()); for (size_t i = 0; i < v.size(); ++i) { KREV(v[i] >= 0, "dagen: under null"); t[i] += v[i]; } } for (double v : t) KREV(std::abs(v - 100) < 1, "dagen: et punkt er " + std::to_string(v)); }
	KREV(uhell > 0 && s.Alt(R_UHELL) == uhell, "uhell: " + std::to_string(uhell) + ", talt " + std::to_string(s.Alt(R_UHELL))); KREV(stupt > 0 && s.Alt(R_SOVNET) == stupt, "stupt av trøtthet: " + std::to_string(stupt) + ", talt " + std::to_string(s.Alt(R_SOVNET)));
	KREV(venner > 0 && s.Alt(R_VENNER) == venner && uvenner > 0 && s.Alt(R_UVENNER) == uvenner && forsont > 0 && s.Alt(R_FORSONT) == forsont, "vennskap: " + std::to_string(venner) + " " + std::to_string(uvenner) + " " + std::to_string(forsont) + ", talt " + std::to_string(s.Alt(R_VENNER)) + " " + std::to_string(s.Alt(R_UVENNER)) + " " + std::to_string(s.Alt(R_FORSONT)));
	int n = 0; for (int a : foer) for (int b : foer) if (a < b) n += er(a, b) > 0; long long to = 0; for (auto& [id, f] : s.folk) to += f.venner; KREV(to == 2 * n && s.Verdi(R_VENNEPAR, DOGNET) == n, "vennene til hver"); KREV(prat <= 2.02 * double(s.Alt(R_PRAT)) && prat >= s.Alt(R_PRAT), "en prat har to: " + std::to_string(prat) + " av " + std::to_string(s.Alt(R_PRAT)));
	double humor = 0, sovn = 0; Bygd k = g; Statistikk u = s; while (k.tikk % STEG) { k.Tikk(); u.Folg(k); } for (const Folk& f : k.folk) { humor += k.Humor(f); sovn += 100.0 * f.behov.tall[int(behov::Slag::Sovn)] / behov::FULLT; } KREV(std::abs(u.Verdi(R_HUMOR, DOGNET) - humor / double(k.folk.size())) < 3 && std::abs(u.Verdi(R_BEHOV + int(behov::Slag::Sovn) - 1, DOGNET) - sovn / double(k.folk.size())) < 0.2, "humør og søvn");
	const std::string A = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(A) && q.Last(A, h) && q.Lagre() == s.Lagre(), "dagen etter lasting"); for (int i = 0; i < 2 * DOGN; ++i) { h.Tikk(); q.Folg(h); g.Tikk(); s.Folg(g); } KREV(q.Lagre() == s.Lagre(), "vennskap og dagen går annerledes etter lasting");
	{
		// en fil fra før dagen ble delt i åtte: tre tall færre, og ellers lik
		std::string X = g.Lagre() + s.Lagre(); size_t p = X.find("TALL2") + 5; X[p - 1] = '1'; for (int k = 0; k < 9 + VARER; ++k) p = X.find(' ', p + 1); size_t e = p; for (int k = 0; k < BRUK - 5 + 2; ++k) e = X.find(' ', e + 1); X.erase(p, e - p);
		Statistikk u; KREV(u.Last(X, g) && u.Alt(R_MAALTID) == s.Alt(R_MAALTID) && u.Kurve(R_FOLK, ALT) == s.Kurve(R_FOLK, ALT) && u.folk == s.folk, "en eldre fil");
	}
	// bitre fiender blir det ikke av seg selv her
	person::Endre(g.folk[2].person, g.folk[3].id, g.folk[3].navn, -200, person::Aarsak::Svik, g.Dag()); for (int i = 0; i < DOGN + STEG; ++i) { g.Tikk(); s.Folg(g); } Husk(s, sett);
}

int main()
{
	// rekkene har hver sin nøkkel, og alle har navn
	{ std::set<std::string> n; for (const Rekke& r : Rekker()) { n.insert(r.noekkel); KREV(!r.navn.empty() && !r.noekkel.empty() && r.noekkel.find(' ') == std::string::npos, "rekke uten navn eller nøkkel"); } KREV(int(n.size()) == REKKER, "to rekker har samme nøkkel"); for (int i = 0; i < REKORDER; ++i) KREV(!Rekordnavn(i).empty() && Rekordenhet(i), "rekord uten navn"); }

	size_t stoerst = 0; long long sett[REKKER] = {}; Samtidig();
	double tid = 0.0; long long tikk = 0;
	for (int fro = 1; fro <= 12; ++fro)
	{
		const std::string hvor = "dal " + std::to_string(fro); std::mt19937 t(static_cast<unsigned>(fro)); Bygd g; g.NyDal(uint32_t(fro)); Statistikk s; s.Start(g, g.teller); Regnskap r(g); Bygd uten = g; std::mt19937 t2(static_cast<unsigned>(fro)); Regnskap r2(g);
		const int dager = fro <= 2 ? 130 : 40; const bool hjelp = fro < 9; // de siste får ingenting, så noen sulter, fryser og drar
		for (int i = 0; i < dager * DOGN; ++i)
		{
			if (hjelp && i % (DOGN / 2) == 100 && i < 60 * DOGN) { Styr(g, r, t); s.Folg(g, g.teller); r.Etter(s); /* gaven ses for seg, så den ikke skjuler et tre noen begynner på og feller i samme tikk */ if (fro % 4 == 1) Styr(uten, r2, t2); } if (i >= 60 * DOGN && i % DOGN == 0 && g.Antall(KAAL) < 60) { g.GiVarer(Lager(g), KAAL, 60); r.gitt[KAAL] += 60; if (fro % 4 == 1) uten.GiVarer(Lager(uten), KAAL, 60); }
			if (fro % 4 == 1) { uten.Tikk(); uten.hendelser.clear(); }
			g.Tikk(); r.Ulver(g); g.hendelser.clear(); const auto a = std::chrono::steady_clock::now(); s.Folg(g, g.teller); tid += std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); ++tikk; r.Etter(s);
			if (i % 997 == 0) r.Se(g, s, hvor);
			if (g.tikk % STEG == 0) for (int v = 0; v < VARER; ++v) KREV(s.Verdi(R_LAGER + v, DOGNET) == g.Antall(Vare(v)), hvor + ": lageret");
			if (i % (17 * DOGN) == 5 * DOGN)
			{
				const auto bygd = g.Lagre(), tallene = s.Lagre(), L = bygd + tallene; stoerst = std::max(stoerst, tallene.size()); Bygd h; Statistikk q; KREV(h.Last(L) && h.Lagre() == bygd, hvor + ": bygda kan ikke lastes med statistikk bak"); KREV(q.Last(L, h, h.teller), hvor + ": statistikken kan ikke lastes"); KREV(q.Lagre() == tallene, hvor + ": statistikken er ikke lik etter lasting");
				if (i < 60 * DOGN) { Bygd k = g; Statistikk u = s; for (int j = 0; j < DOGN; ++j) { k.Tikk(); u.Folg(k, k.teller); h.Tikk(); q.Folg(h, h.teller); } KREV(q.Lagre() == u.Lagre(), hvor + ": statistikken går annerledes etter lasting"); }
			}
		}
		r.Se(g, s, hvor); if (fro % 4 == 1) KREV(uten.Lagre() == g.Lagre(), hvor + ": bygda går annerledes når statistikken følger med");
		// ingenting blir borte når punktene slås sammen, og det nære tidsrommet er aldri mer enn det lange
		for (int k = 0; k < REKKER; ++k)
		{
			const Type y = Rekker()[size_t(k)].type; sett[k] += y == Type::Nivaa ? [&] { const auto a = s.Kurve(k, ALT); return *std::max_element(a.begin(), a.end()) > 0; }() : s.Alt(k); const auto alle = s.Kurve(k, ALT); KREV(alle.size() <= PUNKTER + 1 && alle.size() > PUNKTER / 2, hvor + ": for mange eller for få punkter");
			if (y != Type::Nivaa) { KREV(std::abs(s.Verdi(k, ALT) + 1e-9 - double(s.Alt(k))) < STEG * 10 + 1, hvor + ": noe ble borte: " + Rekker()[size_t(k)].navn); KREV(s.Verdi(k, DOGNET) <= s.Verdi(k, AARET) + 1e-9 && s.Verdi(k, AARET) <= s.Verdi(k, TI_AAR) + 1e-9 && s.Verdi(k, TI_AAR) <= s.Verdi(k, ALT) + 1e-9, hvor + ": tidsrommene stemmer ikke: " + Rekker()[size_t(k)].navn); }
			if (y == Type::Sum) KREV(alle.back() == s.Verdi(k, ALT), hvor + ": summen ender feil");
		}
		KREV(std::abs(s.Siden(ALT, int(s.Kurve(0, ALT).size())) - dager) < 0.02, hvor + ": tidsaksen"); KREV(std::abs(s.Siden(AARET, PUNKTER) - 4 * AARSDAGER) < 0.11, hvor + ": året");
		KREV(s.rekorder[REK_FOLK].tall >= (long long)(g.folk.size()), hvor + ": rekorden for folk"); for (auto& [id, f] : s.folk) KREV(f.skritt <= s.rekorder[REK_SKRITT].tall + 400, hvor + ": noen har gått lenger enn rekorden");

		// ødelagte og gamle filer
		if (fro > 3) continue;
		{
			// rekordene vet hvem som satte dem, og en fil fra før det ble lagret, finner fram på navnet
			int satt = 0; for (int k = 0; k < REKORDER; ++k) { const Rekord& R1 = s.rekorder[k]; KREV((R1.hvem > 0) == !R1.navn.empty() && (!R1.hvem || (s.bok.Finn(R1.hvem) && s.bok.Finn(R1.hvem)->navn == R1.navn)), hvor + ": rekorden peker på feil person"); satt += R1.hvem > 0; } KREV(satt > 3, hvor + ": ingen har satt rekorder");
			std::string X = g.Lagre() + s.Lagre(); const size_t p = X.find("\nREKHVEM1 "), e = X.find("\nTALL2 "); KREV(p != std::string::npos && p < e, hvor + ": delen mangler"); X.erase(p, e - p); Statistikk q; KREV(q.Last(X, g, g.teller), hvor + ": filen uten hvem"); for (int k = 0; k < REKORDER; ++k) { int like = 0; for (const auto& [id, a] : s.bok.Alle()) like += a.navn == s.rekorder[k].navn; KREV(q.rekorder[k].hvem == (like == 1 ? s.rekorder[k].hvem : 0), hvor + ": feil person ut fra navnet"); }
		}
		const std::string B = g.Lagre(), L = B + s.Lagre(); { Statistikk q; KREV(!q.Last(B, g, g.teller), hvor + ": en fil uten statistikk"); g.Tikk(); q.Folg(g, g.teller); KREV(q.folk.size() == g.folk.size(), hvor + ": begynner ikke på nytt"); }
		{ std::string X = L; const size_t p = X.find(" skritt "); X.replace(p, 8, " gammel "); Statistikk q; KREV(q.Last(X, g, g.teller) && q.Alt(R_SKRITT) == 0 && q.Alt(R_MAALTID) == s.Alt(R_MAALTID) && q.Kurve(R_FOLK, AARET) == s.Kurve(R_FOLK, AARET), hvor + ": en rekke som er borte eller ny, ødelegger de andre"); }
		for (size_t n = B.size() + 1; n + 1 < L.size(); n += 1 + (L.size() - B.size()) / 300) { Statistikk q; KREV(!q.Last(std::string_view(L).substr(0, n), g), hvor + ": en halv fil ble lest"); }
		const int skader = fro <= 2 || std::getenv("GARD_ALLE_FRO") ? 400 : 80;
		for (int i = 0; i < skader; ++i) { std::string X = L; for (int k = 0; k < 3; ++k) X[B.size() + 8 + t() % (L.size() - B.size() - 8)] = "0123456789 -*x"[t() % 14]; Statistikk q; q.Last(X, g, g.teller); q.Folg(g, g.teller); for (int k = 0; k < REKKER; ++k) KREV(q.Kurve(k, int(t() % TIDSROM)).size() <= PUNKTER + 1, "kurve"); q.Lagre(); }
	}
	Skogen(sett); Dagen(sett); Personene(); Landet(sett); Berget(sett); Virkene(sett); Fortalt(sett); Gravene(sett); Reisende(sett);
	for (int k = 0; k < REKKER; ++k) KREV(sett[k] > 0, "rekken ble aldri noe annet enn null: " + Rekker()[size_t(k)].navn);
	KREV(stoerst < 400000, "filen er for stor"); printf("%d rekker, høyst %zu KB i filen, %.1f mikrosekunder per tikk\n", int(REKKER), stoerst / 1024, tid / tikk * 1e6);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
