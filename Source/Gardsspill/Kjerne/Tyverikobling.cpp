#include "Tyverikobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::tyverikobling
{
constexpr int VERSJON = 1, MAKS = 100000, FELLES = 0;
std::vector<Rad> Morgen(Maaling& m, const Bygd& g)
{
	const int dag = g.Dag();
	if (dag <= m.dag) return {};
	// Én kopi av felleslageret. To som tar samme morgen kan ikke få den samme siste fisken.
	tyveri::Lager lager{FELLES};
	for (int v = 0; v < VARER; ++v) lager.varer[v] = g.Antall(Vare(v));
	std::map<int,const Folk*> voksne;
	for (const Folk& f : g.folk) if (!f.barn) voksne.emplace(f.id,&f);
	Maaling ny; ny.dag = dag; std::vector<Rad> ut;
	for (const auto& [id,f] : voksne)
	{
		// Sult er lav metthet nok til å søke mat. Bygda fører ingen personlig gjeld.
		const auto i = g.meninger.find(id);
		const bool urett = i != g.meninger.end() && i->second.bidrag[int(mening::Sak::Rett)] < 0;
		const tyveri::Liv liv{f->sult < tall::SULT_SPISER,false,urett};
		auto& t = ny.folk[id]; if (m.folk.contains(id)) t = m.folk.at(id);
		tyveri::Lager egen{id};
		ut.push_back({id,liv,tyveri::Morgen(t,dag,liv,lager,egen,false)});
	}
	m = std::move(ny); return ut;
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.folk.size() << ' ';
	for (const auto& [id,t] : m.folk) { o << id << ' '; tyveri::Skriv(o,t); }
}

bool Les(std::istream& i, Maaling& m)
{
	int v, n; Maaling ny;
	if (!(i >> v >> ny.dag >> n) || v != VERSJON || ny.dag < 0 || n < 0 || n > MAKS || (!ny.dag && n)) return false;
	for (int j = 0; j < n; ++j)
	{
		int id; tyveri::Tilstand t;
		if (!(i >> id) || id <= FELLES || !tyveri::Les(i,t) || t.dag != ny.dag || !ny.folk.emplace(id,t).second) return false;
		if (t.tatt.antall && (t.tatt.fra != FELLES || t.tatt.til != id || t.tatt.sett)) return false;
	}
	m = std::move(ny); return true;
}
}
