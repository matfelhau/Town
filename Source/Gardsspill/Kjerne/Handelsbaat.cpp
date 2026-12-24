#include "Handelsbaat.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>

namespace gard::handelsbaat
{
static bool Gyldig(const Handel& h)
{
	return h.selger >= 0 && h.selger < nabo::GODS && h.vil >= 0 && h.vil < nabo::GODS &&
		h.selger != h.vil && h.antall > 0 && h.pris > 0;
}

Reise Morgen(Baat& b, bool brygge, int by, const Handel& h, Last& ledig, uint32_t slump)
{
	if (b.dager > 0)
	{
		if (--b.dager && brygge) return {};
		Reise r{b.by,{},b.last};
		b = {};
		return r;
	}
	if (!brygge || by < 0 || !Gyldig(h) || &ledig == &b.last || slump % ANLOP_AV) return {};
	const int n = std::min({MAKS_PARTIER,ledig[h.selger]/h.antall,INT_MAX/h.pris});
	if (n < 1) return {};
	b.by = by;
	b.dager = MIN_DAGER + int(slump / ANLOP_AV % (MAKS_DAGER-MIN_DAGER+1));
	b.handel = h;
	b.last[h.selger] = n*h.antall;
	ledig[h.selger] -= b.last[h.selger];
	return {by,b.last,{}};
}

Handel Bytt(Baat& b, Last& bygda, int partier)
{
	const auto& h = b.handel;
	if (!b.dager || &bygda == &b.last || !Gyldig(h) || partier < 1 || partier > MAKS_PARTIER ||
		bygda[h.selger] < 0 || b.last[h.vil] < 0 || b.last[h.selger]/h.antall < partier ||
		bygda[h.vil]/h.pris < partier || (INT_MAX-bygda[h.selger])/h.antall < partier ||
		(INT_MAX-b.last[h.vil])/h.pris < partier) return {};
	const int levert = partier*h.antall, betalt = partier*h.pris;
	b.last[h.selger] -= levert; bygda[h.selger] += levert;
	bygda[h.vil] -= betalt; b.last[h.vil] += betalt;
	return {h.selger,levert,h.vil,betalt};
}

void Skriv(std::ostream& o, const Baat& b)
{
	const auto& h = b.handel;
	o << UTGAVE << ' ' << b.by << ' ' << b.dager << ' ' << h.selger << ' ' << h.antall << ' ' << h.vil << ' ' << h.pris;
	for (int n : b.last) o << ' ' << n;
	o << '\n';
}

bool Les(std::istream& i, Baat& b)
{
	int v;
	Baat ny;
	auto& h = ny.handel;
	if (!(i >> v >> ny.by >> ny.dager >> h.selger >> h.antall >> h.vil >> h.pris) || v != UTGAVE) return false;
	for (int& n : ny.last) if (!(i >> n) || n < 0) return false;
	if (ny.dager == 0)
	{
		if (ny != Baat{}) return false;
	}
	else
	{
		if (ny.by < 0 || ny.dager < 1 || ny.dager > MAKS_DAGER || !Gyldig(h)) return false;
		for (int j = 0; j < nabo::GODS; ++j) if (j != h.selger && j != h.vil && ny.last[j]) return false;
		const int varer = ny.last[h.selger], betalt = ny.last[h.vil];
		if (varer%h.antall || betalt%h.pris) return false;
		const long long n = 1LL*varer/h.antall + betalt/h.pris;
		if (n < 1 || n > MAKS_PARTIER || n > INT_MAX/h.pris || n > INT_MAX/h.antall) return false;
	}
	b = ny;
	return true;
}
}
