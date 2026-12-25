#include "Bytrinn.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::bytrinn
{
constexpr int UTGAVE = 1, FARE = 2; // truet under en halvdel av folketallet
constexpr Trinn SISTE = Trinn(int(Trinn::Antall)-1);
static constexpr struct { const char* navn; Krav krav; } TRINN[] = {
	{"Camp",    {  0,  0, 0}},
	{"Village", { 12,  3, 3}},
	{"Town",    { 40, 10, 4}},
	{"City",    {100, 25, 5}}
};
static_assert(sizeof(TRINN) / sizeof(TRINN[0]) == int(Trinn::Antall));
static constexpr struct { int By::*felt; const char* en; const char* flere; } MANGLER[] = {
	{&By::folk, " more person", " more people"},
	{&By::senger, " more bed", " more beds"},
	{&By::hus, " more house", " more houses"},
	{&By::matdager, " more day of food", " more days of food"}
};

const char* Navn(Trinn t) { return TRINN[int(t)].navn; }

By Neste(Trinn t, By b)
{
	if (t >= SISTE) return {};
	const Krav& k = TRINN[int(t)+1].krav;
	const auto rest = [](int krav, int har) { return krav - std::clamp(har, 0, krav); };
	return {rest(k.folk, b.folk), rest(k.folk, b.senger), rest(k.hus, b.hus), rest(k.matdager, b.matdager)};
}

std::string Mangler(By behov)
{
	std::string s;
	for (const auto& m : MANGLER) if (const int n = behov.*m.felt; n > 0)
	{
		if (!s.empty()) s += ", ";
		s += std::to_string(n) + (n == 1 ? m.en : m.flere);
	}
	return s;
}

bool Morgen(Tilstand& s, By b, int dag)
{
	if (dag <= s.dag) return false;
	if (dag - s.dag != 1) s.dager = 0;
	s.dag = dag;
	if (s.trinn >= SISTE || Neste(s.trinn, b) != By{}) { s.dager = 0; return false; }
	if (++s.dager < DAGER) return false;
	s.trinn = Trinn(int(s.trinn)+1); s.dager = 0; return true;
}

bool Truet(Trinn t, By b) { return 1LL * std::max(0, b.folk) * FARE < TRINN[int(t)].krav.folk; }

void Skriv(std::ostream& o, const Tilstand& s) { o << UTGAVE << ' ' << int(s.trinn) << ' ' << s.dager << ' ' << s.dag << ' '; }

bool Les(std::istream& i, Tilstand& s)
{
	int utgave = 0, trinn = 0; Tilstand t;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> trinn >> t.dager >> t.dag)) return false;
	if (trinn < 0 || trinn >= int(Trinn::Antall) || t.dager < 0 || t.dager >= DAGER || t.dag < t.dager) return false;
	t.trinn = Trinn(trinn);
	if (t.trinn == SISTE && t.dager) return false;
	if (t.dag - t.dager < trinn * DAGER) return false;
	s = t; return true;
}
}
