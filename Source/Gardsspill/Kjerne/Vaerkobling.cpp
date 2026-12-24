#include "Vaerkobling.h"
#include "Bygd.h"
#include "Katalog.h"
#include <algorithm>

namespace gard::vaer
{
Dag Morgen(Tilstand& t, const Bygd& g)
{
	const int dag = g.Dag();
	const uint32_t kast = katalog::Bland(g.Hjemsted().fro, uint32_t(dag));
	const auto s = Morgen(t, dag, int(g.Tid()), kast);
	return {g.teller.vaer, s, Varsel(t, int(g.Tid(dag + 1))), g.Tid() == Aarstid::Vinter ? 0 : Virkning(t).vekst};
}

int Vekst(const Dag& d, int fra, int til)
{
	const auto hittil = [&](int t) { return std::clamp(t, 0, DOGN) * d.vekst / PROSENT; };
	return std::max(0, hittil(til) - hittil(fra));
}
}
