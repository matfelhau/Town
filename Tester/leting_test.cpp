// Letingen rett mot et mål langt borte skal gi nøyaktig samme spill som letingen i alle retninger, og det samme etter lasting. Tidene skrives ut, men avgjør ingenting.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
using namespace gard;
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static int feil = 0;
static void Sjekk(const char* hva, bool ok) { if (!ok) { ++feil; printf("FEIL %s\n", hva); } }

// Et stort kjent område rundt bålet, og mange som utforsker. Noen er hjemme og andre langt ute når det begynner
static Bygd Verden(uint32_t fro, int rundt, int folk)
{
	Bygd g; g.NyVerden(fro, Bygd::STOR); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]);
	for (int y = -rundt; y <= rundt; ++y) for (int x = -rundt; x <= rundt; ++x) Juks::Avdekk(g, b.x + x * FELTB, b.y + y * FELTH, 30);
	for (int i = 0; int(g.folk.size()) < folk && i < 3 * folk; ++i) Juks::NyVoksen(g, i % 2, false, b.x, b.y + 2);
	for (Folk& f : g.folk) if (f.id % 5) g.GiJobb(f.id, Jobb::Utforsk);
	for (size_t i = 0; i < g.folk.size(); i += 3)
	{
		Folk& f = g.folk[i]; const int x = b.x + (i % 2 ? 1 : -1) * rundt * FELTB * 2 / 3, y = b.y + (i % 4 < 2 ? 1 : -1) * rundt * FELTH / 2;
		for (int d = 0; d < 40; ++d) if (Juks::Henger(g, x + d, y, b.x, b.y + 2)) { f.x = f.tx = x + d; f.y = f.ty = y; f.steg = 0; f.bane.clear(); f.plan = Plan(); break; }
	}
	g.tikk = 200; return g;
}

static double Kjor(Bygd& g, int tikk, double& verst)
{
	double sum = 0; verst = 0; for (int t = 0; t < tikk; ++t) { const double a = Naa(); g.Tikk(); const double d = Naa() - a; sum += d; verst = std::max(verst, d); g.hendelser.clear(); } return sum / tikk;
}

int main()
{
	for (const auto& [fro, rundt, tikk] : {std::tuple{7u, 4, 1500}, std::tuple{3u, 7, 500}, std::tuple{12u, 7, 500}})
	{
		Bygd g = Verden(fro, rundt, 30), h, alle; const std::string fil = g.Lagre(); double v, va; Sjekk("bygda kan lastes", h.Last(fil) && alle.Last(fil));
		Kjor(g, tikk, va); const double s = Kjor(h, tikk, v); Sjekk("bygda går likt etter lasting", g.Lagre() == h.Lagre());
		Bygd::gaaRett = false; const double sa = Kjor(alle, tikk, va); Bygd::gaaRett = true; Sjekk("svaret er det samme som når det letes i alle retninger", g.Lagre() == alle.Lagre());
		printf("%d felt: %.2f ms i snitt og %.1f på det verste, mot %.2f og %.1f i alle retninger\n", (2 * rundt + 1) * (2 * rundt + 1), s, v, sa, va);
	}
	printf("%d feil\n", feil); return feil > 0;
}
