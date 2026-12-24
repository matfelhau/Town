#include "Legebok.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <tuple>

namespace gard::legebok
{
static_assert(std::size(PLAGE) == PLAGER && std::size(URT) == URTER && std::size(TREFF) == int(Rolle::Antall));

Svar Natt(Bok& bok, std::vector<Hjelper>& vakt, const Besok& b, uint32_t slump)
{
	Svar s; const int p = int(b.plage);
	if (b.pasient < 0 || p < 0 || p >= PLAGER) return s;
	Hjelper* valgt = nullptr;
	const auto foran = [p](const Hjelper& h) { return std::tuple{h.rolle, OEVET - h.kan.trinn[p], h.id}; };
	for (Hjelper& h : vakt)
	{
		if (h.id < 0 || h.id == b.pasient || h.syk || !h.vil || int(h.rolle) < 0 || h.rolle >= Rolle::Antall || h.kan.trinn[p] < 0 || h.kan.trinn[p] > OEVET) continue;
		if (!valgt || foran(h) < foran(*valgt)) valgt = &h;
	}
	if (!valgt) return s;
	s.hjelper = valgt->id;
	Side& side = bok.sider[p]; int& trinn = valgt->kan.trinn[p];
	s.leste = b.harBok && side.antall > 0;
	const int treffer = TREFF[int(valgt->rolle)] + trinn * PER_TRINN + (s.leste ? MED_NOTAT : 0);
	const Urt riktig = PLAGE[p].hjelper;
	if (trinn == OEVET || int(slump % PROSENT) < treffer)
	{
		if (b.lager[int(riktig)] <= 0) return s; // kjenner urten og erstatter den ikke med en annen
		s.urt = riktig; s.hjalp = true;
	}
	else
	{
		std::array<Urt, URTER> andre{}; int antall = 0;
		for (int u = 0; u < URTER; ++u) if (Urt(u) != riktig && b.lager[u] > 0) andre[antall++] = Urt(u);
		if (!antall) return s;
		s.urt = andre[(slump / PROSENT) % antall]; s.ekstraTimer = EKSTRA_TIMER;
	}
	s.brukt = 1;
	trinn = std::min(OEVET, trinn + (s.leste ? MED_BOK : UTEN_BOK));
	if (s.hjalp && b.harBok)
	{
		side = {std::min(MAKS_NOTATER, side.antall + 1), valgt->id, b.pasient}; s.skrev = true;
	}
	return s;
}

void Skriv(std::ostream& o, const Bok& bok)
{
	o << VERSJON << ' '; for (const Side& s : bok.sider) o << s.antall << ' ' << s.skrev << ' ' << s.pasient << ' ';
}
bool Les(std::istream& i, Bok& bok)
{
	int v; Bok n; if (!(i >> v) || v != VERSJON) return false;
	for (Side& s : n.sider)
	{
		if (!(i >> s.antall >> s.skrev >> s.pasient) || s.antall < 0 || s.antall > MAKS_NOTATER) return false;
		if (s.antall ? s.skrev < 0 || s.pasient < 0 || s.skrev == s.pasient : s.skrev != INGEN || s.pasient != INGEN) return false;
	}
	bok = n; return true;
}
void Skriv(std::ostream& o, const Erfaring& e)
{
	o << VERSJON << ' '; for (int t : e.trinn) o << t << ' ';
}
bool Les(std::istream& i, Erfaring& e)
{
	int v; Erfaring n; if (!(i >> v) || v != VERSJON) return false;
	for (int& t : n.trinn) if (!(i >> t) || t < 0 || t > OEVET) return false;
	e = n; return true;
}
}
