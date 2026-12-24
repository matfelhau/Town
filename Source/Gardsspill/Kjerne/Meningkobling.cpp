#include "Meningkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::meningkobling
{
void Morgen(Tilstand& t, const Bygd& g)
{
	if (t.dag == g.Dag()) return;
	Tilstand ny; ny.dag = g.Dag(); ny.graver = int(g.graver.size());
	mening::Forhold a; a.matdager = g.Mat() / std::max(1, g.MatPerDag());
	// Bare offentlig kjente dødsfall siden sist. Ikke gi gamle lagringer sorg for alle tidligere år.
	if (t.dag) a.naboerDode = std::max(0, ny.graver - t.graver);
	const bool nok = g.Sengene() >= int(g.folk.size());
	const bool mett = std::any_of(g.folk.begin(), g.folk.end(), [](const Folk& f) { return !f.barn && f.sult >= tall::SULT_SPISER; });
	const auto& baal = g.Alle(Slag::Baal);
	for (const Folk& f : g.folk) if (!f.barn)
	{
		const int hjem = g.Hjem(f); a.bosted = hjem >= 0;
		a.seng = a.bosted || nok; a.varme = !f.kald(); a.venner = person::Venner(f.person);
		// Tegn på ulik fordeling: en voksen sulter helt mens en annen ennå ikke trenger mat.
		a.rettferdig = f.sult > 0 || !mett;
		// Fra familiens hus, ellers bålet, til arbeidsordren. Ruter langs aksene uten omveier.
		const auto fra = g.ting.find(a.bosted ? hjem : baal.empty() ? -1 : baal.back());
		a.arbeidsvei = f.jobb == Jobb::Ingen || fra == g.ting.end() ? 0 : std::abs(f.ox - fra->second.x) + std::abs(f.oy - fra->second.y);
		auto& m = ny.folk[f.id]; const auto i = t.folk.find(f.id);
		if (i != t.folk.end() && t.dag == ny.dag - 1) m = i->second;
		mening::Morgen(m, a);
	}
	t = std::move(ny);
}

void Skriv(std::ostream& ut, const Tilstand& t)
{
	ut << t.dag << ' ' << t.graver << ' ' << t.folk.size() << '\n';
	for (const auto& [id, m] : t.folk) { ut << id << ' '; mening::Skriv(ut, m); }
}
bool Les(std::istream& inn, Tilstand& t, int dag)
{
	Tilstand ny; int n;
	if (!(inn >> ny.dag >> ny.graver >> n) || ny.dag != dag || dag < 1 || ny.graver < 0 || n < 0) return false;
	while (n--)
	{
		int id; mening::Tilstand m;
		if (!(inn >> id) || id <= 0 || !mening::Les(inn, m) || !ny.folk.emplace(id, m).second) return false;
	}
	t = std::move(ny); return true;
}
}
