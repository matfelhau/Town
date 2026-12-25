#include "Styrelyd.h"

#include <algorithm>

namespace klang
{
using namespace gard::styre;
static constexpr float OPPROR = 0.9f, BYTTE = 0.8f, LEDER = 0.75f, STEMT = 0.7f, PROTEST = 0.6f;

std::vector<Lytter::Hendelse> Styrelyd(const Tilstand& a, const Tilstand& b)
{
	std::vector<Lytter::Hendelse> ut; if (b.dag <= a.dag) return ut;
	const bool alene = a.form == Form::Hovding || a.form == Form::Krone, oppror = alene && b.uro == b.dag, bytte = b.form != a.form;
	const bool valg = (b.form == Form::Raad || b.form == Form::Ordforer) && b.valgdag == b.dag + PERIODE; // den settes bare når noen velges
	const bool ny = std::any_of(b.ledere.begin(), b.ledere.end(), [&](int id) { return !std::count(a.ledere.begin(), a.ledere.end(), id); });
	if (oppror) ut.push_back({Effekt::Oppror, OPPROR});
	if (bytte) ut.push_back({Effekt::Styreform, BYTTE});
	else if (valg || b.avvist == b.dag) ut.push_back({Effekt::Stemt, STEMT});
	if (ny) ut.push_back({Effekt::Leder, LEDER});
	// de som døde eller dro, teller ikke, så det er bare flere på torget som høres
	int foer = 0, naa = 0; for (const auto& [id, h] : b.folk) { naa += h.trinn >= Motstand::Protest; if (const auto i = a.folk.find(id); i != a.folk.end()) foer += i->second.trinn >= Motstand::Protest; }
	if (ut.empty() && naa > foer) ut.push_back({Effekt::Protest, PROTEST});
	return ut;
}
bool Lovstemt(const gard::lov::Lovbok& a, const gard::lov::Lovbok& b) { return !std::equal(std::begin(a.stemt), std::end(a.stemt), std::begin(b.stemt)); }
bool HarLyd(Hendelse::Slag s) { using H = Hendelse; return s == H::NyLeder || s == H::Gjenvalgt || s == H::Avsatt || s == H::Byttet || s == H::Avvist || s == H::Protest || s == H::Oppror || s == H::OpprorSlatt; }
}
