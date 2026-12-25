// Lyden av brygga, handelsbåten, løperen og svaret (Kjerne/Kailyd): hver hendelse høres én gang, og de kommer etter hverandre når mye hender samme morgen.
// g++ -std=c++20 -O2 -pthread Tester/kailyd_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/kailyd && /tmp/kailyd
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Kailyd.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace gard; using klang::Effekt; using klang::Kailyd;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b) { ++feil; printf("  FEIL: %s\n", s.c_str()); } }

struct Hort { double naar; Effekt lyd; float styrke; };
struct Spiller // lar tiden gå uten reglene
{
	Bygd& b; double kx, ky; Kailyd l{}; double tid = 0.0; std::vector<Hort> alt{};
	void Bilde(double dt) { std::vector<klang::Lytter::Hendelse> h; l.Folg(b, kx, ky, dt, h); tid += dt; for (const auto& e : h) { alt.push_back({tid, e.lyd, e.styrke}); Krev(e.styrke > 0 && e.styrke <= 1, "rar styrke"); } }
	void Kjor(double sekunder) { alt.clear(); for (double t = 0; t < sekunder; t += 0.05) { ++b.tikk; Bilde(0.05); } }
	int S(Effekt e) const { return int(std::count_if(alt.begin(), alt.end(), [&](const Hort& h) { return h.lyd == e; })); }
	std::vector<Hort> Nyheter() const { std::vector<Hort> ut; for (const Hort& h : alt) if (h.lyd != Effekt::Skvulp && h.lyd != Effekt::SkrittPlanke && h.lyd != Effekt::Fortoyd) ut.push_back(h); return ut; }
};

static Bygd Kai(int& kai) { Bygd b; b.NyDal(7); b.tikk = 30 * DOGN; b.baat = {}; b.bistandsbok = {}; b.allianser = {}; kai = b.NyTing(Slag::Brygge, b.folk[0].x + 4, b.folk[0].y, 3, 3); return b; }
static bistand::Bonn Spor(int by, int dag) { bistand::Bonn q; q.by = by; q.mot = by + 1; q.dag = dag; q.frist = dag + bistand::VENTER; return q; }
static void Kom(Bygd& b) { b.baat.by = 1; b.baat.dager = 3; }

static void Brygga()
{
	int kai = 0; Bygd b = Kai(kai); const double kx = b.ting.at(kai).x + 1.5, ky = b.ting.at(kai).y + 1.5; const std::string foer = b.Lagre(); const int tikk = b.tikk;
	{ Spiller s{b, kx, ky}; s.Kjor(120); const int n = s.S(Effekt::Skvulp); printf("  vannet slår mot stolpene %d ganger på to minutter\n", n); Krev(n >= 20 && n <= 46 && int(s.alt.size()) == n, "vannet høres for ofte eller for sjelden"); b.tikk = tikk; Krev(b.Lagre() == foer, "lyden endret bygda"); }
	{ Spiller s{b, kx + 30, ky}; Kom(b); s.Kjor(60); Krev(s.alt.empty(), "brygga høres langt borte"); b.baat = {}; }
	// tre fiskere som går ut, står der gjennom flere kast, og går hjem
	Spiller s{b, kx, ky}; s.Kjor(1); const auto fisk = [&](bool paa) { for (size_t i = 0; i < 3; ++i) { Folk& f = b.folk[i]; f.steg = 0; f.plan = {}; if (paa) { f.plan.gjor = Gjor::Arbeid; f.plan.jobb = Jobb::Fiske; f.plan.begynt = true; f.plan.maal = kai; } } };
	fisk(true); s.Kjor(10); Krev(s.S(Effekt::SkrittPlanke) == 3, "skrittene ut på plankene"); int flere = 0; for (int i = 0; i < 10; ++i) { fisk(false); s.Kjor(0.3); flere += s.S(Effekt::SkrittPlanke); fisk(true); s.Kjor(4); flere += s.S(Effekt::SkrittPlanke); } Krev(!flere, "de går ut på nytt mellom to kast"); fisk(false); s.Kjor(5); fisk(true); s.Kjor(5); Krev(s.S(Effekt::SkrittPlanke) == 3, "en ny tur ut høres igjen");
}

static void Baaten()
{
	int kai = 0; Bygd b = Kai(kai); const double kx = b.ting.at(kai).x + 1.5, ky = b.ting.at(kai).y + 1.5; Spiller s{b, kx, ky}, fjern{b, kx + 60, ky}; s.Kjor(5);
	Kom(b); s.Kjor(60); Krev(s.S(Effekt::Baatklokke) == 1 && s.S(Effekt::Fortoyd) == 1 && !s.S(Effekt::Seil), "båten kommer én gang"); for (int d = 0; d < 2; ++d) { --b.baat.dager; s.Kjor(30); Krev(s.Nyheter().empty() && !s.S(Effekt::Fortoyd), "båten som ligger der, er stille"); }
	fjern.Kjor(1); b.baat = {}; s.Kjor(30); Krev(s.S(Effekt::Seil) == 1 && !s.S(Effekt::Baatklokke) && !s.S(Effekt::Fortoyd), "båten drar én gang"); fjern.Kjor(30); Krev(fjern.S(Effekt::Seil) == 1 && fjern.alt.size() == 1 && fjern.alt[0].styrke < 0.4f, "langt borte høres båten svakt");
	Kom(b); { Spiller lastet{b, kx, ky}; lastet.Kjor(30); Krev(lastet.Nyheter().empty() && !lastet.S(Effekt::Fortoyd), "båten kommer på nytt etter lasting"); }
	s.Kjor(1); s.alt.clear(); s.Bilde(0.0); Krev(s.alt.empty(), "en pause gir lyd"); b.tikk = 5 * DOGN; b.baat = {}; s.Kjor(20); Krev(s.Nyheter().empty(), "en annen bygd arver det som ventet");
}

static void Budene()
{
	using bistand::Svaret; const struct { Svaret svar; bool slutt; Effekt lyd; const char* navn; } SVAR[] = {{Svaret::Ja, false, Effekt::Allianse, "ja"}, {Svaret::Nei, false, Effekt::Avslag, "nei"}, {Svaret::Truet, false, Effekt::Avslag, "truet"}, {Svaret::Nei, true, Effekt::Brutt, "det siste nei"}};
	for (const auto& q : SVAR)
	{
		int kai = 0; Bygd b = Kai(kai); b.allianser.pakter[2] = {}; Spiller s{b, 0, 0}; s.Kjor(2); b.bistandsbok.l.push_back(Spor(2, b.Dag())); s.Kjor(60); Krev(s.S(Effekt::Sendebud) == 1 && s.alt.size() == 1, std::string("løperen, ") + q.navn);
		b.bistandsbok.l[0].svar = q.svar; if (q.slutt) b.allianser.pakter.clear(); s.Kjor(60); Krev(s.S(q.lyd) == 1 && s.alt.size() == 1, std::string("svaret, ") + q.navn); b.bistandsbok.l.clear(); s.Kjor(30); Krev(s.alt.empty(), std::string("saken legges bort, ") + q.navn);
	}
	int kai = 0; Bygd b = Kai(kai); Spiller s{b, 0, 0}; s.Kjor(2); b.allianser.tilbud = 3; s.Kjor(30); Krev(s.S(Effekt::Sendebud) == 1 && s.alt.size() == 1, "en by som vil bli alliert"); b.allianser.tilbud = -1; b.allianser.pakter[3] = {}; s.Kjor(30); Krev(s.S(Effekt::Allianse) == 1 && s.alt.size() == 1, "en ny alliert");
}

// Alt på samme morgen: svaret til én, løperen fra en annen, og båten. Så det samme med et dødsfall, og med kamp hjemme
static void Opphopning()
{
	for (int slag = 0; slag < 3; ++slag)
	{
		int kai = 0; Bygd b = Kai(kai); const std::string hvor = slag == 0 ? "samme morgen" : slag == 1 ? "med et dødsfall" : "med kamp hjemme"; b.allianser.pakter[2] = {}; b.allianser.pakter[4] = {}; b.bistandsbok.l.push_back(Spor(2, b.Dag())); Spiller s{b, b.ting.at(kai).x + 1.5, b.ting.at(kai).y + 1.5}; s.Kjor(2);
		b.bistandsbok.l[0].svar = bistand::Svaret::Ja; b.bistandsbok.l.push_back(Spor(4, b.Dag())); Kom(b); if (slag == 1) b.graver.emplace_back(); if (slag == 2) b.strid.flokk = 9; const double fra = s.tid; s.Kjor(40);
		const auto n = s.Nyheter(); if (slag == 2) { Krev(n.empty(), hvor + ": nyhetene høres midt i kampen"); continue; }
		Krev(n.size() == 3 && s.S(Effekt::Allianse) == 1 && s.S(Effekt::Sendebud) == 1 && s.S(Effekt::Baatklokke) == 1, hvor + ": alt høres én gang"); if (n.empty()) continue; Krev(n[0].naar - fra >= (slag ? 6.5 : 2.0), hvor + ": de kommer for tidlig"); printf("  %s:", hvor.c_str()); for (const auto& h : n) printf(" %.1f", h.naar - fra); printf(" sekunder etter\n");
		for (size_t i = 1; i < n.size(); ++i) Krev(n[i].naar - n[i - 1].naar >= double(klang::Lydeffekt(n[i - 1].lyd, 0).size()) / klang::TAKT, hvor + ": to nyheter oppå hverandre");
	}
}

// Ekte bygder: to år med brygge og allierte, der alt som hender i reglene, telles og skal høres like mange ganger
static void Ekte()
{
	int kom = 0, dro = 0, spurte = 0, svar = 0;
	for (uint32_t fro = 1; fro <= 8; ++fro)
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); g.NyTing(Slag::Brygge, g.folk[0].x + 6, g.folk[0].y, 3, 3); auto& v = g.utland; int by = -1; for (int i = 0; i < int(v.byer.size()); ++i) if (v.byer[size_t(i)].lever) { nabo::Se(v, i, g.Dag()); if (by < 0 && nabo::Reise(v, nabo::VI, i, g.Vi()) <= 2) by = i; }
		if (by >= 0) allianse::Inngaa(g.allianser, v, by, g.Dag());
		Spiller s{g, 0, 0}; s.Bilde(0.1); int a[4] = {}, h[4] = {}; bool stille = false;
		for (int d = 0; d < 24 && !stille; ++d)
		{
			for (nabo::By& q : v.byer) { q.syk = q.sult = 0; q.tillit = std::max(q.tillit, 60); q.kjenner = q.lever; for (int& n : q.lager) n = std::max(n, 500); } v.sistTrussel = g.Dag() + 1; Juks::Mat(g, 20); Juks::Ved(g, 5);
			const bool inne = g.baat.dager > 0; const auto* q = bistand::Ventende(std::as_const(g.bistandsbok)); const auto id = q ? std::pair(q->by, q->dag) : std::pair(-1, 0); const int tilbud = g.allianser.tilbud;
			s.alt.clear(); do { g.Tikk(); s.Bilde(0.05); stille |= g.strid.flokk != 0; } while (g.tikk % DOGN != 1); if (stille) break;
			const bool na = g.baat.dager > 0; const auto* p = bistand::Ventende(std::as_const(g.bistandsbok)); const auto ny = p ? std::pair(p->by, p->dag) : std::pair(-1, 0); a[0] += !inne && na; a[1] += inne && !na; a[2] += (p && ny != id) || (g.allianser.tilbud >= 0 && g.allianser.tilbud != tilbud); a[3] += id.first >= 0 && ny != id;
			if (d) { h[0] += s.S(Effekt::Baatklokke); h[1] += s.S(Effekt::Seil); h[2] += s.S(Effekt::Sendebud); h[3] += s.S(Effekt::Allianse) + s.S(Effekt::Avslag) + s.S(Effekt::Brutt); }
			const auto n = s.Nyheter(); for (size_t i = 1; i < n.size(); ++i) Krev(n[i].naar - n[i - 1].naar > 4.4, hvor + ": to nyheter på en gang");
		}
		s.Kjor(30); h[0] += s.S(Effekt::Baatklokke); h[1] += s.S(Effekt::Seil); h[2] += s.S(Effekt::Sendebud); h[3] += s.S(Effekt::Allianse) + s.S(Effekt::Avslag) + s.S(Effekt::Brutt); if (stille) continue;
		Krev(h[0] == a[0] && h[1] == a[1], hvor + ": båten kom " + std::to_string(a[0]) + " og dro " + std::to_string(a[1]) + ", men hørtes " + std::to_string(h[0]) + " og " + std::to_string(h[1])); Krev(h[2] == a[2], hvor + ": bud " + std::to_string(a[2]) + ", hørt " + std::to_string(h[2])); Krev(h[3] >= a[3], hvor + ": svar " + std::to_string(a[3]) + ", hørt " + std::to_string(h[3]));
		kom += a[0]; dro += a[1]; spurte += a[2]; svar += a[3];
	}
	printf("  i ekte bygder: båten kom %d og dro %d ganger, %d bud og %d svar\n", kom, dro, spurte, svar); Krev(kom >= 5 && dro >= 5 && spurte >= 2 && svar >= 2, "for lite hendte");
}

int main() { Brygga(); Baaten(); Budene(); Opphopning(); Ekte(); printf("kailyd: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
