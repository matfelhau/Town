#include "Tyveri.h"
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::tyveri
{
static_assert(std::size(REGLER) == int(Grunn::Antall) - 1);
static bool KanFlytte(const Lager& fra, const Lager& til, Vare v)
{
	return fra.id >= 0 && til.id >= 0 && fra.id != til.id && v >= 0 && v < VARER &&
		fra.varer[v] >= MENGDE && til.varer[v] >= 0 && til.varer[v] <= INT_MAX - MENGDE;
}

static Handling Flytt(Lager& fra, Lager& til, Vare v, Grunn grunn, bool sett)
{
	fra.varer[v] -= MENGDE; til.varer[v] += MENGDE;
	return {grunn, fra.id, til.id, v, MENGDE, sett};
}

Handling Morgen(Tilstand& t, int dag, Liv liv, Lager& eier, Lager& egen, bool sett)
{
	if (dag <= t.dag) return {};
	if (dag - t.dag > 1) t.dager = {};
	t.dag = dag; t.tatt = {};
	for (const Regel& r : REGLER)
	{
		int& n = t.dager[int(r.grunn) - 1];
		if (!(liv.*r.plage)) n = 0; else if (n < r.dager) ++n;
		if (n < r.dager || t.tatt.antall) continue;
		for (Vare v : r.valg)
		{
			if (v == VARER) break;
			if (!KanFlytte(eier, egen, v)) continue;
			t.tatt = Flytt(eier, egen, v, r.grunn, sett); n = 0; break;
		}
	}
	return t.tatt;
}

Handling Natt(Tilstand& t, int dag, int samvittighet, uint32_t slump, Lager& eier, Lager& egen, bool sett)
{
	const Handling h = t.tatt;
	if (!h.antall || dag != t.dag || h.fra != eier.id || h.til != egen.id) return {};
	t.tatt = {}; // ett valg den natten, også om varen alt er spist
	if (int(slump % PROSENT) >= samvittighet || !KanFlytte(egen, eier, h.vare)) return {};
	return Flytt(egen, eier, h.vare, h.grunn, sett);
}

void Skriv(std::ostream& ut, const Tilstand& t)
{
	ut << VERSJON << ' ' << t.dag << ' ';
	for (int n : t.dager) ut << n << ' ';
	const auto& h = t.tatt;
	ut << int(h.grunn) << ' ' << h.fra << ' ' << h.til << ' ' << int(h.vare) << ' ' << h.antall << ' ' << int(h.sett) << ' ';
}

bool Les(std::istream& inn, Tilstand& t)
{
	Tilstand ny; int versjon, grunn, vare, sett;
	if (!(inn >> versjon >> ny.dag) || versjon != VERSJON || ny.dag < 0) return false;
	for (const Regel& r : REGLER)
	{
		int& n = ny.dager[int(r.grunn) - 1];
		if (!(inn >> n) || n < 0 || n > r.dager || n > ny.dag) return false;
	}
	auto& h = ny.tatt;
	if (!(inn >> grunn >> h.fra >> h.til >> vare >> h.antall >> sett) || sett < 0 || sett > 1) return false;
	if (!grunn)
	{
		if (h.fra != -1 || h.til != -1 || vare != VARER || h.antall || sett) return false;
	}
	else
	{
		if (grunn < 1 || grunn >= int(Grunn::Antall) || h.fra < 0 || h.til < 0 || h.fra == h.til || vare < 0 || vare >= VARER || h.antall != MENGDE) return false;
		bool mulig = false;
		for (const Regel& r : REGLER) if (int(r.grunn) == grunn && ny.dag >= r.dager && !ny.dager[grunn - 1])
			for (Vare v : r.valg) { if (v == VARER) break; if (v == vare) mulig = true; }
		if (!mulig) return false;
		h.grunn = Grunn(grunn); h.vare = Vare(vare); h.sett = sett != 0;
	}
	t = ny; return true;
}
}
