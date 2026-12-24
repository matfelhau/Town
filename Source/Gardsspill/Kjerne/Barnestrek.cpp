#include "Barnestrek.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::barnestrek
{
constexpr int VERSJON = 1, PROSENT = 100;
struct Paafunn { Sprell slag; int sjanse, kaker, spor; bool rop; };
constexpr Paafunn TABELL[] = {
	{ Sprell::Kake, 5, 1, 60, false }, // smuler på bakken
	{ Sprell::Ulv, 3, 0, 100, true }
};

Utfall EtterBakst(Barn& b, int kaker, uint32_t slump)
{
	int valg = int(slump % PROSENT);
	for (const auto& p : TABELL)
	{
		valg -= p.sjanse;
		if (valg >= 0) continue;
		if (p.kaker > std::max(0, kaker)) return {};
		bool trodd = p.rop && b.rop < TILLIT;
		if (trodd) ++b.rop;
		b.streker = std::min(OPPFINNSOM, b.streker + 1);
		return { p.slag, p.kaker, int(slump / PROSENT % PROSENT) < p.spor, trodd };
	}
	return {};
}

bool Oppfinnsom(const Barn& b) { return b.streker >= OPPFINNSOM; }

void Skriv(std::ostream& o, const Barn& b)
{
	o << VERSJON << ' ' << b.rop << ' ' << b.streker << '\n';
}

bool Les(std::istream& i, Barn& b)
{
	int v;
	Barn lest;
	if (!(i >> v >> lest.rop >> lest.streker) || v != VERSJON || lest.rop < 0 ||
		lest.rop > TILLIT || lest.streker < lest.rop || lest.streker > OPPFINNSOM) return false;
	b = lest;
	return true;
}
}
