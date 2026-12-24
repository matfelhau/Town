#include "Dykking.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::dykking
{
static int Pust(int ovelse) { return PUST + ovelse * TRENING; }
static int Forbruk(const Dykk& d) { return SOK + d.dybde / PER_DYBDE + (d.kaldt ? KULDE : 0); }

bool Start(Dykk& d, Folk dykker, Folk vakt, int dybde, int ovelse, bool kaldt, bool ivrig)
{
	if (d.dykker >= 0 || !dykker.voksen || !vakt.voksen || dykker.id < 0 || vakt.id < 0 || dykker.id == vakt.id) return false;
	if (dybde < 1 || dybde > MAKS_DYBDE) return false;
	ovelse = std::clamp(ovelse, 0, MAKS_OVELSE);
	d = {dykker.id, vakt.id, dybde, ovelse, Pust(ovelse), 0, 0, kaldt, ivrig, false};
	return true;
}

Nytt Let(Dykk& d, uint32_t slump)
{
	if (d.dykker < 0) return {};
	int bruk = Forbruk(d);
	// Også en lagring med uventet lite luft skal gi en hel omgang med varsel.
	if (!d.varslet && d.luft <= bruk)
	{
		d.varslet = true;
		return {true};
	}
	if (!d.varslet || d.ivrig)
	{
		d.luft = std::max(0, d.luft - bruk);
		int sjanse = SKJELL + d.dybde * PER_METER + d.ovelse * PER_OVELSE - (d.kaldt ? KALDT : 0);
		if (int(slump % PROSENT) < sjanse && d.skjell < MAKS_SKJELL)
		{
			++d.skjell;
			if (slump / PROSENT % PROSENT < PERLE) ++d.perler;
		}
	}
	if (d.varslet)
	{
		// Den ivrige prøvde én gang til. Vakten trekker opp den som ikke har luft igjen.
		Nytt n{false, true, d.luft == 0, d.skjell, d.perler};
		d = {};
		return n;
	}
	d.varslet = d.luft <= bruk;
	return {d.varslet};
}

void Skriv(std::ostream& o, const Dykk& d)
{
	o << VERSJON << ' ' << d.dykker << ' ' << d.vakt << ' ' << d.dybde << ' ' << d.ovelse << ' '
		<< d.luft << ' ' << d.skjell << ' ' << d.perler << ' ' << int(d.kaldt) << ' ' << int(d.ivrig) << ' ' << int(d.varslet) << ' ';
}

bool Les(std::istream& i, Dykk& d)
{
	Dykk lest; int v, kaldt, ivrig, varslet;
	if (!(i >> v) || v != VERSJON || !(i >> lest.dykker >> lest.vakt >> lest.dybde >> lest.ovelse
		>> lest.luft >> lest.skjell >> lest.perler >> kaldt >> ivrig >> varslet)) return false;
	if (lest.dykker == -1 && lest.vakt == -1) { d = {}; return true; }
	if (lest.dykker < 0 || lest.vakt < 0 || lest.dykker == lest.vakt) return false;
	lest.dybde = std::clamp(lest.dybde, 1, MAKS_DYBDE);
	lest.ovelse = std::clamp(lest.ovelse, 0, MAKS_OVELSE);
	lest.luft = std::clamp(lest.luft, 1, Pust(lest.ovelse));
	lest.skjell = std::clamp(lest.skjell, 0, MAKS_SKJELL);
	lest.perler = std::clamp(lest.perler, 0, lest.skjell);
	lest.kaldt = kaldt > 0; lest.ivrig = ivrig > 0; lest.varslet = varslet > 0;
	d = lest;
	return true;
}
}
