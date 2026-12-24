#include "Tale.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::tale
{
constexpr int MIDT = MAKS / 2, VEKT = 2, PER_POENG = 10;
static bool Gyldig(int n) { return n >= 0 && n <= MAKS; }

bool Hold(Tale& t, int dag, int leder, int sak, int evne, int hardhet)
{
	if (dag <= t.dag || leder < 0 || sak < 0 || !Gyldig(evne) || !Gyldig(hardhet)) return false;
	t = {dag,leder,sak,evne,hardhet,{}}; return true;
}

bool Hor(Tale& t, int person, int tillit)
{
	if (t.dag < 0 || person < 0 || person == t.leder || !Gyldig(tillit) || t.tillit.size() >= FLEST) return false;
	return t.tillit.emplace(person,tillit).second;
}

int Virkning(const Tale& t, int dag, int person, int sak)
{
	if (t.dag < 0 || dag < t.dag || sak != t.sak) return 0;
	const int alder = dag - t.dag;
	if (alder >= DAGER) return 0;
	const auto i = t.tillit.find(person); if (i == t.tillit.end()) return 0;
	// Taleevnen veier dobbelt. Høy tillit kan veie opp for et hardt vedtak.
	const int n = VEKT * (t.evne - MIDT) + i->second - t.hardhet;
	const int poeng = std::clamp(n / PER_POENG,-UTSLAG,UTSLAG);
	return poeng * (DAGER - alder) / DAGER;
}

void Skriv(std::ostream& o, const Tale& t)
{
	o << UTGAVE << ' ' << t.dag << ' ' << t.leder << ' ' << t.sak << ' ' << t.evne << ' ' << t.hardhet << ' ' << t.tillit.size() << ' ';
	for (const auto& [id,n] : t.tillit) o << id << ' ' << n << ' ';
}

bool Les(std::istream& i, Tale& t)
{
	int v, dag, leder, sak, evne, hardhet, antall; Tale ny;
	if (!(i >> v >> dag >> leder >> sak >> evne >> hardhet >> antall) || v != UTGAVE || antall < 0 || antall > FLEST) return false;
	if (dag == -1)
	{
		if (leder != -1 || sak != -1 || evne || hardhet || antall) return false;
	}
	else if (!Hold(ny,dag,leder,sak,evne,hardhet)) return false;
	while (antall--)
	{
		int id,n; if (!(i >> id >> n) || !Hor(ny,id,n)) return false;
	}
	t = std::move(ny); return true;
}
}
