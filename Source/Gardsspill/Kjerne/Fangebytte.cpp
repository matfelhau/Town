#include "Fangebytte.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::fangebytte
{
bool Fanget(Register& r, Hvem hvem, uint32_t hos, uint32_t slump)
{
	if (hvem.nr < 0 || hvem.fro == hos || r.size() >= MAKS) return false;
	int vare = int(slump % SLAG);
	return r.emplace(hvem, Sak{hos, Sted::Fanget, vare, KRAV[vare].antall}).second;
}

bool Forhandle(Sak& s, uint32_t slump)
{
	if (s.sted != Sted::Fanget || s.svart || s.krav < 2) return false;
	s.svart = true;
	if (slump % PROSENT >= GODTAR) return false;
	s.krav -= std::max(1, s.krav / AVSLAG);
	return true;
}

void Nekt(Sak& s) { if (s.sted == Sted::Fanget) s.krav = 0; }

static void Flytt(Sak& s, Sted til)
{
	s.sted = til; s.krav = s.dager = 0;
}

bool VilBli(Sak& s, int dagerBorte, int trives)
{
	if (s.sted != Sted::Fanget || dagerBorte < LANG_TID || trives < krigsfolk::TRIVES) return false;
	Flytt(s, Sted::BleIgjen);
	return true;
}

Betaling Betal(Sak& s, int vare, int paaLager)
{
	if (s.sted != Sted::Fanget || s.krav <= 0 || vare != s.vare || paaLager < s.krav) return {};
	Betaling betalt{vare, s.krav};
	Flytt(s, Sted::Hjemme);
	return betalt;
}

bool Bytt(Register& r, Hvem a, Hvem b, bool vaktA, bool vaktB)
{
	auto x = r.find(a), y = r.find(b);
	if (!vaktA || !vaktB || x == r.end() || y == r.end() || a.fro == b.fro) return false;
	Sak& p = x->second; Sak& q = y->second;
	if (p.hos != b.fro || q.hos != a.fro || p.sted != Sted::Fanget || q.sted != Sted::Fanget) return false;
	Flytt(p, Sted::Hjemme); Flytt(q, Sted::Hjemme);
	return true;
}

bool Flukt(Sak& s, uint32_t slump)
{
	if (s.sted != Sted::Fanget) return false;
	Flytt(s, Sted::Underveis);
	s.dager = MIN_REISE + int(slump % (MAKS_REISE - MIN_REISE + 1));
	return true;
}

Ankomst Morgen(Sak& s)
{
	if (s.sted != Sted::Underveis || --s.dager > 0) return {};
	Flytt(s, Sted::Hjemme);
	return {true, true, true};
}

void Skriv(std::ostream& o, const Register& r)
{
	o << VERSJON << ' ' << r.size() << ' ';
	for (const auto& [h, s] : r)
		o << h.fro << ' ' << h.nr << ' ' << s.hos << ' ' << int(s.sted) << ' ' << s.vare << ' '
			<< s.krav << ' ' << s.dager << ' ' << int(s.svart) << ' ';
}

bool Les(std::istream& i, Register& r)
{
	int v, n;
	if (!(i >> v) || v != VERSJON || !(i >> n) || n < 0 || n > MAKS) return false;
	Register lest;
	while (n--)
	{
		Hvem h; Sak s; int sted, svart;
		if (!(i >> h.fro >> h.nr >> s.hos >> sted >> s.vare >> s.krav >> s.dager >> svart)) return false;
		if (h.nr < 0 || h.fro == s.hos || sted < 0 || sted > int(Sted::BleIgjen)) return false;
		s.sted = Sted(sted); s.svart = svart > 0;
		s.vare = std::clamp(s.vare, 0, SLAG - 1);
		s.krav = s.sted == Sted::Fanget ? std::clamp(s.krav, 0, KRAV[s.vare].antall) : 0;
		s.dager = s.sted == Sted::Underveis ? std::clamp(s.dager, 1, MAKS_REISE) : 0;
		if (!lest.emplace(h, s).second) return false;
	}
	r.swap(lest);
	return true;
}
}
