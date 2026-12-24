#include "Ovelsekobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::ovelsekobling
{
Dag LesDag(const Bygd& g, Bok& bok)
{
	Dag d;
	if (g.tikk % DOGN != tall::VAKT_SOVER || g.Dag() <= bok.dag) return d;
	bok.dag = g.Dag();
	for (const Folk& f : g.folk)
		if (!f.barn && f.jobb == Jobb::Vakt && !g.Sengeliggende(f)) d.vakter.emplace(f.id, 0);

	// Tillit til en vakt er summen av de andre vaktenes forhold til denne personen.
	for (const Folk& f : g.folk) if (d.vakter.contains(f.id))
		for (auto& [id, tillit] : d.vakter) if (id != f.id)
		{
			auto i = f.person.kjente.find(id);
			if (i != f.person.kjente.end()) tillit += i->second.tall;
		}
	if (!g.strid.flokk && d.vakter.size() <= ovelse::MAKS_LAG)
		d.mulig = int(d.vakter.size()) * (NATT - tall::VAKT_SOVER) * NORMALFART;
	if (bok.dag % UKE == 0) d.arbeid = ovelse::Ov(bok.lag, d.vakter, d.mulig);
	ovelse::Velg(bok.lag, d.vakter);
	d.kaptein = bok.lag.kaptein;
	d.mot = ovelse::Mot(bok.lag, d.vakter);
	return d;
}

void Skriv(std::ostream& o, const Bok& bok)
{
	o << VERSJON << ' ' << bok.dag << ' ';
	ovelse::Skriv(o, bok.lag);
}
bool Les(std::istream& i, Bok& bok)
{
	int v; Bok lest;
	if (!(i >> v >> lest.dag) || v != VERSJON || lest.dag < 0 || !ovelse::Les(i, lest.lag)) return false;
	bok = std::move(lest);
	return true;
}
}
