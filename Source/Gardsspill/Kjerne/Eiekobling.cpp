#include "Eiekobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::eiekobling
{
constexpr int VERSJON = 1;
static bool Forelder(const Familie& f, int id) { return id >= 0 && (id == f.mor || id == f.far); }
static eie::Slekt Arvinger(int id, const Familie& f, const std::map<int,Familie>& naa)
{
	eie::Slekt s; s.person = id; s.partner = {f.partner}; s.foreldre = {f.mor, f.far};
	for (const auto& [n,a] : naa)
	{
		if (Forelder(a,id)) s.barn.push_back(n);
		if (Forelder(a,f.mor) || Forelder(a,f.far)) s.sosken.push_back(n);
	}
	return s;
}

Endring Folg(Bok& bok, const Bygd& g)
{
	Endring e;
	const auto& hus = g.Alle(Slag::Hus);
	const std::set<int> finnes(hus.begin(),hus.end());
	std::erase_if(bok.hus, [&](const auto& p) { return !finnes.contains(p.first); });
	std::map<int,Familie> naa; std::set<int> her;
	const auto tell = [&](const Folk& f) { naa[f.id] = {f.partner,f.mor,f.far}; her.insert(f.id); };
	for (const auto& f : g.folk) tell(f);
	for (const auto& ferd : g.ferder) for (const auto& f : ferd.folk) tell(f);
	for (const auto& [id,f] : bok.folk) if (!her.contains(id))
	{
		bool dod = false;
		for (const auto* l : {&g.graver,&g.savnede}) for (const auto& grav : *l) if (grav.hvem.id == id) dod = true;
		if (dod) ++e.dode; else ++e.dro;
		const auto s = Arvinger(id,f,naa);
		for (auto& [nr,h] : bok.hus) if (eie::EierAv(h,id))
		{
			if (dod) eie::Dod(h,s,her,g.Dag()); else eie::Dro(h,s,her,g.Dag());
			if (h.eiere.empty()) ++e.bleFelles;
		}
	}
	bok.folk = std::move(naa);
	// Første husstand overtar. Endret soveplass alene tar aldri fra en arving huset.
	std::map<int,std::vector<int>> bor;
	for (const auto& f : g.folk) if (const int id = g.Hjem(f); id >= 0) bor[id].push_back(f.id);
	for (int id : hus)
	{
		auto [i,ny] = bok.hus.try_emplace(id,eie::Hus{id,{},g.Dag()});
		if (ny) ++e.nye;
		auto& h = i->second;
		if (h.eiere.empty() && bor.contains(id)) eie::Flytt(h,bor.at(id),g.Dag());
		if (h.eiere.empty()) ++e.felles;
	}
	return e;
}

void Skriv(std::ostream& ut, const Bok& bok)
{
	ut << VERSJON << ' ' << bok.folk.size() << ' ';
	for (const auto& [id,f] : bok.folk) ut << id << ' ' << f.partner << ' ' << f.mor << ' ' << f.far << ' ';
	ut << bok.hus.size() << ' ';
	for (const auto& [id,h] : bok.hus) eie::Skriv(ut,h);
}
bool Les(std::istream& inn, Bok& bok)
{
	int v,n; Bok ny;
	if (!(inn >> v >> n) || v != VERSJON || n < 0) return false;
	for (int j = 0; j < n; ++j)
	{
		int id; Familie f;
		if (!(inn >> id >> f.partner >> f.mor >> f.far) || id < 0) return false;
		for (int slekt : {f.partner,f.mor,f.far}) if (slekt < -1 || slekt == id) return false;
		if (!ny.folk.emplace(id,f).second) return false;
	}
	if (!(inn >> n) || n < 0) return false;
	for (int j = 0; j < n; ++j)
	{
		eie::Hus h; if (!eie::Les(inn,h)) return false;
		for (int id : h.eiere) if (!ny.folk.contains(id)) return false;
		if (!ny.hus.emplace(h.id,h).second) return false;
	}
	bok = std::move(ny); return true;
}
}
