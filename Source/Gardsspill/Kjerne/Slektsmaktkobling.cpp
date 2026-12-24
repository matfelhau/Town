#include "Slektsmaktkobling.h"
#include "Slektsbok.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::slektsmakt
{
constexpr int MAKS_JOBBER = 1000000; // øvre grense i Slektsmakt
Paabegynt Foer(const Bygd& b)
{
	Paabegynt ut;
	for (const Folk& f : b.folk)
		if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt && f.plan.jobb != Jobb::Bygg) ut.emplace(f.id, f.plan);
	return ut;
}

void Etter(Kobling& k, const Bygd& b, const Paabegynt& foer)
{
	// Som i Statistikk: en avsluttet arbeidsplan uten rest. Bygg har felles arbeid og ingen sikker utfører.
	for (const Folk& f : b.folk)
	{
		if (f.plan.gjor == Gjor::Arbeid && f.plan.begynt) continue;
		const auto i = foer.find(f.id); if (i == foer.end()) continue;
		const Plan& p = i->second; const auto t = b.ting.find(p.maal);
		const bool ferdig = p.jobb == Jobb::Sank ? f.kurv == 0 : p.maal < 0 ? f.kast == 0 : t == b.ting.end() || t->second.arbeid == 0;
		if (ferdig && k.jobber[f.id] < MAKS_JOBBER) ++k.jobber[f.id];
	}
}

Slekter Tell(const Kobling& k, const Bygd& b, const slekt::Bok& bok)
{
	Slekter ut; std::map<int, std::map<int, int>> beboere;
	for (const Folk* f : slekt::Bosatte(b))
	{
		const int id = bok.Stamfar(f->id); if (id < 0) continue;
		Slekt& s = ut[id]; ++s.folk;
		if (const auto i = k.jobber.find(f->id); i != k.jobber.end()) s.arbeid = std::min(MAKS_JOBBER, s.arbeid + i->second);
		if (const int hus = b.Hjem(*f); hus >= 0) ++beboere[hus][id];
	}
	// Bygda har hjem, ikke skjøter. Huset går til flest beboere, lavest slektsnummer ved likhet.
	for (const auto& [hus, bor] : beboere)
	{
		int flest = 0, eier = -1;
		for (const auto& [id, antall] : bor) if (antall > flest) { flest = antall; eier = id; }
		++ut.at(eier).hus;
	}
	return ut;
}

void Skriv(std::ostream& ut, const Kobling& k)
{
	ut << 1 << ' ' << k.jobber.size() << ' ';
	for (const auto& [id, n] : k.jobber) ut << id << ' ' << n << ' ';
}
bool Les(std::istream& inn, Kobling& k)
{
	int v, n; Kobling ny;
	if (!(inn >> v >> n) || v != 1 || n < 0 || n > 1000000) return false;
	while (n--)
	{
		int id, antall;
		if (!(inn >> id >> antall) || id < 0 || antall < 1 || antall > MAKS_JOBBER || !ny.jobber.emplace(id, antall).second) return false;
	}
	k = std::move(ny); return true;
}
}
