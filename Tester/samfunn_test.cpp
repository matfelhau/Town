// Reglene om samfunnet koblet til bygda: bytrinnene. Selve reglene prøves i bytrinn_test. Her prøves det at bygda melder riktig, at alt lagres, og at resten av spillet går helt likt.
//   g++ -std=c++20 -O2 -pthread Tester/samfunn_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/samfunn && /tmp/samfunn
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <string>
using namespace gard; using bytrinn::Trinn;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static bool Likt(const Bygd& g) { Bygd k; const std::string s = g.Lagre(); return k.Last(s) && k.Lagre() == s; }
static bool Har(const Bygd& g, const char* del) { return g.Lagre().find(std::string("DEL ") + del + " ") != std::string::npos; }
static void Glem(Bygd& g) { g.trinn = {}; } // som om systemene ikke fantes

/** Den samme bygda med og uten systemene. Alt annet skal være helt likt. */
static void SammeSpill()
{
	for (int fro = 1; fro <= 4; ++fro)
	{
		Bygd a, b; a.NyVerden(uint32_t(fro) * 7919u); b.NyVerden(uint32_t(fro) * 7919u); Provespiller p, q; const std::string hvor = "verden " + std::to_string(fro); Krev(!Har(a, "BYTRINN"), hvor + ": en ny bygd lagrer noe den ikke har");
		for (int t = 0; t < 4 * AARSDAGER * DOGN; ++t)
		{
			p.Tikk(a, 100); q.Tikk(b, 100); a.Tikk(); b.Tikk(); a.hendelser.clear(); b.hendelser.clear(); Glem(b);
			if (t % (3 * DOGN) == 700) { Krev(Likt(a), hvor + ": lagringen ble endret"); Bygd c; Krev(c.Last(a.Lagre()), hvor + ": kan ikke lastes"); Glem(c); Krev(c.Lagre() == b.Lagre(), hvor + ": spillet går annerledes dag " + std::to_string(a.Dag())); }
		}
	}
}

/** Fra leir til landsby: tre morgener på rad, én beskjed, og ingen vei tilbake. */
static void Trinnene()
{
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; int meldt = 0; std::string tekst; const auto morgen = [&] { Juks::Mat(g, 20); const int d = g.Dag(); while (g.Dag() == d) { g.Tikk(); for (const auto& h : g.hendelser) if (h.slag == Hendelse::Trinn) { ++meldt; tekst = h.tekst; } g.hendelser.clear(); } };
	Krev(g.trinn.trinn == Trinn::Leir && !bytrinn::Mangler(bytrinn::Neste(g.trinn.trinn, g.TilTrinn())).empty(), "en ny bygd er en leir som mangler noe");
	for (int i = 0; i < 12; ++i) g.NyFolk("F" + std::to_string(i), x, y); morgen(); morgen(); morgen(); Krev(!meldt && g.trinn.trinn == Trinn::Leir, "opprykk uten hus og senger");
	for (int k = 3; k < 40 && int(g.Alle(Slag::Hus).size()) < 6; ++k) for (int s = -k; s <= k && int(g.Alle(Slag::Hus).size()) < 6; s += 4) for (const int o : {-k, k}) if (g.KanBygge(Slag::Hus, x + s, y + o)) { int b = 1, h = 1; Bygd::Storrelse(Slag::Hus, b, h); g.NyTing(Slag::Hus, x + s, y + o, b, h); }
	const bytrinn::By naa = g.TilTrinn(); printf("  %d folk, %d hus og %d senger\n", naa.folk, naa.hus, naa.senger); Krev(naa.hus == 6 && naa.senger >= 12, "husene telles ikke");
	morgen(); morgen(); Krev(!meldt && g.trinn.dager == 2 && Har(g, "BYTRINN") && Likt(g), "to gode morgener er ikke nok, og de lagres"); { Bygd k; Krev(k.Last(g.Lagre()) && k.trinn.dager == 2, "ventetiden ble borte i lagringen"); g = k; }
	morgen(); Krev(meldt == 1 && g.trinn.trinn == Trinn::Landsby && tekst == "Our camp has grown into a village", "ingen beskjed om landsbyen: " + tekst); morgen(); morgen(); Krev(meldt == 1, "samme beskjed to ganger");
	while (g.folk.size() > 3) Krev(Juks::Fjern(g, g.folk.back().id), "kan ikke fjernes"); morgen(); Krev(g.trinn.trinn == Trinn::Landsby && bytrinn::Truet(g.trinn.trinn, g.TilTrinn()) && Likt(g), "landsbyen falt tilbake");
}

int main() { SammeSpill(); Trinnene(); printf("SAMFUNN: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
