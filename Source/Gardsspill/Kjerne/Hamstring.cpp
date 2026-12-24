#include "Hamstring.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>

namespace gard::hamstring
{
Lager Innhold(const Gjemme& g)
{
	auto mat = g.frykt; mat[KAAL] += g.avling; return mat;
}

Flytting Morgen(Gjemme& g, Lager& lager, const rykte::Historie& mangel, int andel, bool avkreftet, bool her)
{
	Flytting f;
	if (g.person < 0 || andel < 0 || andel > PROSENT) return f;
	const auto* ord = rykte::Finn(mangel,g.person);
	const bool redd = her && !avkreftet && ord && ord->trodd && ord->alvor >= SKREMMENDE;
	const bool beholder = her && andel > HOY_ANDEL;
	auto giTilbake = [&](Vare v, int& antall) {
		if (lager[v] < 0) return;
		const int n = std::min(antall,std::numeric_limits<int>::max()-lager[v]);
		lager[v] += n; antall -= n; f.tilbake[v] += n;
	};
	if (!beholder) giTilbake(KAAL,g.avling);
	if (!redd) for (Vare v : MAT) giTilbake(v,g.frykt[v]);

	auto gjem = [&](Vare v, int& antall, int mangler) {
		if (lager[v] <= 0) return 0;
		const int n = std::min(mangler,lager[v]);
		lager[v] -= n; antall += n; f.gjemt[v] += n; return n;
	};
	if (beholder) gjem(KAAL,g.avling,FRA_AVLING-g.avling);
	if (redd)
	{
		int mangler = AV_FRYKT;
		for (Vare v : MAT) mangler -= g.frykt[v];
		for (Vare v : MAT) mangler -= gjem(v,g.frykt[v],mangler);
	}
	return f;
}

void Skriv(std::ostream& o, const Gjemme& g)
{
	o << UTGAVE << ' ' << g.person << ' ' << g.avling;
	for (Vare v : MAT) o << ' ' << g.frykt[v];
	o << '\n';
}

bool Les(std::istream& i, Gjemme& g)
{
	Gjemme ny; int versjon;
	if (!(i >> versjon >> ny.person >> ny.avling) || versjon != UTGAVE || ny.person < -1 || ny.avling < 0 || ny.avling > FRA_AVLING) return false;
	int igjen = AV_FRYKT;
	for (Vare v : MAT)
	{
		if (!(i >> ny.frykt[v]) || ny.frykt[v] < 0 || ny.frykt[v] > igjen) return false;
		igjen -= ny.frykt[v];
	}
	if (ny.person < 0 && (ny.avling || igjen != AV_FRYKT)) return false;
	g = ny; return true;
}
}
