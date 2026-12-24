#include "Skadedyr.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::skadedyr
{
int Morgen(Tilstand& t, int mat, int katter, uint32_t slump)
{
	const long long voktet = 1LL * std::max(0,katter) * MAT_PER_KATT;
	const int aapent = int(std::max(0LL, mat - voktet));
	const int plass = std::min(TAK, aapent / MAT_PER_ROTTE);
	t.rotter = std::clamp(t.rotter, 0, TAK);
	if (t.rotter > plass) t.rotter = plass + (t.rotter - plass) / 2;
	else if (aapent >= MINSTE_LAGER && slump % PROSENT < SJANSE)
		t.rotter = std::min(plass, t.rotter + 1 + t.rotter / 2);
	// En flokk kan bli værende noen dager selv om kattene holder den unna maten.
	return std::min(aapent / ANDEL, (t.rotter + ROTTER_PER_MAT - 1) / ROTTER_PER_MAT);
}
void Skriv(std::ostream& ut, const Tilstand& t) { ut << VERSJON << ' ' << t.rotter << ' '; }
bool Les(std::istream& inn, Tilstand& t)
{
	int v, n; if (!(inn >> v >> n) || v != VERSJON) return false;
	t.rotter = std::clamp(n, 0, TAK); return true;
}
}
