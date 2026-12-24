#include "Baatlag.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::baatlag
{
constexpr int VERSJON = 1, MAKS_LYS = 10000;

void Morgen(Brygge& b, const seilas::Flaate& f, const std::vector<Person>& venteliste)
{
	std::map<int, int> kan;
	for (const auto& p : venteliste) if (p.id >= 0 && p.ledig && !f.Paa(p.id)) kan.emplace(p.id, p.naer);
	// De som alt har tent et lys, blir til båten kommer inn eller går tapt.
	std::erase_if(b.lys, [&](const auto& par) {
		const auto tur = f.turer.find(par.first);
		return tur == f.turer.end() || !tur->second.sent || !kan.erase(par.second);
	});
	// Fordel de nærmeste først, så ingen må vente ved feil båt fordi den dro først.
	for (auto i = kan.begin(); i != kan.end(); )
	{
		const int nr = f.Paa(i->second);
		if (nr && f.turer.at(nr).sent && b.lys.emplace(nr, i->first).second) i = kan.erase(i);
		else ++i;
	}
	for (const auto& [nr, tur] : f.turer) if (tur.sent && !b.lys.contains(nr) && !kan.empty())
	{
		b.lys[nr] = kan.begin()->first; kan.erase(kan.begin());
	}
}

Valg Velg(const Brygge& b, const seilas::Flaate& f, const std::vector<Person>& folk, int plasser)
{
	Valg svar; std::set<int> opptatt;
	for (const auto& [nr, id] : b.lys) opptatt.insert(id);
	for (const auto& p : folk)
	{
		if (p.id < 0 || !p.ledig || !p.vilUt || f.Paa(p.id) || !opptatt.insert(p.id).second) continue;
		if (p.mot < MOT_VED_SJOSYKE && f.Sjosyk(p.id)) svar.bryggefiske.push_back(p.id);
		else svar.lag.push_back({p.id, std::clamp(p.mot, 0, MAKS_MOT)});
	}
	std::sort(svar.lag.begin(), svar.lag.end(), [](const auto& a, const auto& d) {
		return a.mot != d.mot ? a.mot > d.mot : a.id < d.id;
	});
	svar.lag.resize(std::min(svar.lag.size(), size_t(std::clamp(plasser, 0, seilas::MEST))));
	if (svar.lag.size() < size_t(seilas::MINST)) svar.lag.clear();
	return svar;
}

Fangst Del(const seilas::Hjemkomst& hjem)
{
	Fangst svar;
	if (!hjem.baat || hjem.tur.fisk <= 0) return svar;
	for (const auto& d : hjem.tur.folk) if (d.id >= 0 && d.id != hjem.druknet) svar.lott.emplace(d.id, 0);
	svar.lager = hjem.tur.fisk;
	if (svar.lott.empty()) return svar;
	const int lott = svar.lager / DELER / int(svar.lott.size());
	for (auto& [id, n] : svar.lott) { n = lott; svar.lager -= n; }
	svar.suppe = !lott; // dårlig tur, ingen hel fisk til hver. Hele fangsten går til felles suppe.
	return svar;
}

void Skriv(std::ostream& o, const Brygge& b)
{
	o << VERSJON << ' ' << b.lys.size() << ' ';
	for (const auto& [nr, id] : b.lys) o << nr << ' ' << id << ' ';
}
bool Les(std::istream& i, Brygge& b)
{
	int v, n; Brygge ny; std::set<int> venter;
	if (!(i >> v >> n) || v != VERSJON || n < 0 || n > MAKS_LYS) return false;
	while (n--)
	{
		int nr, id;
		if (!(i >> nr >> id) || nr < 1 || id < 0 || !venter.insert(id).second || !ny.lys.emplace(nr, id).second) return false;
	}
	b = std::move(ny); return true;
}
}
