#include "Gjest.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::gjest
{
constexpr int VERSJON = 1;
static_assert(OVERSER <= BLIR && BLIR <= PROSENT && AVTALT < SISTE && TAKK <= AVTALT);

bool Kom(Besok& b, int vert, int gjest, uint32_t slump)
{
	if (b.vert >= 0 || vert < 0 || gjest < 0 || vert == gjest) return false;
	const int kast = int(slump % PROSENT);
	b = {vert,gjest,0,0,kast < OVERSER ? Plan::OverserHint : kast < BLIR ? Plan::VenterPaaHint : Plan::SomAvtalt};
	return true;
}

Morgen NyDag(Besok& b, int mat, bool husly, Beskjed beskjed, uint32_t slump)
{
	Morgen m;
	if (b.vert < 0) return m;
	++b.netter;
	m.brukt = std::clamp(mat,0,MALTID);
	if (husly && m.brukt == MALTID) ++b.gode;
	const bool tarHint = beskjed == Beskjed::Hint && b.plan != Plan::OverserHint;
	m.drar = beskjed == Beskjed::Reis || tarHint || b.netter >= SISTE || (b.netter >= AVTALT && b.plan == Plan::SomAvtalt);
	if (m.drar)
	{
		m.inviterer = b.gode >= TAKK;
		b = {};
	}
	else
	{
		m.blirLenger = b.netter >= AVTALT;
		m.hjelper = m.brukt == MALTID && slump % PROSENT < HJELPER;
	}
	return m;
}

void Skriv(std::ostream& o, const Besok& b)
{
	o << VERSJON << ' ' << b.vert << ' ' << b.gjest << ' ' << b.netter << ' ' << b.gode << ' ' << int(b.plan) << ' ';
}

bool Les(std::istream& i, Besok& b)
{
	Besok ny; int v, plan;
	if (!(i >> v >> ny.vert >> ny.gjest >> ny.netter >> ny.gode >> plan) || v != VERSJON ||
		plan < 0 || plan > int(Plan::OverserHint)) return false;
	ny.plan = Plan(plan);
	if (ny != Besok{} && (ny.vert < 0 || ny.gjest < 0 || ny.vert == ny.gjest || ny.netter < 0 || ny.netter >= SISTE ||
		ny.gode < 0 || ny.gode > ny.netter || (ny.netter >= AVTALT && ny.plan == Plan::SomAvtalt))) return false;
	b = ny; return true;
}
}
