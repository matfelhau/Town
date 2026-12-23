// Prøver at statistikken stemmer med det som faktisk skjer i bygda, at historiene aldri mister noe eller vokser, og at den tåler lagring.
// g++ -std=c++20 -O2 -pthread Tester/statistikk_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/statistikk && /tmp/statistikk
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
using namespace gard; using namespace gard::stat;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static int Lager(const Bygd& g) { return g.Alle(Slag::Lager)[0]; }

// Det en person har laget, også de som har dratt
struct Regnskap
{
	std::map<int, Ferd> sist; Ferd borte; long long gitt[VARER] = {}, foerLaget[VARER], foerBrukt[VARER]; int foerFolk; std::map<int, long long> egne;
	Regnskap(const Bygd& g) { for (int v = 0; v < VARER; ++v) { foerLaget[v] = g.laget[v]; foerBrukt[v] = g.brukt[v]; } foerFolk = int(g.folk.size()); }
	void Etter(const Statistikk& s) { for (auto& [id, f] : sist) if (!s.folk.count(id)) { for (int v = 0; v < VARER; ++v) borte.laget[v] += f.laget[v]; borte.levert += f.levert; borte.maaltid += f.maaltid; borte.skritt += f.skritt; } sist = s.folk; }
	void Se(const Bygd& g, const Statistikk& s, const std::string& hvor)
	{
		Ferd a = borte; for (auto& [id, f] : s.folk) { for (int v = 0; v < VARER; ++v) a.laget[v] += f.laget[v]; a.levert += f.levert; a.maaltid += f.maaltid; a.skritt += f.skritt; }
		for (int v = 0; v < VARER; ++v)
		{
			KREV(s.Alt(R_LAGET + v) == g.laget[v] - foerLaget[v], hvor + ": laget stemmer ikke for " + Varenavn(v)); KREV(s.Alt(R_BRUKT + v) == g.brukt[v] - foerBrukt[v], hvor + ": brukt stemmer ikke for " + Varenavn(v));
			KREV(a.laget[v] + gitt[v] == s.Alt(R_LAGET + v), hvor + ": folkene har laget " + std::to_string(a.laget[v]) + " av " + std::to_string(s.Alt(R_LAGET + v) - gitt[v]) + " " + Varenavn(v));
		}
		KREV(int(g.folk.size()) == foerFolk + s.Alt(R_FODT) + s.Alt(R_KOM) - s.Alt(R_DRO), hvor + ": folketallet går ikke opp"); KREV(s.folk.size() == g.folk.size(), hvor + ": feil antall personer");
		KREV(a.levert == s.Alt(R_LEVERT), hvor + ": levert"); KREV(a.maaltid == s.Alt(R_MAALTID), hvor + ": måltider"); KREV(a.skritt == s.Alt(R_SKRITT), hvor + ": skritt"); KREV(s.Alt(R_MAALTID) == s.Alt(R_BRUKT + int(FISK)) + s.Alt(R_BRUKT + int(KAAL)) + s.Alt(R_BRUKT + int(BAER)), hvor + ": hvert måltid er én vare");
	}
};

static void Styr(Bygd& g, Regnskap& r, std::mt19937& t)
{
	for (Folk& f : g.folk) if (!f.barn && t() % 3 == 0) g.GiJobb(f.id, Jobb(t() % JOBBER));
	const Slag S[] = {Slag::Hus, Slag::Lager, Slag::Aaker, Slag::Aaker, Slag::Aaker}; for (int i = 0; i < 6; ++i) g.Bygg(S[t() % 5], 10 + int(t() % 24), 8 + int(t() % 20));
	if (t() % 2) for (int v : {int(KAAL), int(VED), int(STEIN), int(BAER)}) { const int n = 10 + int(t() % 40); g.GiVarer(Lager(g), Vare(v), n); r.gitt[v] += n; }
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
			g.Tikk(); g.hendelser.clear(); const auto a = std::chrono::steady_clock::now(); s.Folg(g); tid += std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); ++tikk; r.Etter(s);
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
		for (size_t n = B.size() + 1; n + 1 < L.size() /* det siste tegnet er bare et mellomrom */; n += 1 + (L.size() - B.size()) / 300) { Statistikk q; KREV(!q.Last(std::string_view(L).substr(0, n), g), hvor + ": en halv fil ble lest"); }
		for (int i = 0; i < 400; ++i) { std::string X = L; for (int k = 0; k < 3; ++k) X[B.size() + 8 + t() % (L.size() - B.size() - 8)] = "0123456789 -*x"[t() % 14]; Statistikk q; q.Last(X, g); q.Folg(g); for (int k = 0; k < REKKER; ++k) KREV(q.Kurve(k, int(t() % TIDSROM)).size() <= PUNKTER + 1, "kurve"); q.Lagre(); }
	}
	for (int k = 0; k < REKKER; ++k) KREV(sett[k] > 0, "rekken ble aldri noe annet enn null: " + Rekker()[size_t(k)].navn);
	KREV(stoerst < 400000, "filen er for stor"); printf("%d rekker, høyst %zu KB i filen, %.1f mikrosekunder per tikk\n", int(REKKER), stoerst / 1024, tid / tikk * 1e6);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
