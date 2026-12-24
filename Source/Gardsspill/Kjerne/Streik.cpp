#include "Streik.h"
#include <istream>
#include <ostream>

namespace gard::streik
{
using mening::Sak;
constexpr int VERSJON = 1;

bool Streiker(const Tilstand& t) { return t.sak != Sak::Antall; }

bool Morgen(Tilstand& t, const mening::Tilstand& m, int dag)
{
	if (dag <= t.morgen) return false;
	t.morgen = dag;
	// Etter samtalen må det gå en ny rekke dårlige dager. Vi endrer aldri personens mening.
	if (Streiker(t) || !mening::VilDra(m) || dag - t.hort < mening::DAGER) return false;
	// Det som trekker mest ned. Ved lik vekt kommer mat før seng osv. Bare når alt er rettet opp, gjelder klagen det som var galt i går.
	int verst = 0;
	for (int i = 0; i < int(Sak::Antall); ++i) if (i != int(Sak::Igar) && m.bidrag[i] < verst)
	{
		verst = m.bidrag[i]; t.sak = Sak(i);
	}
	if (!verst && m.bidrag[int(Sak::Igar)] < 0) t.sak = Sak::Igar;
	return Streiker(t);
}

bool Lytt(Tilstand& t, int hvem, int tilhorer, Sak sak)
{
	if (!Streiker(t) || hvem < 0 || tilhorer < 0 || hvem == tilhorer || sak != t.sak) return false;
	t.hort = t.morgen; t.sak = Sak::Antall; return true;
}

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << VERSJON << ' ' << t.morgen << ' ' << t.hort << ' ' << int(t.sak) << '\n';
}

bool Les(std::istream& i, Tilstand& t)
{
	Tilstand ny; int versjon, sak;
	if (!(i >> versjon >> ny.morgen >> ny.hort >> sak) || versjon != VERSJON) return false;
	if (ny.hort < 0 || ny.hort > ny.morgen || (ny.hort && ny.hort < mening::DAGER)) return false;
	if (sak < 0 || sak > int(Sak::Antall)) return false;
	ny.sak = Sak(sak);
	if (Streiker(ny) && ny.morgen - ny.hort < mening::DAGER) return false;
	t = ny; return true;
}
}
