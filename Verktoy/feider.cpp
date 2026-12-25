// C++20 med Familie.cpp, Feide.cpp, Hevn.cpp og Person.cpp. Kjør med antall frø.
#include "../Source/Gardsspill/Kjerne/Feide.h"
#include "../Source/Gardsspill/Kjerne/Hevn.h"
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <set>

using namespace gard;
constexpr int AAR = 10, DAGER = AAR * person::AAR;
using Par = std::pair<int,int>;
struct Tall
{
	int nag = 0, hat = 0, fare = 0, kamp = 0, drap = 0, varslet = 0, frist = 0;
	int slutt = 0, varte = 0, aktive = 0, hevn = 0, uten = 0, tidlig = 0, aapne = 0, alder = 0;
};
struct Innbygger { int id, lag; person::Person p; };
static void Spill(int folk, bool hard, unsigned fro, std::array<Tall,AAR>& aar)
{
	std::mt19937 r(fro); std::vector<Innbygger> by; int neste = 0, mord = 0;
	hevn::Hevner h; feide::Feider f;
	std::map<Par,int> fra;
	std::map<Par,std::array<int,3>> tegn;
	for (int dag = 1; dag <= DAGER; ++dag)
	{
		auto& t = aar[(dag-1)/person::AAR];
		while (int(by.size()) < folk)
		{
			const auto& v = familie::Voksne()[r()%familie::Voksne().size()];
			++neste; by.push_back({neste,int(r()%std::max(2,folk/4)),person::FraFigur(v.figur,v.navn+std::to_string(neste))});
		}
		std::vector<hevn::En> alle; std::vector<feide::En> e;
		for (auto& x : by)
		{
			person::NyDag(x.p,dag);
			hevn::En a; a.id = x.id; a.hvem = &x.p; a.navn = "N"+std::to_string(a.id); alle.push_back(a);
		}
		// Et tidligere familiemedlem drept av en fremmed. Aldri tell dette som lokalt mord.
		if (dag == 1)
		{
			alle.front().foreldre.push_back(0);
			hevn::EtterSlag(h,alle,{{0,"A",false,false,{1,1},"B"}},1,dag);
		}
		hevn::NyMorgen(h,alle,dag);
		const bool vinter = (dag-1)%person::AAR >= 3*person::AAR/4;
		for (int i = 0; i < folk; ++i)
		{
			auto& x = by[i]; feide::En a; a.id = x.id; a.navn = alle[i].navn; a.hvem = &x.p;
			a.sulten = hard && vinter && x.id%2; a.mett = !a.sulten; a.fryser = hard && vinter;
			person::Tilstand s; s.dag = dag; s.mett = a.sulten ? 0 : 7000; s.vinter = vinter; s.kald = a.fryser; s.seng = !hard;
			auto g = person::Grunner(x.p,s); auto hev = hevn::Humor(h,x.id);
			if (hev.poeng) { g.push_back(hev); ++t.hevn; }
			for (const auto& grunn : feide::Humor(f,x.id,dag)) g.push_back(grunn);
			a.humor = person::Humor(g);
			for (auto& y : by) if (y.id != a.id && x.lag == y.lag) a.naer.push_back(y.id);
			e.push_back(a);
		}
		for (int i = 0; i < folk; ++i)
		{
			auto& a = e[i]; if (a.naer.empty()) continue;
			const int id = a.naer[r()%a.naer.size()];
			auto& b = *std::find_if(e.begin(),e.end(),[&](auto& x){return x.id == id;});
			if (!person::Forsones(*a.hvem,a.id,a.navn,*b.hvem,b.id,b.navn,dag,r()))
				person::Prat(*a.hvem,a.id,a.navn,a.humor,*b.hvem,b.id,b.navn,b.humor,dag,r());
		}
		const auto m = feide::NyMorgen(f,e,dag,{false,0,vinter ? feide::Sno::Ligger : feide::Sno::Ingen},r());
		using H = feide::Hendelse;
		for (const auto& v : m.hendelser)
		{
			t.nag += v.slag == H::Nag; t.hat += v.slag == H::Hat; t.fare += v.slag == H::Fare; t.kamp += v.slag == H::Slagsmaal;
			if (v.slag == H::Nag || v.slag == H::Hat || v.slag == H::Fare) tegn[{v.a,v.b}][v.slag-H::Nag] = dag;
			if (v.slag == H::Rolig) tegn.erase({v.a,v.b});
		}
		if (m.dod >= 0)
		{
			++t.drap; ++mord;
			for (auto& sak : f.saker) if (sak.offer == m.dod)
			{
				auto [n,b,c] = tegn[{sak.skyldig,m.dod}];
				if (n && b && c) { ++t.varslet; t.tidlig += dag-c < feide::FARE_VENT; t.frist += dag-c; }
			}
		}
		for (int id : {m.dod,m.forvist}) if (id >= 0)
		{
			hevn::Borte(h,id);
			for (auto& x : by) if (x.id != id)
			{
				const auto navn = "N"+std::to_string(id);
				if (id == m.dod) person::Dode(x.p,id,navn,person::Baand::Ingen,person::Dodsfall::Drap,dag);
				else person::Dro(x.p,id,navn,person::Baand::Ingen,dag);
			}
			std::erase_if(by,[&](auto& x){return x.id == id;});
		}
		std::set<Par> naa;
		for (auto& x : by) for (auto& [id,k] : x.p.kjente)
			if (k.nivaa <= person::Forhold::Uvenn && id != m.dod && id != m.forvist &&
				std::any_of(by.begin(),by.end(),[&](auto& y){return y.id == id;})) naa.emplace(x.id,id);
		for (auto p : naa) fra.try_emplace(p,dag);
		std::erase_if(fra,[&](const auto& x){
			if (naa.contains(x.first)) return false;
			++t.slutt; t.varte += dag-x.second; return true;
		});
		t.aktive += int(fra.size());
		if (dag%(2*person::AAR) == 0) for (auto& x : by) x.lag = int(r()%std::max(2,folk/4));
	}
	aar.back().uten += !mord;
	for (auto& x : fra) { ++aar.back().aapne; aar.back().alder += DAGER+1-x.second; }
}

int main(int argc, char** argv)
{
	const int n = argc > 1 ? std::atoi(argv[1]) : 30;
	if (n < 1 || n > 1000) return 1;
	std::puts("folk hard aar nag hat fare slagsmaal drap varslet frist slutt dager aktive hevndager utenDrapTiAar tidlig aapne alder");
	for (int folk : {10,30,100}) for (bool hard : {false,true})
	{
		std::array<Tall,AAR> aar{};
		for (int i = 1; i <= n; ++i) Spill(folk,hard,i,aar);
		int nr = 0;
		for (auto t : aar) std::printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",folk,int(hard),++nr,t.nag,t.hat,t.fare,t.kamp,t.drap,t.varslet,t.frist,t.slutt,t.varte,t.aktive,t.hevn,t.uten,t.tidlig,t.aapne,t.alder);
	}
}
