#include "Svindel.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::svindel
{
Svar Handel(Selger& s, Tilbud t, Kjoper k)
{
	if (s.flyttet || !k.vilKjope || t.lovet < 1 || int(t.knep) < 0 || t.knep >= Knep::Antall) return {};
	if (t.knep == Knep::Ingen)
	{
		if (s.tillitsgjeld) --s.tillitsgjeld;
		return {t.lovet};
	}
	if (!t.iNod) return {};
	if (t.knep == Knep::Kur)
	{
		// Vann og urter endrer ikke sykdommen. Kjøperen kan likevel gi kuren æren.
		if (!t.omreisende || !k.syk || s.tillitsgjeld) return {};
		return {t.lovet,false,k.friskAvSegSelv};
	}
	if (t.lovet < 2) return {};
	if ((t.knep == Knep::Sand ? k.sjekkerBunn : k.kontrollveier) || s.tillitsgjeld)
	{
		s.tillitsgjeld = std::min(MAKS_GJELD,s.tillitsgjeld + TAP);
		return {0,true};
	}
	return {t.lovet - std::max(1,t.lovet/DEL)};
}

bool Flytt(Selger& s)
{
	if (!s.tillitsgjeld || s.flyttet) return false;
	s.flyttet = true;
	return true;
}

void Skriv(std::ostream& o, const Selger& s)
{
	o << UTGAVE << ' ' << s.tillitsgjeld << ' ' << int(s.flyttet) << '\n';
}

bool Les(std::istream& i, Selger& s)
{
	int v, gjeld, flyttet;
	if (!(i >> v >> gjeld >> flyttet) || v != UTGAVE || gjeld < 0 || gjeld > MAKS_GJELD ||
		flyttet < 0 || flyttet > 1 || (flyttet && !gjeld)) return false;
	s = {gjeld,flyttet != 0};
	return true;
}
}
