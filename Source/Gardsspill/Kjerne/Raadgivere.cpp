#include "Raadgivere.h"
#include <istream>
#include <ostream>

namespace gard::raadgivere
{
static bool Gyldig(const Par& p)
{
	for (auto g : p)
		if (g.person < 0 || g.egenvekt < 0 || g.egenvekt > HEL) return false;
	return p[0].person != p[1].person;
}

static Svar Mening(long long nytte)
{
	return nytte < 0 ? Svar::Nei : nytte > 0 ? Svar::Ja : Svar::Aapen;
}

std::optional<std::array<Raad,2>> Sporr(const Par& p, int bygd, std::array<int,2> egen)
{
	if (!Gyldig(p)) return std::nullopt;
	std::array<Raad,2> ut{};
	for (std::size_t j = 0; j < p.size(); ++j)
	{
		const long long vekt = p[j].egenvekt;
		auto svar = Mening((HEL-vekt)*bygd + vekt*egen[j]);
		ut[j] = {p[j].person,svar,svar != Mening(bygd)};
	}
	return ut;
}

void Skriv(std::ostream& o, const Par& p)
{
	o << UTGAVE;
	for (auto g : p) o << ' ' << g.person << ' ' << g.egenvekt;
	o << '\n';
}

bool Les(std::istream& i, Par& p)
{
	int v;
	Par ny;
	if (!(i >> v) || v != UTGAVE) return false;
	for (auto& g : ny) if (!(i >> g.person >> g.egenvekt)) return false;
	if (!Gyldig(ny)) return false;
	p = ny;
	return true;
}
}
