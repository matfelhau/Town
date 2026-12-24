#include "Mesterstykkekobling.h"
#include "Bygd.h"
#include "Katalog.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::mesterstykkekobling
{
void Foer(const Bygd& g, Spor& s)
{
	s.tikk = g.tikk;
	s.arbeid.clear();
	for (const Folk& f : g.folk)
	{
		const auto& p = f.plan;
		if (f.barn || p.gjor != Gjor::Arbeid || p.vare < 0 || p.vare >= VARER || p.antall <= 0) continue;
		auto fag = Bygd::Faget(p.jobb);
		if (fag != person::Fag::Ingen) s.arbeid.push_back({f.id, p.vare, f.antall, g.laget[p.vare], fag});
	}
}

void Etter(const Bygd& g, const Spor& s, Bok& b, uint32_t fro)
{
	if (g.tikk <= b.sist || g.tikk - 1 != s.tikk) return;
	b.sist = g.tikk;
	for (const auto& a : s.arbeid)
	{
		if (g.laget[a.vare] <= a.laget) continue;
		for (const Folk& f : g.folk) if (f.id == a.id && f.vare == a.vare && f.antall > a.bar)
		{
			++b.ferdig;
			const int evne = f.person.ferdighet[int(a.fag)];
			if (evne < person::MESTER) break;
			++b.forsoek;
			// Én trekning per ferdig arbeid, selv om det ga flere varer.
			const auto slump = katalog::Bland(katalog::Bland(fro, uint32_t(g.tikk)), uint32_t(f.id));
			mesterstykke::Lag(b.samling, {f.id, a.fag, evne}, g.Dag(), slump);
			break;
		}
	}
	// En avdød eller utflyttet eier etterlater verket på lageret.
	if (g.tikk % DOGN == 0)
		for (int nr = 1; nr <= int(b.samling.verk.size()); ++nr)
		{
			int eier = mesterstykke::Eier(b.samling, nr);
			if (eier > 0 && std::none_of(g.folk.begin(), g.folk.end(), [eier](const Folk& f) { return f.id == eier; }))
				mesterstykke::Overta(b.samling, nr, eier, mesterstykke::LAGER, g.Dag());
		}
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.sist << ' ' << b.ferdig << ' ' << b.forsoek << ' ';
	mesterstykke::Skriv(o, b.samling);
}
bool Les(std::istream& i, Bok& b)
{
	int v; Bok ny;
	if (!(i >> v >> ny.sist >> ny.ferdig >> ny.forsoek) || v != VERSJON || ny.sist < -1 ||
		ny.forsoek < 0 || ny.ferdig < ny.forsoek || !mesterstykke::Les(i, ny.samling) ||
		ny.forsoek < static_cast<long long>(ny.samling.verk.size())) return false;
	b = std::move(ny);
	return true;
}
}
