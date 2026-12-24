#include "Skikkerkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::skikkerkobling
{
std::vector<skikker::Skikk> Morgen(const Bygd& g, const Bok& b)
{
	auto idag = b.skikker;
	skikker::Morgen(idag, g.Dag());
	return skikker::Idag(idag);
}

Nytt Kveld(const Bygd& g, Bok& b)
{
	Nytt n;
	if (g.tikk % DOGN != DOGN - 1 || g.Dag() <= b.skikker.dag) return n;
	const bool gammel = !b.skikker.dag && g.Dag() > 1;
	skikker::Morgen(b.skikker, g.Dag());

	// Ved innkobling i en eldre bygd skal vi ikke gi alle de døde samme merkedag.
	if (!gammel) n.dode = std::max(0, int(g.graver.size()) - b.graver);
	b.graver = int(g.graver.size());
	if (n.dode) skikker::Merk(b.skikker, skikker::Hendelse::Dodsfall);

	// Krigsfolk::Fred tar byen ut av krig. Flere avtaler kan dele samme fredsdag.
	for (int by : b.krig) if (!g.krigsfolk.krig.contains(by)) ++n.fred;
	b.krig.clear();
	for (const auto& par : g.krigsfolk.krig) b.krig.insert(par.first);
	if (n.fred) skikker::Merk(b.skikker, skikker::Hendelse::Fred);

	if (g.Tid() == Aarstid::Vinter)
	{
		for (const auto& f : g.folk) if (f.doegn.sulten > 0) b.sult = true;
		if (b.sult && g.Tid(g.Dag() + 1) != Aarstid::Vinter)
		{
			n.sultevinter = true;
			skikker::Merk(b.skikker, skikker::Hendelse::Sultevinter);
			b.sult = false;
		}
	}
	else b.sult = false;
	return n;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.graver << ' ' << int(b.sult) << ' ' << b.krig.size() << ' ';
	for (int by : b.krig) o << by << ' ';
	skikker::Skriv(o, b.skikker);
}
bool Les(std::istream& i, Bok& b)
{
	Bok ny; int v, sult, n;
	if (!(i >> v >> ny.graver >> sult >> n) || v != VERSJON || ny.graver < 0 ||
		sult < 0 || sult > 1 || n < 0 || n > MAKS_KRIGER) return false;
	ny.sult = sult != 0;
	while (n--)
	{
		int by;
		if (!(i >> by) || by < 0 || !ny.krig.insert(by).second) return false;
	}
	if (!skikker::Les(i, ny.skikker)) return false;
	b = std::move(ny);
	return true;
}
}
