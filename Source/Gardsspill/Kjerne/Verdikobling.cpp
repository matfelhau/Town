#include "Verdikobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard::verdikobling
{
Oversikt Morgen(const Bygd& g)
{
	int dager = 1;
	while (dager < 4 * AARSDAGER && g.Aar(g.Dag() + dager) == g.Aar()) ++dager;
	Oversikt ut;
	for (int v = 0; v < VARER; ++v) ut.felles[v] = {g.Antall(Vare(v)), int(g.folk.size()), dager};
	for (int id : g.Alle(Slag::Hus)) if (const int folk = g.Bor(id))
	{
		// Ting::varer i et hus er materialer til arbeidet. Bygda har ennå ikke egne forråd i husene.
		for (auto& l : ut.hus[id]) l = {0, folk, dager};
	}
	return ut;
}

void Skriv(std::ostream& o, const Oversikt& v)
{
	for (const auto& l : v.felles) verdi::Skriv(o, l);
	o << v.hus.size() << ' ';
	for (const auto& [id, varer] : v.hus)
	{
		o << id << ' ';
		for (const auto& l : varer) verdi::Skriv(o, l);
	}
}

bool Les(std::istream& i, Oversikt& v)
{
	const auto les = [&](Varer& varer) {
		for (auto& l : varer) if (!verdi::Les(i, l) || l.folk != varer[0].folk || l.dagerTilVaar != varer[0].dagerTilVaar) return false;
		return true;
	};
	Oversikt ny;
	if (!les(ny.felles)) return false;
	const int dager = ny.felles[0].dagerTilVaar;
	int folk = ny.felles[0].folk, n = 0;
	if (dager < 1 || dager > 4 * AARSDAGER || !(i >> n) || n < 0 || n > folk) return false;
	while (n--)
	{
		int id = 0;
		if (!(i >> id) || id < 0 || ny.hus.count(id)) return false;
		auto& varer = ny.hus[id];
		if (!les(varer) || varer[0].dagerTilVaar != dager || varer[0].folk < 1 || varer[0].folk > folk) return false;
		folk -= varer[0].folk;
	}
	v = std::move(ny);
	return true;
}
}
