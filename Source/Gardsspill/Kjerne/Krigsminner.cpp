#include "Krigsminner.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::krigsminner
{
bool Forstyrret(Sovn& s, const krigsfolk::Krigsfolk& k, int id, bool vaaknet, bool hoyLyd)
{
	if (id < 0 || (!vaaknet && !hoyLyd) || !krigsfolk::Skvetter(k,id)) return false;
	const int tyngde = std::min(krigsfolk::Tyngde(k,id),MAKS_TYNGDE);
	// Et nytt brak kan vekke personen på nytt, men gir ikke to tap for samme tikk.
	s.uro = std::max(s.uro,tyngde*TIKK_PER_POENG);
	return true;
}

bool MisterSovn(Sovn& s, bool vennHos)
{
	if (!s.uro) return false;
	s.uro = std::max(0,s.uro - (vennHos ? STOTTE : RO));
	return true;
}

void Morgen(Sovn& s) { s = {}; }
void Skriv(std::ostream& o, const Sovn& s) { o << UTGAVE << ' ' << s.uro << '\n'; }
bool Les(std::istream& i, Sovn& s)
{
	int v, uro;
	if (!(i >> v >> uro) || v != UTGAVE || uro < 0 || uro > MAKS_URO) return false;
	s.uro = uro;
	return true;
}
}
