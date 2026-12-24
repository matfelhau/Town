#include "Gjengroddkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::gjengroddkobling
{
constexpr int VERSJON = 1, MAKS_HUS = 1000000;

void Morgen(Maaling& m, const Bygd& g)
{
	if (g.Dag() <= m.dag) return;
	m.dag = g.Dag();
	for (int id : g.Alle(Slag::Hus))
	{
		auto& h = m.hus[id];
		const bool bebodd = g.Bor(id) > 0;
		// Tomme morgener før første familie skilles fra tomgang etter utflytting.
		if (!bebodd && h.dager == h.tomme) ++h.foerInnflytting;
		if (bebodd || h.sist != m.dag-1) h.naa = 0;
		if (!bebodd) { ++h.tomme; ++h.naa; h.lengst = std::max(h.lengst,h.naa); }
		++h.dager; h.sist = m.dag;
		gjengrodd::Morgen(h.tomt,bebodd);
	}
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.hus.size() << ' ';
	for (const auto& [id,h] : m.hus)
	{
		o << id << ' ' << h.sist << ' ' << h.dager << ' ' << h.tomme << ' ' << h.naa << ' ' << h.lengst << ' ' << h.foerInnflytting << ' ';
		gjengrodd::Skriv(o,h.tomt);
	}
}

bool Les(std::istream& i, Maaling& m)
{
	Maaling ny; int v, n;
	if (!(i >> v >> ny.dag >> n) || v != VERSJON || ny.dag < 0 || n < 0 || n > MAKS_HUS) return false;
	while (n--)
	{
		int id; Hus h;
		if (!(i >> id >> h.sist >> h.dager >> h.tomme >> h.naa >> h.lengst >> h.foerInnflytting) ||
			id < 0 || h.sist > ny.dag || h.dager < 1 || h.dager > h.sist || h.tomme > h.dager ||
			h.naa < 0 || h.naa > h.lengst || h.lengst > h.tomme || h.foerInnflytting < 0 || h.foerInnflytting > h.tomme ||
			(h.tomme == h.dager && h.foerInnflytting != h.dager) || !gjengrodd::Les(i,h.tomt) || h.tomt.revet ||
			h.tomt.tommeDager > h.dager || (gjengrodd::KanBo(h.tomt) && h.tomt.tommeDager != h.tomme) ||
			!ny.hus.emplace(id,h).second) return false;
	}
	m = std::move(ny); return true;
}
}
