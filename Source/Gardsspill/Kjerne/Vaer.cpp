#include "Vaer.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::vaer
{
static_assert(std::size(typer) == int(Slag::Antall));
static bool Langvarig(Slag s) { return s == Slag::Torke || s == Slag::Flom; }
static Slag Trekk(const Tilstand& t, int aarstid)
{
	int kast = int(t.neste % PROSENT);
	for (int i = 0; i < int(Slag::Antall); ++i)
	{
		kast -= typer[i].sjanse[std::clamp(aarstid, 0, 3)];
		if (kast >= 0) continue;
		if (Langvarig(Slag(i)) && t.idag == Slag(i) && t.rekke >= MAKS_DAGER) return Slag::Klart;
		return Slag(i);
	}
	return Slag::Klart;
}
Slag Varsel(const Tilstand& t, int nesteAarstid)
{
	const Slag s = Trekk(t, nesteAarstid);
	if (s == Slag::Uvaer || int(t.neste / PROSENT % PROSENT) >= FEILVARSEL) return s;
	return s == Slag::Klart ? Slag::Vind : Slag::Klart;
}
Slag Morgen(Tilstand& t, int dag, int aarstid, uint32_t slump)
{
	if (dag <= t.dag) return t.idag;
	// Ved oppstart eller hopp over en dag finnes det ikke noe varsel for denne morgenen.
	const Slag s = t.dag > 0 && dag - t.dag == 1 ? Trekk(t, aarstid) : Slag::Klart;
	t.lyn = int(t.neste / PROSENT / PROSENT % PROSENT) < typer[int(s)].lyn;
	t.rekke = !Langvarig(s) ? 0 : s == t.idag ? t.rekke + 1 : 1;
	t.dag = dag; t.idag = s; t.neste = slump; return s;
}
Effekt Virkning(const Tilstand& t) { Effekt e = typer[int(t.idag)].effekt; e.lyn = t.lyn; return e; }
const char* Himmel(Slag s) { return typer[int(s)].navn; }
void Skriv(std::ostream& ut, const Tilstand& t)
{
	ut << VERSJON << ' ' << t.dag << ' ' << t.rekke << ' ' << int(t.idag) << ' ' << t.neste << ' ' << int(t.lyn) << '\n';
}
bool Les(std::istream& inn, Tilstand& t)
{
	Tilstand a; int v, s, lyn; long long neste;
	if (!(inn >> v >> a.dag >> a.rekke >> s >> neste >> lyn) || v != VERSJON || a.dag < 0 || s < 0 || s >= int(Slag::Antall)) return false;
	a.idag = Slag(s);
	if (a.rekke < 0 || a.rekke > MAKS_DAGER || Langvarig(a.idag) != (a.rekke > 0)) return false;
	if (neste < 0 || neste > UINT32_MAX || lyn < 0 || lyn > 1 || (lyn && !typer[s].lyn) || (!a.dag && s)) return false;
	a.neste = uint32_t(neste); a.lyn = lyn != 0; t = a; return true;
}
}
