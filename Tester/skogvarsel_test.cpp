// Prøver varselet om at skogen tar slutt: når det kommer, når det ikke kommer, og at det bare sies første dagen i årstiden.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static const std::string EN = "The forest is running out. Build a forester's hut", TO = "The forest is running out. Build one more forester's hut";

static Bygd Ny(int folk) { Bygd g; g.Start(80, 60); g.NyTing(Slag::Baal, 40, 30); for (int i = 0; i < folk; ++i) g.NyFolk("F" + std::to_string(i), 36 + i % 8, 33 + i / 8); return g; }
static int Skog(Bygd& g, int n, int x0, int y0, int x1, Slag s = Slag::Tre) { int satt = 0; for (int y = y0; y < 60 && satt < n; ++y) for (int x = x0; x < x1 && satt < n; ++x) if (!g.Paa(x, y)) { g.NyTing(s, x, y, 1, 1); ++satt; } return satt; }

int main()
{
	KREV(Bygd().Skogvarsel().empty(), "en tom bygd"); { Bygd g; g.Start(40, 30); KREV(g.Skogvarsel().empty(), "uten bål"); }
	for (int v = 0; v < 3; ++v) for (Slag s : {Slag::Tre, Slag::Plante})
	{
		Bygd g = Ny(10); g.vanskelighet = Vanskelighet(v); const int trengs = 4 * g.Vinterdager() * g.VedPerNatt(), nok = (trengs + tall::GIR_VED - 1) / tall::GIR_VED;
		KREV(trengs > 0 && g.Skogvarsel() == EN, "ingen trær"); Skog(g, 200, 0, 0, 10); KREV(g.Skogvarsel() == EN, "trær langt borte teller ikke");
		KREV(Skog(g, nok - 1, 16, 6, 64, s) == nok - 1, "prøven fant ikke plass"); KREV(g.Skogvarsel() == EN, "ett tre for lite"); Skog(g, 1, 16, 6, 64, s); KREV(g.Skogvarsel().empty(), "akkurat nok");
	}
	{
		Bygd g = Ny(30); g.vanskelighet = Vanskelighet(2); for (int i = 0; i < 10; ++i) g.NyTing(Slag::Hus, 4 + 7 * i, 46, 3, 3); const int hytter = (g.Vinterdager() * g.VedPerNatt() + 199) / 200; KREV(hytter >= 2, "prøven trenger en bygd som bruker mer ved"); KREV(g.Skogvarsel() == EN, "tretti folk uten hytte");
		for (int i = 1; i < hytter; ++i) { g.NyTing(Slag::Skogvokterhytte, 6 * i, 10, 3, 2); KREV(g.Skogvarsel() == TO, "for få hytter til tretti"); }
		const int t = g.NyTing(Slag::Tomt, 60, 20, 3, 2); KREV(g.Skogvarsel() == TO, "en annen tomt teller ikke"); g.ting.at(t).blir = Slag::Skogvokterhytte; KREV(g.Skogvarsel().empty(), "en hytte som bygges, teller");
	}
	Bygd g = Ny(4); g.GiVarer(g.NyTing(Slag::Lager, 30, 24, 3, 2), KAAL, 140); int sagt = 0, dager = 0; // ett helt år
	for (int t = 0; t < 4 * tall::AARSDAGER * DOGN; ++t) { g.Tikk(); for (const Hendelse& h : g.hendelser) if (h.slag == Hendelse::Nytt && h.tekst == EN) { ++sagt; dager += g.Tid() != Aarstid::Vinter && g.Tid() != g.Tid(g.Dag() - 1); } g.hendelser.clear(); g.Alle(Slag::Lager); if (t % DOGN == 0) for (Folk& f : g.folk) f.sult = tall::METT; }
	KREV(sagt >= 2 && sagt <= 3 && dager == sagt, "sagt " + std::to_string(sagt) + " ganger på et år, og skal være én gang i hver årstid utenom vinteren");
	printf("skogvarsel: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
