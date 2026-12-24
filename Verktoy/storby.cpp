// clang++ -std=c++20 -O2 Verktoy/storby.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/storby
// /tmp/storby [første frø] [antall frø] [døgn] [mål lagring 0/1]. Én linje per frø og døgn.
#include "../Tester/storbygd.h"
#include <bitset>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace gard;
namespace
{
constexpr int FOLK = 200, AAR = 4*AARSDAGER;
using Slekt = std::bitset<FOLK>;
static void Spill(unsigned fro, int dager, bool maal)
{
	Bygd g = storbygd::Verden(144,102,144,102,FOLK);
	if (g.folk.size()!=FOLK || g.Sengene()<1) throw std::runtime_error("ikke nok folk eller senger");
	std::mt19937 r(fro); std::map<int,Slekt> aner;
	int i=0;
	for (auto& f : g.folk)
	{
		f.alder = familie::VOKSEN_ALDER + int(r()%(4*AAR));
		aner[f.id].set(i++);
	}
	int fodt=0, kom=0, sult=0, frost=0, stopp=0, lengst=0;
	const auto start=std::chrono::steady_clock::now();
	for (int d=0; d<=dager; ++d)
	{
		const auto mat = g.laget[KAAL]+g.laget[FISK]+g.laget[BAER], ved=g.laget[VED];
		if (d) for (int t=0; t<DOGN; ++t)
		{
			g.Tikk();
			for (const auto& h : g.hendelser)
			{
				fodt += h.slag==Hendelse::Fodt; kom += h.slag==Hendelse::Kom;
				sult += h.slag==Hendelse::Sulten; frost += h.slag==Hendelse::Kaldt;
			}
			g.hendelser.clear();
		}
		Slekt igjen; std::map<int,int> alder; int topp=0,barn=0,ledig=0,par=0,eldst=0;
		std::map<Jobb,int> jobb;
		for (const auto& f : g.folk)
		{
			if (!aner.count(f.id)) aner[f.id]=aner[f.mor]|aner[f.far];
			igjen |= aner[f.id]; barn+=f.barn; par+=f.partner>f.id;
			topp=std::max(topp,++alder[f.alder/AAR]); eldst=std::max(eldst,f.alder);
			if (!f.barn) { ++jobb[f.jobb]; ledig+=f.jobb==Jobb::Ingen; }
		}
		const auto matNy=g.laget[KAAL]+g.laget[FISK]+g.laget[BAER]-mat, vedNy=g.laget[VED]-ved;
		stopp=d && !matNy && !vedNy ? stopp+1 : 0; lengst=std::max(lengst,stopp);
		const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
		std::cout<<fro<<' '<<d<<' '<<g.folk.size()<<' '<<barn<<' '<<par<<' '<<igjen.count()<<' '<<topp<<' '<<eldst<<' '<<ledig
			<<' '<<jobb[Jobb::Dyrk]<<' '<<jobb[Jobb::Fiske]<<' '<<jobb[Jobb::Hogg]<<' '<<g.Mat()<<' '<<g.Antall(VED)
			<<' '<<matNy<<' '<<vedNy<<' '<<lengst<<' '<<fodt<<' '<<kom<<' '<<g.graver.size()<<' '<<g.savnede.size()
			<<' '<<g.dratt.size()<<' '<<g.minnebok.hendt.size()<<' '<<sult<<' '<<frost<<' '<<g.Sengene()<<' '<<g.Lagre().size()<<' '<<ms;
		if (maal)
		{
			Bygd kopi=g;
			const auto hel=kopi.Lagre().size();
			size_t forhold=0;
			for (auto& f : kopi.folk)
			{
				forhold+=f.kjent.size()+f.naer.size()+f.pratet.size()+f.unna.size();
				f.kjent.clear(); f.naer.clear(); f.pratet.clear(); f.unna.clear();
			}
			const auto uten=kopi.Lagre().size();
			size_t kjente=0;
			for (auto& f : kopi.folk) { kjente+=f.person.kjente.size(); f.person.kjente.clear(); }
			std::cout<<' '<<forhold<<' '<<static_cast<long long>(hel)-static_cast<long long>(uten)<<' '<<kjente<<' '<<static_cast<long long>(uten)-static_cast<long long>(kopi.Lagre().size());
		}
		std::cout<<std::endl;
	}
}
}
int main(int argc, char** argv)
{
	const int fra=argc>1?std::atoi(argv[1]):1, ant=argc>2?std::atoi(argv[2]):5, dager=argc>3?std::atoi(argv[3]):100*AAR;
	if (fra<1 || fra>1000000 || ant<1 || ant>1000 || dager<1 || dager>100*AAR) return 2;
	const bool maal=argc>4 && std::atoi(argv[4])==1;
	std::cout<<"fro dag folk barn par slekter kull eldst ledig dyrk fiske hogg mat ved matNy vedNy lengst fodt kom graver savnet dratt minner sult frost senger byte ms"<<(maal?" forhold forholdByte kjente kjenteByte":"")<<std::endl;
	for (int i=0; i<ant; ++i) Spill(unsigned(fra+i),dager,maal);
}
