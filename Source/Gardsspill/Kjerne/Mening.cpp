#include "Mening.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <numeric>
#include <ostream>

namespace gard::mening
{
constexpr int NOK_MAT = 4, NOK_VENNER = 4, LANG_VEI = 40, SORGTAP = 5, DELER = 2;
struct Vekt { int maks; const char* pluss; const char* minus; };
static constexpr Vekt grunnlag[] = {
	{20, "Food in store", "Low food stocks"}, {15, "A bed to sleep in", "No bed"},
	{15, "Warm nights", "Cold nights"}, {10, "Friends nearby", "Few friends"},
	{10, "", "Lost neighbours"}, {10, "A home of my own", "No home of my own"},
	{10, "Short walk to work", "Long walk to work"}, {10, "Fair treatment", "Unfair treatment"},
	{TAK, "Better yesterday", "Worse yesterday"}
};
static_assert(sizeof(grunnlag) / sizeof(*grunnlag) == int(Sak::Antall));
static int Sum(const Bidrag& b) { return std::accumulate(b.begin(), b.end(), 0); }
static int Skala(Sak sak, int verdi, int nok) { return grunnlag[int(sak)].maks * (2 * std::clamp(verdi, 0, nok) - nok) / nok; }
static Grunn Forklar(int i, int p) { return {Sak(i), p, p > 0 ? grunnlag[i].pluss : grunnlag[i].minus}; }

Bidrag Regnskap(const Forhold& f)
{
	Bidrag b{Skala(Sak::Mat, f.matdager, NOK_MAT), Skala(Sak::Seng, f.seng, 1), Skala(Sak::Varme, f.varme, 1),
		Skala(Sak::Venner, f.venner, NOK_VENNER), -std::clamp(f.naboerDode, 0, grunnlag[int(Sak::Sorg)].maks / SORGTAP) * SORGTAP,
		Skala(Sak::Hjem, f.bosted, 1), -Skala(Sak::Vei, f.arbeidsvei, LANG_VEI), Skala(Sak::Rett, f.rettferdig, 1)};
	// Halvveis fra i går mot dagens forhold. Rund mot dagens tall så siste poeng også flytter seg.
	b[int(Sak::Igar)] = (std::clamp(f.igar, -TAK, TAK) - Sum(b)) / DELER;
	return b;
}
int Mening(const Forhold& f) { return Sum(Regnskap(f)); }
static std::array<Grunn, VIS> Viktigste(const Bidrag& b)
{
	std::array<Grunn, VIS> ut{};
	for (int i = 0; i < int(b.size()); ++i) if (b[i])
	{
		Grunn g = Forklar(i, b[i]);
		for (Grunn& a : ut) if (std::abs(g.poeng) > std::abs(a.poeng)) std::swap(g, a);
	}
	return ut;
}
std::array<Grunn, VIS> Grunner(const Forhold& f) { return Viktigste(Regnskap(f)); }
void Morgen(Tilstand& t, Forhold f)
{
	f.igar = t.mening; t.bidrag = Regnskap(f); t.mening = Sum(t.bidrag);
	t.daarlige = t.mening <= DAARLIG ? std::min(DAGER, t.daarlige + 1) : 0;
}
bool VilDra(const Tilstand& t) { return t.daarlige >= DAGER; }

Oversikt Byen(const std::vector<Tilstand>& folk)
{
	Oversikt o; int antall[int(Sak::Antall)][2]{};
	for (const auto& t : folk)
	{
		o.snitt += t.mening; o.misfornoyde += t.mening <= DAARLIG;
		for (const Grunn& g : Viktigste(t.bidrag)) if (g.poeng) ++antall[int(g.sak)][g.poeng > 0];
	}
	if (!folk.empty()) o.snitt /= double(folk.size());
	for (int i = 0; i < int(Sak::Antall); ++i) for (int j : {0, 1}) if (antall[i][j] > o.antall)
	{
		o.antall = antall[i][j]; o.vanligst = Forklar(i, j ? 1 : -1); // fortegn, ikke en sum
	}
	return o;
}

void Skriv(std::ostream& ut, const Tilstand& t)
{
	ut << VERSJON << ' ' << t.daarlige;
	for (int p : t.bidrag) ut << ' ' << p;
	ut << '\n';
}
bool Les(std::istream& inn, Tilstand& t)
{
	int v; Tilstand ny;
	if (!(inn >> v >> ny.daarlige) || v != VERSJON) return false;
	for (int i = 0; i < int(ny.bidrag.size()); ++i)
	{
		int& p = ny.bidrag[i]; if (!(inn >> p)) return false;
		const int m = grunnlag[i].maks;
		if (p < -m || p > m || (i == int(Sak::Sorg) && p > 0)) return false;
	}
	ny.mening = Sum(ny.bidrag);
	if (std::abs(ny.mening) > TAK) return false;
	ny.daarlige = ny.mening <= DAARLIG ? std::clamp(ny.daarlige, 1, DAGER) : 0;
	t = ny; return true;
}
}
