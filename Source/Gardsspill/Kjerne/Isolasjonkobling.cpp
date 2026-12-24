#include "Isolasjonkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <set>

namespace gard::isolasjon
{
constexpr int UTGAVE = 1, SAMMEN = NATT / 6;
static int Sover(const Bygd& g, const Folk& f)
{
	const auto t = g.ting.find(f.plan.maal);
	return f.plan.gjor == Gjor::Sov && t != g.ting.end() && t->second.slag == Slag::Hus ? t->first : -1;
}

static int Familiehus(const Bygd& g, const Folk& f)
{
	const int hjem = g.Hjem(f);
	return hjem >= 0 ? hjem : Sover(g, f);
}

Valgene Velg(Kobling& k, const Bygd& g, uint32_t slump)
{
	std::map<int, std::vector<Person>> familie;
	std::set<int> syke; Valgene v;
	for (const Folk& f : g.folk)
	{
		const int id = Familiehus(g, f);
		if (id < 0) { v.utenHus += f.syk.tyngde > 0; continue; }
		const auto& t = f.person.trekk;
		familie[id].push_back({t[int(person::Akse::Mot)], t[int(person::Akse::Selskap)], t[int(person::Akse::Ute)]});
		if (f.syk.tyngde > 0) syke.insert(id);
	}
	std::erase_if(k.hus, [&](const auto& h) { return !syke.count(h.first); });
	for (int id : syke)
	{
		auto [i, ny] = k.hus.try_emplace(id);
		if (!ny) continue;
		++v.nye;
		v.stengte += Morgen(i->second, true, familie.at(id), slump ^ (uint32_t(id) * 2654435761u)) == Valg::Stengt;
	}
	return v;
}

Natt Sammenlign(const Kobling& k, const Bygd& g)
{
	Natt n;
	for (const auto& [id, h] : k.hus) n.stengte += h.valg == Valg::Stengt;
	for (const auto& f : g.folk) n.syke += f.syk.tyngde > 0;
	if (!n.syke) return n;
	sykdom::Bygda b; b.dag = g.Dag() + 1; b.vinter = g.Tid(b.dag) == Aarstid::Vinter;
	for (int id : g.Alle(Slag::Legehytte)) if (g.ting.at(id).mengde)
	{
		const auto leger = g.Leger(id);
		if (!leger.empty()) { b.lege = leger.front(); break; }
	}
	std::map<int, int> familie;
	std::vector<sykdom::Syk> kopier(g.folk.size());
	std::vector<sykdom::En> folk;
	// Som Natten og Feberen i Livsgang.cpp. Smittefare leser bare Syk og Dogn.
	for (const auto& f : g.folk)
	{
		familie[f.id] = Familiehus(g, f);
		sykdom::Dogn d; d.hus = Sover(g, f); d.lege = f.stelt;
		d.kald = livslop::Trinn(f.liv, person::Dodsfall::Kulde) > 0;
		d.sulten = livslop::Trinn(f.liv, person::Dodsfall::Sult) > 0;
		d.fare = rasjon::Smitte(g.porsjon, f.barn, b.dag) * behov::Smittefare(f.behov) / 100;
		for (const auto& a : g.folk)
			if (const auto i = f.naer.find(a.id); a.id != f.id && i != f.naer.end() && i->second >= SAMMEN &&
				(d.hus < 0 || d.hus != Sover(g, a))) d.naer.push_back(a.id);
		kopier[folk.size()] = f.syk;
		folk.push_back({f.id, &kopier[folk.size()], nullptr, std::move(d)});
	}
	const auto fare = [&]()
	{
		int sum = 0;
		for (const auto& e : folk) sum += sykdom::Smittefare(e, folk, b);
		return sum;
	};
	n.aapent = fare();
	// Bare kontakter utenfor familien strykes. Behold sengested og legebehandling.
	for (bool alle : {false, true})
	{
		const auto stengt = [&](int hus)
		{
			auto i = k.hus.find(hus);
			return i != k.hus.end() && (alle || i->second.valg == Valg::Stengt);
		};
		for (auto& e : folk)
		{
			const int hus = familie.at(e.id);
			const auto borte = std::erase_if(e.dogn.naer, [&](int id)
			{
				const int annet = familie.at(id);
				return hus != annet && (stengt(hus) || stengt(annet));
			});
			if (!alle && e.syk->tyngde > 0) n.faerreKontakter += int(borte);
		}
		(alle ? n.alle : n.valgt) = fare();
	}
	return n;
}

void Skriv(std::ostream& o, const Kobling& k)
{
	o << UTGAVE << ' ' << k.hus.size() << ' ';
	for (const auto& [id, h] : k.hus) { o << id << ' '; Skriv(o, h); }
}
bool Les(std::istream& i, Kobling& k)
{
	int v = 0, n = 0; Kobling ny;
	if (!(i >> v >> n) || v != UTGAVE || n < 0) return false;
	while (n--)
	{
		int id = 0; Hus h;
		if (!(i >> id) || id < 0 || !Les(i, h) || h.valg == Valg::Frisk || !ny.hus.emplace(id, h).second) return false;
	}
	k = std::move(ny); return true;
}
}
