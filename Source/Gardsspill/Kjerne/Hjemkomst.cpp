#include "Hjemkomst.h"
#include <climits>
#include <istream>
#include <ostream>
#include <set>
#include <utility>

namespace gard::hjemkomst
{
constexpr int VERSJON = 1, MAKS_SPOR = 100000;
constexpr int MIN_AAR = 3, MAKS_AAR = 6, VENN = 2, ARBEID = 1;

bool Registrer(Bok& b, const feide::Romling& r, uint32_t slump)
{
	const int aar = MIN_AAR + int(slump % (MAKS_AAR - MIN_AAR + 1));
	const int dager = aar * person::AAR;
	if (r.id < 0 || r.dag < 1 || r.dag > INT_MAX - dager || b.size() >= MAKS_SPOR) return false;
	return b.emplace(r.id, Spor{r.dag, r.dag + dager, r.dag}).second;
}

Svar Morgen(Bok& b, int id, int dag, const std::vector<By>& byer)
{
	auto i = b.find(id);
	if (i == b.end() || dag <= i->second.sist || i->second.gjenkjent) return {};
	auto& s = i->second;
	if (dag < s.tidligst) { s.sist = dag; return {}; }

	// Når en venn kan ta imot, veier det mer enn arbeid alene. Ikke flytt på nytt etter ankomst.
	std::set<int> sett;
	const By* valgt = nullptr; int best = 0;
	for (const auto& by : byer)
	{
		if (by.id < 0 || !sett.insert(by.id).second) return {};
		if (!by.lever) continue;
		if (s.by != INGEN)
		{
			if (by.id == s.by) valgt = &by;
			continue;
		}
		const int poeng = by.venn * VENN + by.arbeid * ARBEID;
		if (poeng > best || (valgt && poeng == best && by.id < valgt->id)) { valgt = &by; best = poeng; }
	}
	s.sist = dag;
	if (!valgt) return {};
	Svar svar;
	if (s.by == INGEN) svar.bosatt = s.by = valgt->id;
	if (valgt->kjentBesok) { s.gjenkjent = true; svar.sett = s.by; }
	return svar;
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.size() << ' ';
	for (const auto& [id, s] : b)
		o << id << ' ' << s.romte << ' ' << s.tidligst << ' ' << s.sist << ' ' << s.by << ' ' << int(s.gjenkjent) << ' ';
}

bool Les(std::istream& i, Bok& b)
{
	Bok ny; int v, n;
	if (!(i >> v >> n) || v != VERSJON || n < 0 || n > MAKS_SPOR) return false;
	while (n--)
	{
		int id; Spor s;
		if (!(i >> id >> s.romte >> s.tidligst >> s.sist >> s.by >> s.gjenkjent) || id < 0 ||
			s.romte < 1 || s.tidligst < s.romte || s.sist < s.romte || s.by < INGEN) return false;
		const int ventet = s.tidligst - s.romte;
		if (ventet < MIN_AAR * person::AAR || ventet > MAKS_AAR * person::AAR || ventet % person::AAR ||
			(s.by == INGEN ? s.gjenkjent : s.sist < s.tidligst) || !ny.emplace(id, s).second) return false;
	}
	b = std::move(ny); return true;
}
}
