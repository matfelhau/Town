// Prøver at statistikken stemmer med det som faktisk skjer i bygda, at historiene aldri mister noe eller vokser, og at den tåler lagring.
// g++ -std=c++20 -O2 -pthread Tester/statistikk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/statistikk && /tmp/statistikk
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
	long long ulvene = 0; void Ulver(const Bygd& g) { for (const auto& h : g.hendelser) if (h.slag == Hendelse::Ulver && h.hva == int(ulv::Hendelse::Tok)) ulvene += h.tall; } // maten ulvene tok
	void Etter(const Statistikk& s) { for (auto& [id, f] : sist) if (!s.folk.count(id)) { for (int v = 0; v < VARER; ++v) borte.laget[v] += f.laget[v]; borte.levert += f.levert; borte.maaltid += f.maaltid; borte.skritt += f.skritt; for (int v = 0; v < VARER; ++v) borte.spist[v] += f.spist[v]; } sist = s.folk; }
	void Se(const Bygd& g, const Statistikk& s, const std::string& hvor)
	{
		long long borteMat = 0; Ferd a = borte; for (auto& [id, f] : s.folk) { for (int v = 0; v < VARER; ++v) a.laget[v] += f.laget[v]; a.levert += f.levert; a.maaltid += f.maaltid; a.skritt += f.skritt; for (int v = 0; v < VARER; ++v) a.spist[v] += f.spist[v]; }
		for (int v = 0; v < VARER; ++v) if (Mat(v)) { const long long rest = s.Alt(R_BRUKT + v) - a.spist[v]; KREV(rest >= 0, hvor + ": folkene har spist " + std::to_string(a.spist[v]) + " " + Varenavn(v)); borteMat += rest; } KREV(borteMat == ulvene, hvor + ": maten som ikke ble spist, er " + std::to_string(borteMat) + ", og ulvene tok " + std::to_string(ulvene));
		for (auto& [id, f] : s.folk)
		{
			long long j = 0; for (long long t : f.jobbtid) j += t; KREV(j == f.arbeid, hvor + ": tiden i hver jobb"); KREV(f.dager.size() <= DAGBOK && f.Dagene(D_METT).size() == f.dager.size() + 1, hvor + ": dagboken"); for (double p : f.Dagene(D_METT)) KREV(p >= 0 && p <= 100, hvor + ": metthet"); for (double p : f.Dagene(D_ARBEID)) KREV(p >= 0 && p <= 100, hvor + ": arbeid");
			if (f.dager.size() < DAGBOK) { double n = 0; for (double p : f.Dagene(D_SKRITT)) n += p; KREV(n == double(f.skritt), hvor + ": skrittene i dagboken"); }
		}
		for (int v = 0; v < VARER; ++v)
		{
			KREV(s.Alt(R_LAGET + v) == g.laget[v] - foerLaget[v], hvor + ": laget stemmer ikke for " + Varenavn(v)); KREV(s.Alt(R_BRUKT + v) == g.brukt[v] - foerBrukt[v], hvor + ": brukt stemmer ikke for " + Varenavn(v));
			KREV(a.laget[v] + gitt[v] == s.Alt(R_LAGET + v), hvor + ": folkene har laget " + std::to_string(a.laget[v]) + " av " + std::to_string(s.Alt(R_LAGET + v) - gitt[v]) + " " + Varenavn(v));
		}
		KREV(int(g.folk.size()) == foerFolk + s.Alt(R_FODT) + s.Alt(R_KOM) - s.Alt(R_DRO), hvor + ": folketallet går ikke opp"); KREV(s.folk.size() == g.folk.size(), hvor + ": feil antall personer");
		KREV(a.levert == s.Alt(R_LEVERT), hvor + ": levert"); KREV(a.maaltid == s.Alt(R_MAALTID), hvor + ": måltider"); KREV(a.skritt == s.Alt(R_SKRITT), hvor + ": skritt"); KREV(s.Alt(R_MAALTID) == s.Alt(R_BRUKT + int(FISK)) + s.Alt(R_BRUKT + int(KAAL)) + s.Alt(R_BRUKT + int(BAER)) - ulvene, hvor + ": hvert måltid er én vare");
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
	Statistikk s; s.Start(g); const int start = g.ting.at(Lager(g)).sum(); std::map<int, Slag> foer; for (auto& [id, t] : g.ting) foer[id] = t.slag; long long plantet = 0, vokst = 0, felt = 0; g.GiVarer(Lager(g), KAAL, 100); g.GiVarer(Lager(g), VED, 60); g.GiVarer(Lager(g), STEIN, 60);
	for (int i = 0; i < 24 * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 60) g.GiVarer(Lager(g), KAAL, 60); const Jobb J[] = {Jobb::Skog, Jobb::Sank, Jobb::Baer, Jobb::Skog}; int n = 0; for (Folk& f : g.folk) if (!f.barn) { g.GiJobb(f.id, g.Alle(Slag::Tomt).empty() ? J[n % 4] : Jobb::Bygg); ++n; } }
		g.Tikk(); g.hendelser.clear(); s.Folg(g);
		for (auto& [id, t] : g.ting) { const auto q = foer.find(id); if (q == foer.end()) { plantet += t.slag == Slag::Plante; foer[id] = t.slag; } else if (q->second != t.slag) { vokst += q->second == Slag::Plante && t.slag == Slag::Tre; felt += q->second == Slag::Tre && t.slag == Slag::Spire; q->second = t.slag; } }
	}
	long long p = 0, f = 0; for (auto& [id, a] : s.folk) { p += a.plantet; f += a.felt; } KREV(s.Alt(R_DRO) == 0, "noen dro fra skogen, så tallene kan ikke sammenlignes");
	KREV(plantet > 5 && s.Alt(R_PLANTET) == plantet && p == plantet, "plantede trær: " + std::to_string(plantet) + ", talt " + std::to_string(s.Alt(R_PLANTET)) + ", av folkene " + std::to_string(p));
	KREV(vokst > 0 && s.Alt(R_VOKST) == vokst, "trær som har vokst opp: " + std::to_string(vokst)); KREV(s.Alt(R_FELT) == felt && f == felt, "felte trær: " + std::to_string(felt) + ", av folkene " + std::to_string(f)); KREV(s.Alt(R_BYGDHYTTE) == 2 && s.Verdi(R_HYTTER, DOGNET) == 2, "to hytter er bygget");
	KREV(s.steder[Lager(g)].inn - s.steder[Lager(g)].ut == g.ting.at(Lager(g)).sum() - start, "lageret: inn minus ut er ikke det som ligger der");
	for (int id : {hytte, sank}) { const Ting& t = g.ting.at(id); const Sted& q = s.steder[id]; KREV(q.inn > 0 && q.inn - q.ut == t.sum(), "hytta: inn " + std::to_string(q.inn) + ", ut " + std::to_string(q.ut) + ", ligger der " + std::to_string(t.sum())); }
	KREV(s.Alt(R_LAGET + BAER) == g.laget[BAER] && s.Alt(R_LAGET + BAER) > 0, "bær"); Husk(s, sett);
}

// Gruven og smien: varene som kommer opp av fjellet, blir skrevet på dem som hentet dem, og det smeden bruker, telles
static void Berget(long long* sett)
{
	Bygd g; g.Start(40, 24); g.NyTing(Slag::Baal, 10, 12); const int l = g.NyTing(Slag::Lager, 6, 8, 3, 2), gruve = g.NyTing(Slag::Gruvehus, 24, 8, 3, 2), smia = g.NyTing(Slag::Smie, 14, 7, 4, 3); g.GiVarer(l, VED, 140); g.GiVarer(l, KAAL, 140);
	for (int i = 0; i < 7; ++i) { const int id = g.NyFolk("F" + std::to_string(i), 9 + i, 14); if (i < 3) g.GiOppgave(id, 24, 8); else if (i < 5) g.GiOppgave(id, 14, 7); else g.GiJobb(id, Jobb::Baer); }
	smie::Gruve& b = g.gruver[gruve] = smie::NyGruve(5); b.dybde = 4; for (int d = 0; d < 3; ++d) b.fjell[size_t(d)] = {}; // nede ved krystallene
	Statistikk s; s.Start(g); for (int i = 0; i < 12 * DOGN; ++i) { if (i % DOGN == 0) { if (g.Mat() < 80) g.GiVarer(l, KAAL, 60); if (g.Antall(VED) < 60) g.GiVarer(l, VED, 60); } g.Tikk(); g.hendelser.clear(); s.Folg(g); }
	if (int& k = g.ting.at(l).varer[KRYSTALL]; k > 0) { --k; ++g.brukt[KRYSTALL]; s.Folg(g); } // ingenting bruker krystaller ennå, så prøven tar én
	for (int v : {int(STEIN), int(JERN), int(KULL), int(KRYSTALL)}) { long long n = 0; for (auto& [id, f] : s.folk) n += f.laget[v]; KREV(n == g.laget[v] && s.Alt(R_LAGET + v) == n && n > 0, std::string("gruven: ") + Varenavn(v) + " " + std::to_string(g.laget[v]) + ", av folkene " + std::to_string(n)); }
	KREV(s.Alt(R_BRUKT + JERN) == g.brukt[JERN] && g.brukt[JERN] > 0 && s.Verdi(R_HYTTER, DOGNET) == 1, "smien: jernet som er brukt"); (void)smia; Husk(s, sett);
}

// Hver person, talt på nytt her: skritt, mat, sult, kulde og sykdom dag for dag
static void Personene()
{
	Bygd g; g.NyDal(4); Statistikk s; s.Start(g); struct Egen { int x, y; long long sulten = 0, kald = 0, skritt = 0, syk = 0; std::vector<long long> dag; }; std::map<int, Egen> e; for (const Folk& f : g.folk) e[f.id] = {f.x, f.y}; const int syk = g.folk[0].id; int dag = g.Dag();
	for (int i = 0; i < 30 * DOGN; ++i)
	{
		if (i % DOGN == 0) { for (Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, Jobb((i / DOGN + f.id) % JOBBER)); if (g.Mat() < 20 && i / DOGN % 6) g.GiVarer(Lager(g), KAAL, 20); }
		if (i == 1000) s.Om(syk, true, 2, 1); if (i == 9000) s.Om(syk, false, 3, 1); if (i == 50) s.Om(99999, true, 1, 1); // en som ikke finnes
		g.Tikk(); g.hendelser.clear(); s.Folg(g);
		for (const Folk& f : g.folk) { const auto q = e.find(f.id); if (q == e.end()) { e[f.id] = {f.x, f.y}; continue; } Egen& a = q->second; const int n = std::max(std::abs(f.x - a.x), std::abs(f.y - a.y)); if (n <= 2) a.skritt += n; a.x = f.x; a.y = f.y; a.sulten += f.sult < tall::SULT_SPISER; a.kald += f.kald(); a.syk += f.id == syk && i >= 1000 && i < 9000; }
		if (g.Dag() != dag) { dag = g.Dag(); for (auto& [id, a] : e) { long long n = a.skritt; for (long long d : a.dag) n -= d; a.dag.push_back(n); } }
	}
	int fulgt = 0; for (auto& [id, f] : s.folk)
	{
		const Egen& a = e[id]; KREV(f.skritt == a.skritt && f.sulten == a.sulten && f.kald == a.kald && f.syk == a.syk, "tallene for " + f.navn); if (f.Tid() < 30 * DOGN) continue; ++fulgt; KREV(f.dager.size() == DAGBOK, "24 dager i dagboken"); const auto d = f.Dagene(D_SKRITT); for (size_t k = 0; k < DAGBOK; ++k) KREV(d[k] == double(a.dag[a.dag.size() - DAGBOK + k]), "dagboken for " + f.navn);
	}
	KREV(fulgt > 0 && s.folk[syk].syk == 8000 && s.folk[syk].venner == 3 && s.folk[syk].uvenner == 1 && s.Alt(R_SYKE) > 0 && s.Verdi(R_SYKE, DOGNET) == 0 && !s.folk.count(99999), "sykdom og venner");
	const std::string L = g.Lagre() + s.Lagre(); Statistikk q; KREV(q.Last(L, g) && q.folk == s.folk, "personene etter lasting");
}

// Det store kartet: landet folk ser, talt rute for rute
static void Landet(long long* sett)
{
	Bygd g; g.NyVerden(5, 9); Statistikk s; s.Start(g); const auto tell = [&] { long long n = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) n += g.Kjent(x, y); return n; }; const long long fra = tell(); const Ting baal = g.ting.at(g.Alle(Slag::Baal)[0]); int lengst = 0;
	for (int i = 0; i < 6 * DOGN; ++i)
	{
		if (i % DOGN == 0) { if (g.Mat() < 60) g.GiVarer(Lager(g), KAAL, 60); for (Folk& f : g.folk) if (!f.barn) g.GiJobb(f.id, Jobb::Utforsk); }
		g.Tikk(); g.hendelser.clear(); s.Folg(g); for (const Folk& f : g.folk) lengst = std::max({lengst, std::abs(f.x - baal.x), std::abs(f.y - baal.y)});
		if (i % (DOGN / 3) == 0) { const long long n = tell(); KREV(s.Alt(R_NYTTLAND) == n - fra && g.Sett() == n, "nytt land: " + std::to_string(n - fra) + ", talt " + std::to_string(s.Alt(R_NYTTLAND))); }
	}
	const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk q; KREV(h.Last(L) && q.Last(L, h) && q.Lagre() == s.Lagre(), "det store kartet etter lasting"); h.Tikk(); q.Folg(h); g.Tikk(); s.Folg(g); KREV(q.Lagre() == s.Lagre(), "det store kartet går annerledes etter lasting");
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
		if (i % DOGN == 700) { ++t.venner; ++t.uvenner; ++t.forsont; ++t.drapsforsok; ++t.oppklart; ++t.uoppklart; ++t.angrep; ++t.vunnet; t.fiender += 2; s.Om(g.folk[0].id, true, 1, 1); ++t.husbrent; ++t.lyn; }
		if (i % DOGN == 900 && dode < DODSFALL) for (int k = 0; k < 2; ++k) { const int id = g.NyFolk("Test", 20, 20); s.Folg(g, t); std::erase_if(g.folk, [&](const Folk& f) { return f.id == id; }); ++t.dode[dode++]; } // kommer, og er borte ved neste tikk
		s.Folg(g, t);
	}
	KREV(dode == DODSFALL && s.Alt(R_KOM) >= DODSFALL && int(g.folk.size()) == int(foer.folk.size()) + s.Alt(R_KOM) + s.Alt(R_FODT) - s.Alt(R_DRO) - DODSFALL, "de døde er ikke de som dro"); for (int d = 0; d < DODSFALL; ++d) KREV(s.Alt(R_DODE + d) == 1, "dødsårsaken");
	for (int v = 0; v < VARER; ++v) { KREV(s.Alt(R_KJOPT + v) == t.kjopt[v] && s.Alt(R_SOLGT + v) == t.solgt[v] && s.Alt(R_TAPT + v) == t.tapt[v], "handel og tap"); KREV(s.Alt(R_BRUKT + v) == g.brukt[v] - t.solgt[v] - t.tapt[v], "det som er solgt, er ikke brukt her"); KREV(s.Alt(R_LAGET + v) == g.laget[v] - start[v] - t.kjopt[v], "det som er kjøpt, er ikke laget her"); }
	KREV(s.Alt(R_HANDLER) == t.handler && s.Alt(R_FIENDER) == 6 && s.Alt(R_ANGREP) == 3 && s.Alt(R_LYN) == 3 && s.Alt(R_VENNER) == 3, "krig og vennskap"); double vaer = 0; for (int w = 0; w < int(Vaer::Antall); ++w) vaer += s.Verdi(R_VAER + w, DOGNET); KREV(std::abs(vaer - 100) < 0.5, "været skal bli hundre prosent: " + std::to_string(vaer));
	const std::string A = g.Lagre() + s.Lagre(); Statistikk q; KREV(q.Last(A, g, t) && q.Lagre() == s.Lagre(), "etter lasting med tellere"); g.Tikk(); ++t.angrep; s.Folg(g, t); q.Folg(g, t); KREV(q.Lagre() == s.Lagre() && q.Alt(R_ANGREP) == 4, "går annerledes etter lasting med tellere");
	std::ostringstream o; t.Skriv(o); o << "neste"; { std::istringstream i(o.str()); Tellere u; std::string n; KREV(u.Les(i) && (i >> n) && n == "neste", "tellerne kan ikke leses"); std::ostringstream p; u.Skriv(p); KREV(p.str() + "neste" == o.str(), "tellerne er ikke like etter lesing"); }
	{ std::istringstream i("5 4 18 1 1 2 3 4 5 11 12 13 14 21 22 23 24 31 32 33 34 99 neste"); Tellere u; std::string n; KREV(u.Les(i) && (i >> n) && n == "neste" && u.dode[4] == 5 && u.dode[5] == 0 && u.kjopt[3] == 14 && u.kjopt[4] == 0 && u.solgt[0] == 21 && u.tapt[3] == 34 && u.venner == 99 && u.uvenner == 0 && u.vaer == Vaer::Regn, "en eldre fil med færre tall"); }
	for (const char* X : {"", "6", "6 5 99 0 1", "6 5 33 0 1 2 3", "9 5 36 0", "6 5 33 7", "6 5 3 0"}) { std::istringstream i(X); Tellere u; u.lyn = 7; KREV(!u.Les(i) && u.lyn == 7, "ødelagte tellere skal ikke leses"); }
	Husk(s, sett);
}

int main()
{
	// rekkene har hver sin nøkkel, og alle har navn
	{ std::set<std::string> n; for (const Rekke& r : Rekker()) { n.insert(r.noekkel); KREV(!r.navn.empty() && !r.noekkel.empty() && r.noekkel.find(' ') == std::string::npos, "rekke uten navn eller nøkkel"); } KREV(int(n.size()) == REKKER, "to rekker har samme nøkkel"); for (int i = 0; i < REKORDER; ++i) KREV(!Rekordnavn(i).empty() && Rekordenhet(i), "rekord uten navn"); }

	size_t stoerst = 0; long long sett[REKKER] = {}; double tid = 0.0; long long tikk = 0;
	for (int fro = 1; fro <= 12; ++fro)
	{
		const std::string hvor = "dal " + std::to_string(fro); std::mt19937 t(static_cast<unsigned>(fro)); Bygd g; g.NyDal(uint32_t(fro)); Statistikk s; s.Start(g); Regnskap r(g); Bygd uten = g; std::mt19937 t2(static_cast<unsigned>(fro)); Regnskap r2(g);
		const int dager = fro <= 2 ? 130 : 40; const bool hjelp = fro < 9; // de siste får ingenting, så noen sulter, fryser og drar
		for (int i = 0; i < dager * DOGN; ++i)
		{
			if (hjelp && i % (DOGN / 2) == 100 && i < 60 * DOGN) { Styr(g, r, t); if (fro % 4 == 1) Styr(uten, r2, t2); } if (i >= 60 * DOGN && i % DOGN == 0 && g.Antall(KAAL) < 60) { g.GiVarer(Lager(g), KAAL, 60); r.gitt[KAAL] += 60; if (fro % 4 == 1) uten.GiVarer(Lager(uten), KAAL, 60); }
			if (fro % 4 == 1) { uten.Tikk(); uten.hendelser.clear(); }
			g.Tikk(); r.Ulver(g); g.hendelser.clear(); const auto a = std::chrono::steady_clock::now(); s.Folg(g); tid += std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); ++tikk; r.Etter(s);
			if (i % 997 == 0) r.Se(g, s, hvor);
			if (g.tikk % STEG == 0) for (int v = 0; v < VARER; ++v) KREV(s.Verdi(R_LAGER + v, DOGNET) == g.Antall(Vare(v)), hvor + ": lageret");
			if (i % (17 * DOGN) == 5 * DOGN)
			{
				const std::string L = g.Lagre() + s.Lagre(); stoerst = std::max(stoerst, s.Lagre().size()); Bygd h; Statistikk q; KREV(h.Last(L) && h.Lagre() == g.Lagre(), hvor + ": bygda kan ikke lastes med statistikk bak"); KREV(q.Last(L, h), hvor + ": statistikken kan ikke lastes"); KREV(q.Lagre() == s.Lagre(), hvor + ": statistikken er ikke lik etter lasting");
				if (i < 60 * DOGN) { Bygd k = g; Statistikk u = s; for (int j = 0; j < DOGN; ++j) { k.Tikk(); u.Folg(k); h.Tikk(); q.Folg(h); } KREV(q.Lagre() == u.Lagre(), hvor + ": statistikken går annerledes etter lasting"); }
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
		const std::string B = g.Lagre(), L = B + s.Lagre(); { Statistikk q; KREV(!q.Last(B, g), hvor + ": en fil uten statistikk"); g.Tikk(); q.Folg(g); KREV(q.folk.size() == g.folk.size(), hvor + ": begynner ikke på nytt"); }
		{ std::string X = L; const size_t p = X.find(" skritt "); X.replace(p, 8, " gammel "); Statistikk q; KREV(q.Last(X, g) && q.Alt(R_SKRITT) == 0 && q.Alt(R_MAALTID) == s.Alt(R_MAALTID) && q.Kurve(R_FOLK, AARET) == s.Kurve(R_FOLK, AARET), hvor + ": en rekke som er borte eller ny, ødelegger de andre"); }
		for (size_t n = B.size() + 1; n < L.size(); n += 1 + (L.size() - B.size()) / 300) { Statistikk q; KREV(!q.Last(std::string_view(L).substr(0, n), g), hvor + ": en halv fil ble lest"); }
		for (int i = 0; i < 400; ++i) { std::string X = L; for (int k = 0; k < 3; ++k) X[B.size() + 8 + t() % (L.size() - B.size() - 8)] = "0123456789 -*x"[t() % 14]; Statistikk q; q.Last(X, g); q.Folg(g); for (int k = 0; k < REKKER; ++k) KREV(q.Kurve(k, int(t() % TIDSROM)).size() <= PUNKTER + 1, "kurve"); q.Lagre(); }
	}
	Skogen(sett); Personene(); Landet(sett); Berget(sett); Fortalt(sett);
	for (int k = 0; k < REKKER; ++k) KREV(sett[k] > 0, "rekken ble aldri noe annet enn null: " + Rekker()[size_t(k)].navn);
	KREV(stoerst < 400000, "filen er for stor"); printf("%d rekker, høyst %zu KB i filen, %.1f mikrosekunder per tikk\n", int(REKKER), stoerst / 1024, tid / tikk * 1e6);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
