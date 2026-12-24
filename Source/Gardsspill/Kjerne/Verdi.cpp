#include "Verdi.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>

namespace gard::verdi
{
constexpr int UTGAVE = 1, MINSTE_BEHOV = 20;
constexpr int LAV = 40, HOY = 200; // prosent, som i nabo::Verdi
constexpr Vareinfo MAT = {200, 3, 9, 0};
constexpr Vareinfo VARER_INFO[] = {
	{100, 4, 0, 40}, // ved: ett hus på fire folk bruker 16 per vinternatt
	{200, 0, 0, 60}, // stein
	MAT, // fisk
	MAT, // kål
	MAT, // bær
	{200, 0, 0, 108}, // jern
	{200, 0, 0, 108}, // kull
	{200, 0, 0, 108}  // krystaller
};
constexpr int ANTALL = int(sizeof(VARER_INFO) / sizeof(Vareinfo));
static_assert(ANTALL >= VARER);

static bool Gyldig(Lager l) { return l.antall >= 0 && l.folk >= 0 && l.dagerTilVaar >= 0; }
static int Behov(Vareinfo v, Lager l)
{
	const int dager = v.dager ? v.dager : l.dagerTilVaar;
	const long long daglig = std::min(1LL * v.dagsbehov * l.folk, 1LL * INT_MAX);
	return int(std::clamp(daglig * dager + v.reserve, 1LL * MINSTE_BEHOV, 1LL * INT_MAX));
}

static int Pris(Vareinfo v, int prosent) { return int(1LL * v.grunnverdi * prosent / 100); }
int Verdi(int vare, Lager l)
{
	if (vare < 0 || vare >= ANTALL || !Gyldig(l)) return 0;
	const auto& v = VARER_INFO[vare];
	return Pris(v, int(std::max(1LL * LAV, HOY - 100LL * l.antall / Behov(v, l))));
}

int Rettferdig(int gir, int faar) { return gir < 0 || faar < 0 ? -INT_MAX : faar - gir; }

// Tell hver enhet ved antallet på lager rett før den legges inn, også ved retur.
// Hopp til neste prosentgrense så selv et fullt lager tar høyst HOY-LAV+1 steg.
static long long Sum(int vare, Lager l, int slutt)
{
	const auto& v = VARER_INFO[vare]; const int behov = Behov(v, l);
	long long sum = 0;
	while (l.antall < slutt)
	{
		const long long trinn = 100LL * l.antall / behov;
		if (trinn >= HOY - LAV) return sum + 1LL * (slutt - l.antall) * Pris(v, LAV);
		const int neste = int(std::min(1LL * slutt, ((trinn + 1) * behov + 99) / 100));
		sum += 1LL * (neste - l.antall) * Pris(v, HOY - int(trinn));
		l.antall = neste;
	}
	return sum;
}

int Rettferdig(Parti gir, Parti faar)
{
	const auto lov = [](Parti p) { return p.vare >= 0 && p.vare < ANTALL && p.antall > 0 && Gyldig(p.lager); };
	if (!lov(gir) || !lov(faar) || gir.vare == faar.vare || gir.antall > gir.lager.antall || faar.antall > INT_MAX - faar.lager.antall) return -INT_MAX;
	const int foer = gir.lager.antall; gir.lager.antall -= gir.antall;
	const long long forskjell = Sum(faar.vare, faar.lager, faar.lager.antall + faar.antall) - Sum(gir.vare, gir.lager, foer);
	return int(std::clamp(forskjell, -1LL * INT_MAX, 1LL * INT_MAX));
}

void Skriv(std::ostream& o, const Lager& l) { o << UTGAVE << ' ' << l.antall << ' ' << l.folk << ' ' << l.dagerTilVaar << ' '; }
bool Les(std::istream& i, Lager& l)
{
	int utgave = 0; Lager ny;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.antall >> ny.folk >> ny.dagerTilVaar) || !Gyldig(ny)) return false;
	l = ny;
	return true;
}
}
