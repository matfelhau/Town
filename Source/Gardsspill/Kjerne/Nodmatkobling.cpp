#include "Nodmatkobling.h"
#include "Nodmat.h"
#include "Bygd.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>

namespace gard::nodmatkobling
{
constexpr int VERSJON = 1, PROSENT = 100;

// Samme steder som Matsteder. En positiv beholdning er nok til at nødmat ikke velges.
// Avstand og reservasjoner er ikke med i denne vurderingen.
static bool HarMat(const Bygd& g)
{
	for (Slag s : {Slag::Lager, Slag::Haug, Slag::Sankerhytte})
		for (int id : g.Alle(s))
		{
			const auto& t = g.ting.at(id);
			if (t.varer[FISK] || t.varer[KAAL] || t.varer[BAER]) return true;
		}
	return false;
}

int LesAv(Maaling& m, const Bygd& g, int bark)
{
	if (g.tikk <= m.sist || m.vakter == INT_MAX) return 0;
	if (m.sist < 0 || m.sist / DOGN != g.tikk / DOGN) ++m.dager;
	m.sist = g.tikk; ++m.vakter;
	if (HarMat(g)) return 0;
	++m.tomt;
	nodmat::Forraad f; f.bark = std::max(0, bark);
	int antall = 0, sultne = 0;
	for (const auto& p : g.folk)
	{
		if (p.sult >= tall::SULT_SPISER || (p.plan.gjor == Gjor::Spis && p.plan.begynt)) continue;
		// Bygd teller gjenværende metthet, Nodmat teller sult fra 0 til 100.
		const int sult = PROSENT * (tall::METT - std::max(0, p.sult)) / tall::METT;
		if (sult < nodmat::SULTEN) continue;
		++sultne; antall += nodmat::Spis(f, 0, sult).brukt.bark;
	}
	if (sultne) ++m.mangel;
	m.sultne += sultne; m.supper += antall;
	if (antall && m.sisteBarkdag != g.Dag()) { ++m.barkdager; m.sisteBarkdag = g.Dag(); }
	return antall;
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.sist << ' ' << m.vakter << ' ' << m.tomt << ' ' << m.mangel << ' ' << m.sultne << ' '
		<< m.supper << ' ' << m.dager << ' ' << m.barkdager << ' ' << m.sisteBarkdag << ' ';
}
bool Les(std::istream& i, Maaling& m)
{
	int v; Maaling ny;
	if (!(i >> v >> ny.sist >> ny.vakter >> ny.tomt >> ny.mangel >> ny.sultne >> ny.supper >> ny.dager >> ny.barkdager >> ny.sisteBarkdag)
		|| v != VERSJON || ny.sist < -1 || ny.vakter < 0 || ny.vakter > 1LL + ny.sist || ny.tomt < 0 || ny.tomt > ny.vakter ||
		ny.mangel < 0 || ny.mangel > ny.tomt || ny.sultne < ny.mangel || ny.sultne > 1LL * INT_MAX * ny.mangel || ny.supper < 0 || ny.supper > ny.sultne ||
		ny.dager < 0 || ny.dager > ny.vakter || ny.dager > ny.sist / DOGN + 1 || ny.barkdager < 0 || ny.barkdager > ny.dager ||
		ny.barkdager > ny.mangel || ny.barkdager > ny.supper || ny.sisteBarkdag < ny.barkdager || ny.sisteBarkdag > ny.sist / DOGN + 1 ||
		(!ny.mangel != !ny.sultne) || (!ny.supper != !ny.barkdager) || (!ny.barkdager != !ny.sisteBarkdag) ||
		(!ny.vakter != !ny.dager) || (!ny.vakter != (ny.sist < 0))) return false;
	m = ny; return true;
}
}
