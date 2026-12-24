#include "Gjerdekobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <set>

namespace gard::gjerdekobling
{
constexpr int VERSJON = 1, MAKS_PAR = 1000000;
static int Mellom(const Ting& a, const Ting& b)
{
	return std::max({0, a.x-b.x-b.b, b.x-a.x-a.b}) + std::max({0, a.y-b.y-b.h, b.y-a.y-a.h});
}

void Morgen(Maaling& m, const Bygd& g)
{
	if (g.Dag() <= m.dag) return;
	m.dag = g.Dag();
	std::set<int> bor, bygger, opptatt;
	const auto& hus = g.Alle(Slag::Hus);
	for (int id : hus)
	{
		if (g.Bor(id)) bor.insert(id);
		if (g.Bygges(g.ting.at(id))) bygger.insert(id);
	}
	std::map<Par,Naboskap> iDag;
	for (int a : hus) for (int b : hus) if (a < b)
	{
		const int d = Mellom(g.ting.at(a),g.ting.at(b));
		if (d > NAER) continue;
		++m.pardager;
		const Par p{a,b}; auto& par = iDag[p]; par.avstand = d;
		const auto foer = m.par.find(p);
		if (foer != m.par.end()) par.naboer = foer->second.naboer;
		auto& n = par.naboer;
		// Stigen leveres når byggearbeidet er slutt, før dagens påminnelse.
		const int id[] = {a,b};
		for (int e : {0,1}) if (n.laan[e])
		{
			if (!bygger.contains(id[1-e]) || !bor.contains(a) || !bor.contains(b)) gjerde::Lever(n,e);
			else { opptatt.insert(a); opptatt.insert(b); }
		}
		const auto laan = n.laan;
		const bool rolig = n.krangel <= gjerde::RO;
		gjerde::Morgen(n);
		if (bor.contains(a) && bor.contains(b))
		{
			++m.bebodd;
			for (int e : {0,1}) if (laan[e] > 1 && n.laan[e] == 1) ++m.sent;
			// En utbygging som tar av plassen mellom husene, flytter grensen ett skritt.
			if (foer != m.par.end() && d < foer->second.avstand)
			{
				const int vei = bygger.contains(b) && !bygger.contains(a) ? -1 : 1;
				if (gjerde::Flytt(n,vei) && n.skritt * vei > 0) ++m.grense;
			}
			if (rolig && n.krangel) ++m.krangler;
		}
		else if (bor.contains(a) || bor.contains(b)) gjerde::PassHus(n);
	}
	// Hvert hus deltar i høyst ett lån. Ved flere mulige naboer velges laveste husnummer først.
	for (auto& [p, par] : iDag)
	{
		const auto [a,b] = p;
		if (!bor.contains(a) || !bor.contains(b) || opptatt.contains(a) || opptatt.contains(b) || bygger.contains(a) == bygger.contains(b)) continue;
		if (gjerde::Laan(par.naboer,bygger.contains(a) ? 1 : 0)) { ++m.laan; opptatt.insert(a); opptatt.insert(b); }
	}
	m.par = std::move(iDag);
}

void Skriv(std::ostream& o, const Maaling& m)
{
	o << VERSJON << ' ' << m.dag << ' ' << m.pardager << ' ' << m.bebodd << ' ' << m.laan << ' ' << m.sent << ' ' << m.grense << ' ' << m.krangler << ' ' << m.par.size() << ' ';
	for (const auto& [p, par] : m.par) { o << p.first << ' ' << p.second << ' ' << par.avstand << ' '; gjerde::Skriv(o, par.naboer); }
}
bool Les(std::istream& i, Maaling& m)
{
	Maaling ny; int v, n;
	if (!(i >> v >> ny.dag >> ny.pardager >> ny.bebodd >> ny.laan >> ny.sent >> ny.grense >> ny.krangler >> n) || v != VERSJON ||
		ny.dag < 0 || n < 0 || n > MAKS_PAR || ny.pardager < n || ny.pardager > 1LL * ny.dag * MAKS_PAR ||
		ny.bebodd < 0 || ny.bebodd > ny.pardager || ny.laan < 0 || ny.laan > ny.bebodd || ny.sent < 0 || ny.sent > ny.laan ||
		ny.grense < 0 || ny.grense > ny.bebodd || ny.krangler < 0 || ny.krangler > ny.sent + ny.grense) return false;
	std::set<int> opptatt;
	while (n--)
	{
		int a, b; Naboskap par;
		if (!(i >> a >> b >> par.avstand) || a < 0 || a >= b || par.avstand < 0 || par.avstand > NAER || !gjerde::Les(i,par.naboer)) return false;
		for (int tid : par.naboer.laan) if (tid && (!opptatt.insert(a).second || !opptatt.insert(b).second)) return false;
		if (!ny.par.emplace(Par{a,b},par).second) return false;
	}
	m = std::move(ny); return true;
}
}
