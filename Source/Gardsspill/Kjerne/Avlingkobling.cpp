#include "Avlingkobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>

namespace gard::avlingkobling
{
constexpr int UTGAVE = 1;
void Folg(Forsok& f, const Bygd& g, int kvalitet)
{
	const int tid = int(g.Tid());
	const auto& ruter = g.Alle(Slag::Aaker);
	std::erase_if(f.jord,[&](const auto& par){
		auto i = g.ting.find(par.first);
		return i == g.ting.end() || i->second.slag != Slag::Aaker;
	});
	for (int id : ruter)
	{
		const auto& t = g.ting.at(id);
		auto [i,ny] = f.jord.try_emplace(id);
		auto& j = i->second;
		// Tomme ruter venter på første såing. En plante uten flere høster er tom.
		if (ny) for (int k = 0; k < avling::ANTALL; ++k)
		{
			j.planter[k].slag = k;
			j.planter[k].hoster = avling::SLAG[k].hoster;
		}
		// Vinteren kan tømme en rute uten at noen har arbeidet der.
		const bool jobb = (bool(t.saadd) != j.saadd && (tid != avling::VINTER || j.moden)) ||
			(t.vaat && (!j.vaat || g.tikk % DOGN == 0));
		j.saadd = t.saadd != 0; j.vaat = t.vaat != 0; j.moden = t.mengde >= Bygd::Moden(t);
		for (auto& p : j.planter)
		{
			auto& u = f.sum[p.slag];
			bool vann = false;
			if (jobb)
			{
				if (avling::Moden(p)) u.mat += avling::Host(p,kvalitet);
				else if (avling::Visner(p))
				{
					if (!avling::KanSaa(p.slag,tid)) continue;
					p = avling::Plante{p.slag};
				}
				else if (!p.vann) vann = true;
				else { avling::Voks(p,false,tid,1); continue; }
				u.arbeid += tall::ARBEID_JORD;
			}
			avling::Voks(p,vann,tid,1);
		}
	}
}

void Skriv(std::ostream& ut, const Forsok& f)
{
	ut << UTGAVE << ' ' << avling::ANTALL << ' ' << f.jord.size() << ' ';
	for (auto u : f.sum) ut << u.mat << ' ' << u.arbeid << ' ';
	for (const auto& [id,j] : f.jord)
	{
		ut << id << ' ' << j.saadd << ' ' << j.vaat << ' ' << j.moden << ' ';
		for (auto& p : j.planter) avling::Skriv(ut,p);
	}
}
bool Les(std::istream& inn, Forsok& f)
{
	int v,n,ruter;
	if (!(inn >> v >> n >> ruter) || v != UTGAVE || n != avling::ANTALL || ruter < 0 || ruter > 1000000) return false;
	Forsok ny;
	for (auto& u : ny.sum) if (!(inn >> u.mat >> u.arbeid) || u.mat < 0 || u.arbeid < 0) return false;
	while (ruter--)
	{
		int id; Jord j;
		if (!(inn >> id >> j.saadd >> j.vaat >> j.moden) || id < 0 || ny.jord.contains(id)) return false;
		for (int k = 0; k < n; ++k) if (!avling::Les(inn,j.planter[k]) || j.planter[k].slag != k) return false;
		ny.jord.emplace(id,j);
	}
	f = std::move(ny); return true;
}
}
