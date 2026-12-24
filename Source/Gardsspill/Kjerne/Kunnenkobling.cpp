#include "Kunnenkobling.h"
#include "Bygd.h"
#include "Katalog.h"
#include <istream>
#include <ostream>
#include <set>

namespace gard::kunnenkobling
{
std::vector<Valg> Tikk(Tilstand& t, const Bygd& g)
{
	// Rydd én gang om dagen. De som er på reise, beholder det de har lært.
	if (g.tikk % DOGN == 0)
	{
		std::set<int> her;
		for (const Folk& f : g.folk) her.insert(f.id);
		for (const auto& ferd : g.ferder) for (const Folk& f : ferd.folk) her.insert(f.id);
		std::erase_if(t.folk, [&](const auto& par) { return !her.count(par.first); });
	}
	std::vector<Valg> nye;
	for (const Folk& f : g.folk)
	{
		auto i = t.folk.find(f.id);
		for (int j = 1; j < person::FAG; ++j)
		{
			const int n = f.person.ferdighet[j]; if (n < kunnen::GRENSER[0]) continue;
			if (i == t.folk.end()) i = t.folk.try_emplace(f.id).first;
			for (int k = 0; k < kunnen::VALG && n >= kunnen::GRENSER[k]; ++k)
			{
				if (i->second.valgt[j][k] != kunnen::Slag::Ingen) continue;
				// Fast lodd per person, fag og trinn. Rekkefølgen på folk påvirker ingen valg.
				const uint32_t fro = katalog::Bland(g.Hjemsted().fro, uint32_t(f.id));
				const uint32_t lodd = katalog::Bland(katalog::Bland(fro, uint32_t(j)), uint32_t(k));
				const auto slag = kunnen::Velg(i->second, person::Fag(j), f.person, lodd, true);
				if (slag == kunnen::Slag::Ingen) break;
				nye.push_back({f.id, person::Fag(j), kunnen::GRENSER[k], slag});
			}
		}
	}
	return nye;
}

void Skriv(std::ostream& ut, const Tilstand& t)
{
	ut << t.folk.size() << ' ';
	for (const auto& [id, k] : t.folk) { ut << id << ' '; kunnen::Skriv(ut, k); }
}
bool Les(std::istream& inn, Tilstand& t)
{
	Tilstand ny; int n;
	if (!(inn >> n) || n < 0) return false;
	while (n--)
	{
		int id; kunnen::Kunnen k;
		if (!(inn >> id) || id <= 0 || !kunnen::Les(inn, k) || !ny.folk.emplace(id, k).second) return false;
	}
	t = std::move(ny); return true;
}
}
