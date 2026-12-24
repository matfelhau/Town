#include "Nodmat.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::nodmat
{
Maaltid Spis(Forraad& f, int vanligMat, int sult)
{
	if (vanligMat > 0 || sult < SULTEN) return {};
	// Spar såkornet så lenge suppe er nok. Ved akutt sult teller metthet mest.
	const Rett* valg = nullptr;
	for (const auto& r : RETTER)
	{
		if (f.*r.vare <= 0) continue;
		if (!valg || (sult >= UTSULTET && r.metthet > valg->metthet)) valg = &r;
	}
	if (!valg) return {};
	Maaltid m;
	--(f.*(valg->vare));
	m.brukt.*(valg->vare) = 1;
	m.metthet = valg->metthet;
	m.svakhet = valg->svakhet;
	return m;
}

int KanSaa(const Forraad& f, int ruter)
{
	return std::max(0,std::min(ruter,f.saakorn/KORN_PER_RUTE));
}

void Skriv(std::ostream& o, const Forraad& f)
{
	o << UTGAVE;
	for (const auto& r : RETTER) o << ' ' << f.*r.vare;
	o << '\n';
}

bool Les(std::istream& i, Forraad& f)
{
	int v;
	Forraad ny;
	if (!(i >> v) || v != UTGAVE) return false;
	for (const auto& r : RETTER)
		if (!(i >> ny.*r.vare) || ny.*r.vare < 0) return false;
	f = ny;
	return true;
}
}
