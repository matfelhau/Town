#include "Herre.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::herre
{
constexpr int VERSJON = 1, SLAG = int(std::size(regler));
constexpr Vare MAT[] = {FISK, BAER, KAAL}; // kortest holdbarhet først
static_assert(SLAG > 1);

bool Avtal(Styre& s, int herre)
{
	if (herre != s.herre || s.avtale) return false;
	s.avtale = true; return true;
}

Avgift Krev(Styre& s, int aar, const Telling& t, uint32_t slump)
{
	Avgift a;
	if (!s.avtale || aar <= s.sistAar) return a;
	long long mat = 0;
	for (Vare v : MAT)
	{
		if (t.lager[v] < 0) return a;
		mat += t.lager[v];
	}
	s.sistAar = aar;
	const auto& regel = regler[s.slag];
	const int skjult = t.teller < 0 ? 0 : int(std::clamp<long long>(t.skjult, 0, mat));
	const bool tatt = skjult && int(slump % PROSENT) < regel.oppsyn;
	// Kontroll avslører hele lageret. Gjemt mat tas som bot ut over vanlig avgift.
	long long krav = (mat - (tatt ? 0 : skjult)) / TIDEL;
	if (tatt)
	{
		a.tatt = t.teller; a.bot = int(std::min<long long>(skjult, mat - krav)); krav += a.bot;
	}
	else if (mat < t.vinterbehov && t.tale >= regel.tale && krav)
	{
		a.lettet = true; krav /= LETTELSE;
	}
	for (Vare v : MAT) { a.brukt[v] = int(std::min<long long>(t.lager[v], krav)); krav -= a.brukt[v]; }
	return a;
}

int Vern(Styre& s, int angrep, int fiender)
{
	if (!s.avtale || fiender < 1 || angrep <= s.sistAngrep) return 0;
	s.sistAngrep = angrep;
	return std::min(fiender, regler[s.slag].vern);
}

bool Dod(Styre& s, int herre, uint32_t slump)
{
	if (herre != s.herre || s.herre == INT_MAX) return false;
	++s.herre; s.avtale = false;
	// Ny avtale gir ikke rett til ny avgift eller nytt vern for samme år eller slag.
	s.slag = (s.slag + 1 + int(slump % (SLAG - 1))) % SLAG;
	return true;
}

void Skriv(std::ostream& o, const Styre& s)
{
	o << VERSJON << ' ' << s.herre << ' ' << s.slag << ' ' << s.sistAar << ' ' << s.sistAngrep << ' ' << int(s.avtale) << ' ';
}
bool Les(std::istream& i, Styre& s)
{
	Styre ny; int v, avtale;
	if (!(i >> v >> ny.herre >> ny.slag >> ny.sistAar >> ny.sistAngrep >> avtale) || v != VERSJON ||
		ny.herre < 1 || ny.slag < 0 || ny.slag >= SLAG || ny.sistAar < 0 || ny.sistAngrep < 0 || avtale < 0 || avtale > 1) return false;
	ny.avtale = avtale != 0; s = ny; return true;
}
}
