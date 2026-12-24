#include "Lederstil.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::lederstil
{
constexpr int UTGAVE = 1, HJALP = 2, PEKTE = 1, POENG_PER_HUMOR = 2;
constexpr struct { int arbeid, humor; const char* sagt; } STILER[] = {
	{ 98,  5, "They listen to us"},
	{110, -4, "Always in a hurry"},
	{ 92, -8, "They want it all"}
};
static_assert(sizeof(STILER) / sizeof(STILER[0]) == int(Stil::Antall));

static bool Gyldig(const Tilstand& t)
{
	if (!t.dag) return t == Tilstand{};
	return t.dag > 0 && t.leder >= 0 && t.stil >= Stil::Snill && t.stil < Stil::Antall &&
		t.respekt >= 0 && t.respekt <= MAKS_RESPEKT && t.respekt <= 1LL * t.dag * HJALP;
}

bool Kveld(Tilstand& t, int dag, int leder, Stil stil, bool bidro)
{
	if (dag <= t.dag || leder < 0 || stil < Stil::Snill || stil >= Stil::Antall || !Gyldig(t)) return false;
	const int foer = t.leder == leder ? t.respekt : 0; // etterfølgeren må vinne sin egen respekt
	t = {dag, leder, std::clamp(foer + (bidro ? HJALP : -PEKTE), 0, MAKS_RESPEKT), stil};
	return true;
}

Utslag Virkning(const Tilstand& t)
{
	if (!t.dag || !Gyldig(t)) return {};
	const auto& s = STILER[int(t.stil)];
	return {s.arbeid + t.respekt, s.humor + t.respekt / POENG_PER_HUMOR, t.respekt, s.sagt};
}

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << UTGAVE << ' ' << t.dag << ' ' << t.leder << ' ' << t.respekt << ' ' << int(t.stil) << '\n';
}

bool Les(std::istream& i, Tilstand& t)
{
	Tilstand ny; int versjon, stil;
	if (!(i >> versjon >> ny.dag >> ny.leder >> ny.respekt >> stil) || versjon != UTGAVE) return false;
	ny.stil = Stil(stil);
	if (!Gyldig(ny)) return false;
	t = ny; return true;
}
}
