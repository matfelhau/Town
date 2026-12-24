// Prøver hva bygda ser akkurat nå, se Syn.cpp.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Luftlinjen til det nærmeste av våre som ser, minus hvor langt det ser. Deler ingen kode med reglene
static double Utenfor(const Bygd& g, int x, int y)
{
	double best = 1e9; const auto fra = [&](double a, double b, int langt) { best = std::min(best, std::hypot(x + 0.5 - a, y + 0.5 - b) - langt); };
	for (const Folk& f : g.folk) fra(f.x + 0.5, f.y + 0.5, tall::SYN);
	for (Slag s : {Slag::Baal, Slag::Lager, Slag::Hus, Slag::Sankerhytte, Slag::Skogvokterhytte}) for (int id : g.Alle(s)) { const Ting& t = g.ting.at(id); fra(t.x + t.b * 0.5, t.y + t.h * 0.5, s == Slag::Baal ? tall::SYN_BAAL : tall::SYN); }
	return best;
}
static void Rutene(const Bygd& g, const std::string& hvor)
{
	const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); int galt = 0;
	for (int y = std::max(0, b.y - 130); y < std::min(g.H, b.y + 130); ++y) for (int x = std::max(0, b.x - 150); x < std::min(g.B, b.x + 150); ++x)
	{
		const bool s = g.Synlig(x, y); if (!g.Kjent(x, y)) { galt += s; continue; }
		const double u = Utenfor(g, x, y); galt += (u < -2.2 && !s) || (u > 2.2 && s); // kanten er grov: halve diagonalen i en rute på 4 x 4
	}
	KREV(galt == 0, hvor + ": " + std::to_string(galt) + " ruter er feil");
}

int main()
{
	{ Bygd g; g.NyDal(1); KREV(!g.Synlig(-1, 0) && !g.Synlig(g.B, 0) && g.Synlig(0, 0) && g.Synlig(g.B - 1, g.H - 1), "dalen: der alt er kjent, er alt synlig"); }
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		const std::string hvor = "land " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); g.GiJobb(g.folk[0].id, Jobb::Utforsk); g.GiJobb(g.folk[1].id, Jobb::Utforsk); int glemt = 0;
		for (int t = 0; t < 2 * DOGN; ++t)
		{
			g.Tikk(); g.hendelser.clear(); for (const Folk& f : g.folk) KREV(g.Synlig(f.x, f.y), hvor + ": " + f.navn + " ser ikke der de står");
			if (t % 900) continue;
			Rutene(g, hvor); const std::string foer = g.Lagre(); Bygd k; KREV(k.Last(foer), hvor + ": kunne ikke lastes"); const Ting& b = g.ting.at(g.Alle(Slag::Baal)[0]); int ulikt = 0;
			for (int y = b.y - 120; y < b.y + 120; ++y) for (int x = b.x - 120; x < b.x + 120; ++x) { ulikt += g.Synlig(x, y) != k.Synlig(x, y); glemt += g.Kjent(x, y) && !g.Synlig(x, y); }
			KREV(ulikt == 0, hvor + ": annerledes etter lasting"); KREV(g.Lagre() == foer, hvor + ": å spørre endret bygda");
		}
		KREV(glemt > 0, hvor + ": ingenting er sett før uten å være synlig nå");
		// uten at tiden går: en ny bygning ser med en gang, og blir den borte, blir det mørkt
		const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int x = 30; x <= 70; x += 20) Juks::Avdekk(g, b.x + x, b.y, 25); /* også veien dit, ellers kommer ingen fram */ int hx = -1, hy = 0; for (int y = b.y - 20; y < b.y + 20 && hx < 0; ++y) for (int x = b.x + 55; x < b.x + 85 && hx < 0; ++x) if (!g.Synlig(x, y) && Juks::KanSette(g, Slag::Lager, x, y)) { hx = x; hy = y; }
		if (hx >= 0) { Juks::Sett(g, Slag::Lager, hx, hy); KREV(g.Synlig(hx, hy), hvor + ": en ny bygning ser ikke"); Rutene(g, hvor + ", ny bygning"); Juks::Rydd(g, hx, hy); KREV(!g.Synlig(hx, hy), hvor + ": en bygning som er borte, ser fortsatt"); }
		else KREV(fro != 1, hvor + ": fant ikke plass til en bygning");
	}
	// 100 folk som alle ser, og en tid å regne ut på nytt i hvert tikk
	Bygd g; g.NyVerden(7, 41); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); while (g.folk.size() < 100 && Juks::NyVoksen(g, g.folk.size() % 2, false, b.x, b.y + 2) >= 0) {}
	double sum = 0, verst = 0; for (int t = 0; t < 2000; ++t) { g.Tikk(); const double a = Naa(); g.Synlig(b.x, b.y); const double d = Naa() - a; sum += d; verst = std::max(verst, d); }
	printf("%zu folk: %.4f ms i snitt for hvert tikk, %.3f på det verste\n", g.folk.size(), sum / 2000, verst); KREV(g.folk.size() == 100 && sum / 2000 < 0.5, "fart: for tregt");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil > 0;
}
