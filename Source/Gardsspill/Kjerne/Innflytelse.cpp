#include "Innflytelse.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::innflytelse
{
constexpr int UTGAVE = 1;
constexpr int GRUNNPRIS[] = {1, 1, 1, 1}; // krig, fred, allianse, flyktninger
static_assert(sizeof(GRUNNPRIS) / sizeof(int) == int(Sak::Antall));
static_assert(MINSTE_VEKT > 0 && MINSTE_VEKT < VEKT);

int Morgen(Konto& k, const Dag& d)
{
	if (d.dag <= k.dag) return 0;
	k.dag = d.dag;
	if (d.voksne <= 0 || d.fornoyde <= 0 || d.sultne || d.dode) return 0;
	// Ett poeng for hver hel tredel som er fornøyd.
	const int opptjent = int(1LL * PER_DAG * std::min(d.fornoyde, d.voksne) / d.voksne);
	const int inn = std::min(opptjent, TAK - k.poeng);
	k.poeng += inn;
	return inn;
}

int Pris(Sak sak, int styrke)
{
	if (int(sak) < 0 || sak >= Sak::Antall || styrke < 1 || styrke > MAKS_STYRKE) return 0;
	return GRUNNPRIS[int(sak)] * styrke;
}

bool Kan(const Konto& k, Sak sak, int styrke, int nylig)
{
	const int pris = Pris(sak, styrke);
	return nylig >= 0 && pris > 0 && k.poeng >= pris;
}

int Gi(Konto& k, Sak sak, int styrke, int nylig)
{
	if (!Kan(k, sak, styrke, nylig)) return 0;
	k.poeng -= Pris(sak, styrke);
	return std::max(MINSTE_VEKT, VEKT - nylig) * styrke;
}

void Skriv(std::ostream& o, const Konto& k) { o << UTGAVE << ' ' << k.poeng << ' ' << k.dag << ' '; }
bool Les(std::istream& i, Konto& k)
{
	int utgave = 0; Konto ny;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.poeng >> ny.dag)) return false;
	if (ny.poeng < 0 || ny.poeng > TAK || ny.dag < 0) return false;
	k = ny;
	return true;
}
}
