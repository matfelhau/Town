#include "Laerlingkobling.h"
#include <algorithm>
#include <cstdlib>

namespace gard::laerling
{
constexpr int NAER = 5; // samme ruteavstand som når bygda teller tid sammen

static Person Fagperson(const Folk& f, Fag fag) { return {f.id, fag, f.person.ferdighet[int(fag)]}; }
static Fag Yrkefag(const Folk& f) { return f.yrke == Fag::Ingen ? Bygd::Faget(f.jobb) : f.yrke; }

bool Soker(const Folk& f)
{
	return !f.barn && f.alder >= familie::VOKSEN_ALDER && f.alder < familie::ALDER_VOKSEN &&
		Yrkefag(f) > Fag::Ingen && Yrkefag(f) < Fag::Antall;
}

void Morgen(Laeretid& tid, const Bygd& g)
{
	familie::Folkeliste alle;
	for (const auto& f : g.folk)
	{
		alle.push_back({f.id, f.navn, f.figur, f.kvinne, f.gammel, f.barn, f.alder, f.partner, f.mor, f.far});
		if (const auto* a = tid.Hos(f.id))
		{
			auto m = std::find_if(g.folk.begin(), g.folk.end(), [&](const Folk& k) { return k.id == a->mester; });
			if (m == g.folk.end()) tid.Borte(a->mester);
			else if (m->barn) tid.Borte(m->id);
		}
	}
	std::vector<Kandidat> valg;
	for (const auto& f : g.folk)
	{
		if (!Soker(f) || tid.Hos(f.id)) continue;
		const Fag fag = Yrkefag(f);
		valg.clear();
		for (const auto& m : g.folk)
		{
			if (m.barn || m.id == f.id || Fagperson(m, fag).ferdighet < person::MESTER) continue;
			valg.push_back({Fagperson(m, fag), familie::Slekt(alle, f.id, m.id), person::Til(f.person, m.id) >= person::Forhold::Venn});
		}
		tid.Velg(Fagperson(f, fag), true, valg);
	}
}

int Framgang(const Laeretid& tid, const Bygd& g, const Folk& elev, Fag fag, int vanlig)
{
	const auto* a = tid.Hos(elev.id);
	if (!a || a->fag != fag || vanlig <= 0 || elev.plan.gjor != Gjor::Arbeid ||
		!elev.plan.begynt || Bygd::Faget(elev.plan.jobb) != fag) return vanlig;
	for (const auto& m : g.folk)
	{
		if (m.id != a->mester || m.plan.gjor != Gjor::Arbeid || !m.plan.begynt || Bygd::Faget(m.plan.jobb) != fag ||
			std::abs(m.x - elev.x) > NAER || std::abs(m.y - elev.y) > NAER) continue;
		return std::max(vanlig, tid.Ov(Fagperson(elev, fag), Fagperson(m, fag), true, vanlig));
	}
	return vanlig;
}
}
