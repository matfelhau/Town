#include "Nekter.h"
#include <istream>
#include <ostream>

namespace gard::nekter
{
using H = krigsfolk::Hendelse;
constexpr int VERSJON = 1, MAKS_FOLK = 100000;

std::vector<H> Kall(Innkalling& siste, krigsfolk::Krigsfolk& k, std::vector<krigsfolk::En>& alle,
	const hevn::Hevner& h, const std::vector<int>& hvem, int by, bool hjemme, int dag, std::vector<int>& blir,
	const std::function<int(int)>& raad)
{
	if (dag <= 0 || by < 0) { blir.clear(); return {}; }
	// Behold rekkefølgen på oppropet, men ingen får to valg. En ukjent har null i utgangspunktet.
	std::set<int> kalt; std::vector<int> enGang;
	for (int id : hvem) if (kalt.insert(id).second) enGang.push_back(id);
	std::map<std::pair<int,int>, int> foer;
	for (const auto& e : alle) if (e.voksen) for (const auto& [id, b] : e.hvem->kjente)
		if (kalt.contains(id)) foer[{e.id,id}] = b.tall;

	// Bare Kalt trekker et svar og endrer vennskapene. En som alt har nådd bunnen, taper ikke mer tillit.
	auto nytt = krigsfolk::Kalt(k,alle,h,enGang,by,hjemme,dag,blir,raad);
	siste = {dag,by,hjemme,{}};
	for (const H& v : nytt)
	{
		if (v.slag == H::Nekter) siste.svar.try_emplace(v.a);
		if (v.slag == H::Skjuler) siste.svar.at(v.b).skjultAv = v.a;
	}
	for (auto& [id,s] : siste.svar) for (const auto& e : alle) if (e.voksen)
	{
		const auto i = e.hvem->kjente.find(id);
		if (i != e.hvem->kjente.end() && i->second.tall < foer[{e.id,id}]) s.mistetTillit.insert(e.id);
	}
	return nytt;
}

void Skriv(std::ostream& o, const Innkalling& t)
{
	o << VERSJON << ' ' << t.dag << ' ' << t.by << ' ' << int(t.hjemme) << ' ' << t.svar.size() << '\n';
	for (const auto& [id,s] : t.svar)
	{
		o << id << ' ' << s.skjultAv << ' ' << s.mistetTillit.size();
		for (int nr : s.mistetTillit) o << ' ' << nr;
		o << '\n';
	}
}

bool Les(std::istream& i, Innkalling& siste)
{
	Innkalling ny; int v, hjemme, n;
	if (!(i >> v >> ny.dag >> ny.by >> hjemme >> n) || v != VERSJON || ny.dag < 0 || hjemme < 0 || hjemme > 1 || n < 0 || n > MAKS_FOLK) return false;
	if (ny.dag == 0 ? ny.by != -1 || hjemme || n : ny.by < 0) return false;
	ny.hjemme = hjemme != 0;
	for (int a = 0; a < n; ++a)
	{
		int id, m; Svar s;
		if (!(i >> id >> s.skjultAv >> m) || id < 0 || s.skjultAv < -1 || m < 0 || m > MAKS_FOLK) return false;
		for (int b = 0; b < m; ++b)
		{
			int nr; if (!(i >> nr) || nr < 0 || nr == s.skjultAv || !s.mistetTillit.insert(nr).second) return false;
		}
		if (!ny.svar.emplace(id,std::move(s)).second) return false;
	}
	// En som selv nektet, verken skjuler eller klandrer andre ved samme opprop.
	for (const auto& [id,s] : ny.svar)
	{
		if (ny.svar.contains(s.skjultAv)) return false;
		for (int nr : s.mistetTillit) if (ny.svar.contains(nr)) return false;
	}
	siste = std::move(ny); return true;
}
}
