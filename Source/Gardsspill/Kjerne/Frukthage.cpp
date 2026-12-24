#include "Frukthage.h"
#include <istream>
#include <ostream>

namespace gard::frukthage
{
constexpr int VERSJON = 1;
static bool Gyldig(const Tre& t, Tid naa)
{
	return t.sort >= 0 && t.sort < int(std::size(SORTER)) && t.plantet > 0 && t.plantet <= naa.dag
		&& naa.aar > 0 && t.sist >= 0 && t.sist <= naa.aar
		&& (!t.sist || (t.sist > BAERER && (naa.dag - t.plantet) / AAR >= BAERER));
}

int Avling(const Tre& t, Tid naa)
{
	if (!naa.host || !Gyldig(t, naa) || t.sist >= naa.aar) return 0;
	const int alder = (naa.dag - t.plantet) / AAR;
	if (alder < BAERER) return 0;
	const Sort& s = SORTER[t.sort];
	return alder < s.gammel ? s.avling : s.senavling;
}
int Host(Tre& t, Tid naa)
{
	const int n = Avling(t, naa);
	if (n) t.sist = naa.aar;
	return n;
}

void Skriv(std::ostream& ut, const Tre& t) { ut << VERSJON << ' ' << t.sort << ' ' << t.plantet << ' ' << t.sist << ' '; }
bool Les(std::istream& inn, Tre& t, Tid naa)
{
	int v; Tre ny;
	if (!(inn >> v >> ny.sort >> ny.plantet >> ny.sist) || v != VERSJON || !Gyldig(ny, naa)) return false;
	t = ny; return true;
}
}
