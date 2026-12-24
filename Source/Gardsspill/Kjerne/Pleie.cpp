#include "Pleie.h"
#include <algorithm>
#include <istream>
#include <map>
#include <ostream>

namespace gard::pleie
{
Runde Morgen(Vakt& v, int dag, int id, int plasser, const std::vector<lege::Pasient>& egne,
	krigsfolk::Krigsfolk& k, std::vector<hevn::En>& folk, const hevn::Hevner& h)
{
	Runde ut;
	if (dag <= v.dag || id < 0 || (v.lege != -1 && v.lege != id) || plasser <= 0) return ut;
	bool tilstede = false;
	for (const auto& e : folk)
	{
		if (e.voksen && !e.hvem) return ut;
		if (e.id == id && e.voksen) tilstede = true;
	}
	if (!tilstede) return ut;
	std::map<int,lege::Pasient> hjemme;
	for (auto p : egne)
		if (p.id >= 0 && p.behov > 0 && p.behov <= lege::FULL)
		{
			auto& a = hjemme[p.id];
			a = {p.id,std::max(a.behov,p.behov),a.barn || p.barn,a.svak || p.svak};
		}
	std::map<hevn::Fremmed,int> ute;
	for (const auto& f : k.fanger)
		if (!f.hjulpet && f.helse > 0 && f.helse < lege::FULL) ute[f.hvem] = lege::FULL-f.helse;

	// Lokale kønumre skiller like nummer i ulike byer. Ved helt likt behov går egne først.
	std::vector<lege::Pasient> koe;
	std::vector<int> her;
	std::vector<hevn::Fremmed> der;
	for (auto [nr,p] : hjemme)
	{
		her.push_back(nr);
		p.id = int(koe.size());
		koe.push_back(p);
	}
	for (auto [hvem,behov] : ute)
	{
		der.push_back(hvem);
		koe.push_back({int(koe.size()),behov,false,false});
	}
	v = {dag,id};
	int igjen = std::min(plasser,lege::PASIENTER);
	for (int nr : lege::Forst(koe,int(koe.size())))
	{
		if (!igjen) break;
		if (nr < int(her.size())) ut.egne.push_back(her[nr]);
		else
		{
			auto svar = krigsfolk::Lege(k,folk,h,der[nr-her.size()],id,dag);
			ut.svar.insert(ut.svar.end(),svar.begin(),svar.end());
			if (svar.empty() || svar.front().slag != krigsfolk::Hendelse::Hjelper) continue;
		}
		--igjen;
	}
	return ut;
}

void Skriv(std::ostream& o, const Vakt& v) { o << UTGAVE << ' ' << v.dag << ' ' << v.lege << '\n'; }
bool Les(std::istream& i, Vakt& v)
{
	int versjon;
	Vakt ny;
	if (!(i >> versjon >> ny.dag >> ny.lege) || versjon != UTGAVE || ny.dag < -1 || ny.lege < -1
		|| (ny.dag == -1) != (ny.lege == -1)) return false;
	v = ny;
	return true;
}
}
