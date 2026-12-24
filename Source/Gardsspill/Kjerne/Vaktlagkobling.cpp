#include "Vaktlagkobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::vaktlagkobling
{
bool Folg(Forsok& f, const Bygd& g, bool dugnad)
{
	if (g.tikk % DOGN != NATT || f.natt >= g.Dag()) return false;
	if (f.natt) vaktlag::Morgen(f.lag,g.ulver.sist == f.natt);
	std::vector<int> klare;
	std::vector<std::pair<int,int>> kjenner;
	for (const auto& p : g.folk)
	{
		if (p.barn || (!dugnad && p.jobb != Jobb::Vakt) || g.Sengeliggende(p)) continue;
		klare.push_back(p.id);
		if (p.partner >= 0) kjenner.emplace_back(p.id,p.partner);
		for (const auto& [id,forhold] : p.kjent) if (forhold.first > 0) kjenner.emplace_back(p.id,id);
	}
	vaktlag::Skift(f.lag,klare,kjenner);
	f.natt = g.Dag();
	return true;
}

void Skriv(std::ostream& o, const Forsok& f)
{
	o << UTGAVE << ' ' << f.natt << ' ';
	vaktlag::Skriv(o,f.lag);
}

bool Les(std::istream& i, Forsok& f)
{
	Forsok ny;
	int v;
	if (!(i >> v >> ny.natt) || v != UTGAVE || ny.natt < 0 || !vaktlag::Les(i,ny.lag) ||
		(!ny.natt && ny.lag != vaktlag::Lag{})) return false;
	f = ny;
	return true;
}
}
