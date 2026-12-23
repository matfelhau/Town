// Prøver rolig, vanlig og hard vinter: når årstidene kommer, at valget lagres, og at eldre bygder får vanlig vinter.
// g++ -std=c++20 -O2 Tester/vanskelighet_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/vanskelighet && /tmp/vanskelighet
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static constexpr int AAR = 4 * AARSDAGER;
static const char* NAVN[] = {"rolig", "vanlig", "hard"};
static Bygd Ny(int v) { Bygd g; g.Start(24, 16); g.vanskelighet = Vanskelighet(v); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, 100); g.NyTing(Slag::Baal, 10, 8); g.NyFolk("Bo", 8, 8); g.NyFolk("Ida", 9, 9); return g; }
static std::string Bytt(const std::string& s, int felt, const std::string& ny) { size_t p = 0; for (int i = 0; i < felt; ++i) p = s.find(' ', p) + 1; const size_t e = s.find(' ', p); return s.substr(0, p) + ny + s.substr(ny.empty() ? e + 1 : e); }

int main()
{
	KREV(Bygd().vanskelighet == Vanskelighet::Vanlig, "den som ikke velger, skal få vanlig vinter");
	for (int v = 0; v < int(Vanskelighet::Antall); ++v)
	{
		// tre år, dag for dag: hver årstid kommer én gang i året, i rett rekkefølge, og meldes den dagen den begynner
		Bygd g = Ny(v); const int vinter = tall::VINTERDAGER[v]; int dager[4] = {}, vaar = 0, kom = 0; KREV(g.Vinterdager() == vinter, std::string(NAVN[v]) + ": feil lengde");
		for (int d = 0; d < 3 * AAR; ++d)
		{
			const std::string hvor = std::string(NAVN[v]) + ", dag " + std::to_string(d + 1) + ": "; const int i = d % AAR; ++dager[int(g.Tid())];
			KREV((g.Tid() == Aarstid::Vinter) == (i >= AAR - vinter), hvor + "feil dag for vinteren"); KREV(g.Tid() == Aarstid::Vinter || int(g.Tid()) == std::min(i / AARSDAGER, 2), hvor + "feil årstid"); KREV(g.Aar() == d / AAR + 1, hvor + "feil år");
			KREV(g.DagerTilVinter() == std::max(0, AAR - vinter - i), hvor + "feil antall dager til vinteren");
			for (int l : g.Alle(Slag::Lager)) for (Vare q : {KAAL, VED}) if (g.ting.at(l).varer[q] < 60) g.GiVarer(l, q, 60);
			g.hendelser.clear(); while (g.Dag() == d + 1) g.Tikk();
			int nv = 0, nk = 0; for (auto& h : g.hendelser) { nv += h.slag == Hendelse::Vaar; nk += h.slag == Hendelse::Vinter; }
			KREV(nv == ((d + 1) % AAR == 0) && nk == ((d + 1) % AAR == AAR - vinter), hvor + "årstiden ble ikke meldt én gang når den kom"); vaar += nv; kom += nk;
		}
		KREV(dager[3] == 3 * vinter && dager[0] == 3 * AARSDAGER && dager[1] == 3 * AARSDAGER && vaar == 3 && kom == 3, std::string(NAVN[v]) + ": feil antall dager i årstidene");
		// det som ikke er modent, dør den dagen vinteren kommer, og ikke før
		Bygd a = Ny(v); const int j = a.NyTing(Slag::Aaker, 15, 10); a.tikk = (AAR - vinter) * DOGN - 2; a.ting[j].saadd = 1; a.ting[j].mengde = 5; a.Tikk(); KREV(a.ting[j].saadd == 1, std::string(NAVN[v]) + ": jorda døde for tidlig"); a.Tikk(); KREV(!a.ting[j].saadd, std::string(NAVN[v]) + ": jorda overlevde vinteren");
		// utviklerverktøyet finner fram til hver årstid
		for (int t = 0; t < 4; ++t) { Bygd q = Ny(v); q.tikk = 100; const bool gikk = Juks::Til(q, Aarstid(t)); KREV(gikk == (t != 0) && int(q.Tid()) == t && q.Dag() <= AAR, std::string(NAVN[v]) + ": hopp til årstid"); }
		// lagring midt i året
		for (int d : {0, 7, 8, 9, 10, 11, 20}) { Bygd q = Ny(v), k; q.tikk = d * DOGN + 100; const std::string s = q.Lagre(); KREV(k.Last(s) && k.Lagre() == s && k.vanskelighet == q.vanskelighet && k.Tid() == q.Tid(), std::string(NAVN[v]) + ": valget ble ikke lagret"); }
	}
	// felt 15 er vinteren. Eldre merker har det ikke
	{
		const std::string s = Ny(2).Lagre(); Bygd k; for (const char* q : {"-1", "3", "99", "x"}) KREV(!k.Last(Bytt(s, 15, q)), "en vinter som ikke finnes, skal avvises");
		// ekte lagringer fra før og etter at vinteren kom med. Kjøres fra prosjektroten
		const auto Fil = [](const char* navn) { std::ifstream i(std::string("Tester/lagringer/") + navn, std::ios::binary); return std::string(std::istreambuf_iterator<char>(i), {}); }; const std::string elleve = Fil("GARD11.txt");
		for (int v = 0; v < 3; ++v) KREV(k.Last(Bytt(elleve, 15, std::to_string(v))) && int(k.vanskelighet) == v, "GARD11 skal beholde vinteren");
		KREV(k.Last(Fil("GARD10.txt")) && k.vanskelighet == Vanskelighet::Vanlig && k.folk.size() == 2, "eldre bygder skal ha vanlig vinter");
	}
	{ Bygd g = Ny(2); g.NyVerden(3); KREV(g.vanskelighet == Vanskelighet::Vanlig, "en ny bygd skal ikke arve vinteren fra den forrige"); }
	printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
