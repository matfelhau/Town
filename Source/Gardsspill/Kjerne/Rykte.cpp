#include "Rykte.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::rykte
{
const Ord* Finn(const Historie& h, int person)
{
	for (const auto& o : h.hort) if (o.person == person) return &o;
	return nullptr;
}

int Avvik(const Historie& h, int person)
{
	const auto* o = Finn(h,person);
	return o ? o->alvor - h.hort.front().alvor : -1;
}

static bool LeggTil(Historie& h, Ord o)
{
	if (o.person < 0 || o.alvor < 0 || o.alvor > MAKS_ALVOR || h.hort.size() >= MAKS_FOLK || Finn(h,o.person)) return false;
	if (h.hort.empty())
	{
		if (o.fra != -1 || !o.trodd) return false;
	}
	else
	{
		const auto* kilde = Finn(h,o.fra);
		if (!kilde || !kilde->trodd || o.alvor < kilde->alvor || o.alvor > kilde->alvor+1) return false;
	}
	h.hort.push_back(o);
	return true;
}

bool Start(Historie& h, int vitne, int alvor)
{
	return h.hort.empty() && LeggTil(h,{vitne,-1,alvor,true});
}

bool Fortell(Historie& h, Mote m, uint32_t slump)
{
	if (!m.vilDele || m.logner < 0 || int(m.sted) < 0 || m.sted >= Sted::Antall ||
		int(slump%100) >= SJANSE[int(m.sted)]) return false;
	const auto* kilde = Finn(h,m.forteller);
	if (!kilde) return false;
	const int alvor = std::min(MAKS_ALVOR,kilde->alvor + int(m.overdriver));
	return LeggTil(h,{m.lytter,m.forteller,alvor,m.logner < MISTRO});
}

void Skriv(std::ostream& o, const Historie& h)
{
	o << UTGAVE << ' ' << h.hort.size();
	for (const auto& r : h.hort) o << ' ' << r.person << ' ' << r.fra << ' ' << r.alvor << ' ' << int(r.trodd);
	o << '\n';
}

bool Les(std::istream& i, Historie& h)
{
	int v, n;
	if (!(i >> v >> n) || v != UTGAVE || n < 0 || n > MAKS_FOLK) return false;
	Historie ny;
	for (int j = 0; j < n; ++j)
	{
		Ord r;
		int trodd;
		if (!(i >> r.person >> r.fra >> r.alvor >> trodd) || trodd < 0 || trodd > 1) return false;
		r.trodd = trodd != 0;
		if (!LeggTil(ny,r)) return false;
	}
	h = std::move(ny);
	return true;
}
}
