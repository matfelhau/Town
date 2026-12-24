#include "Gjengrodd.h"
#include <cstdint>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::gjengrodd
{
constexpr int VERSJON = 1;
constexpr int SKOGDAG = FORFALL[std::size(FORFALL) - 1].dager;

const Tilstand& Naa(const Tomt& t)
{
	if (t.revet) return REVET;
	const Tilstand* naa = FORFALL;
	for (const auto& trinn : FORFALL)
	{
		if (t.tommeDager < trinn.dager) break;
		naa = &trinn;
	}
	return *naa;
}

bool KanBo(const Tomt& t) { return Naa(t).steg < Steg::Ruin; }

Steg Morgen(Tomt& t, bool bebodd)
{
	if (!t.revet && t.tommeDager < SKOGDAG && !(bebodd && KanBo(t))) ++t.tommeDager;
	return Naa(t).steg;
}

Materialer Riv(Tomt& t, Materialer kostet)
{
	if (t.revet || t.tommeDager >= SKOGDAG || kostet.ved < 0 || kostet.stein < 0) return {};
	const int prosent = Naa(t).prosent;
	t.revet = true;
	auto igjen = [prosent](int brukt) { return int(std::int64_t(brukt) * prosent / 100); };
	return {igjen(kostet.ved), igjen(kostet.stein)};
}

void Skriv(std::ostream& o, const Tomt& t) { o << VERSJON << ' ' << t.tommeDager << ' ' << t.revet << ' '; }
bool Les(std::istream& i, Tomt& t)
{
	int versjon = 0; Tomt ny;
	if (!(i >> versjon) || versjon != VERSJON || !(i >> ny.tommeDager >> ny.revet)) return false;
	if (ny.tommeDager < 0 || ny.tommeDager > SKOGDAG || (ny.revet && ny.tommeDager == SKOGDAG)) return false;
	t = ny;
	return true;
}
}
