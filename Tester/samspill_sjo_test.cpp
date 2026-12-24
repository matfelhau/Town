#include "../Source/Gardsspill/Kjerne/Baatbygg.h"
#include "../Source/Gardsspill/Kjerne/Baatlag.h"
#include "../Source/Gardsspill/Kjerne/Garn.h"
#include "../Source/Gardsspill/Kjerne/Tidevann.h"
#include "../Source/Gardsspill/Kjerne/Fyrtaarn.h"
#include "../Source/Gardsspill/Kjerne/Handelsbaat.h"
#include "../Source/Gardsspill/Kjerne/Tall.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)
int main()
{
	constexpr int AAR = 4*tall::AARSDAGER;
	baatbygg::Verft v;
	seilas::Flaate fl;
	baatlag::Brygge b;
	garn::Bank bank{100,true};
	fyrtaarn::Fyr fyr;
	handelsbaat::Baat handel;
	handelsbaat::Last her{}, der{};
	her[nabo::Mat] = 100;
	her[nabo::Ved] = 50;
	der[nabo::Ved] = 60;
	KREV(baatbygg::Start(v,1));
	auto brukt = baatbygg::Bygg(v,her[nabo::Ved],10000);
	her[nabo::Ved] -= brukt.ved;
	int nr = baatbygg::Sjosett(v,fl,1);
	KREV(nr >= 0);
	int ved = brukt.ved, garnmat = 0, sel = 0, fangst = 0, lott = 0, spist = 0, hjemme = 0, bytter = 0;
	int natt = 0, grunn = 0, uten = 0;
	for (int t = NATT; t < DOGN; ++t) natt += tidevann::KanSeile(true,t);
	for (int dag = 1; dag <= AAR; ++dag)
	{
		for (const auto& [tur,u] : fl.turer) spist += std::min(u.mat,int(u.folk.size())*seilas::PORSJON);
		for (auto& h : fl.Morgen(dag,seilas::Vaer::Stille,dag*17,{}))
		{
			KREV(h.baat);
			++hjemme;
			auto del = baatlag::Del(h);
			int sum = del.lager;
			for (auto [id,n] : del.lott) { sum += n; lott += n; }
			KREV(sum == h.tur.fisk);
			fangst += sum;
			her[nabo::Mat] += del.lager + h.tur.mat;
		}
		baatbygg::Morgen(v,fl);
		baatlag::Morgen(b,fl,{});
		if (fl.turer.empty() && dag+fl.Tar(seilas::Maal::Fiske,0,0,100,0) <= AAR)
		{
			KREV(!tidevann::KanSeile(true,tidevann::LAVT) && tidevann::KanSeile(true,0));
			auto lag = baatlag::Velg(b,fl,{{1,90},{2,80}},2).lag;
			int mat = fl.Trengs(2,fl.Tar(seilas::Maal::Fiske,0,0,100,0));
			KREV(her[nabo::Mat] >= mat && fl.LaUt(nr,seilas::Maal::Fiske,0,0,100,0,lag,mat,mat,dag,seilas::Vaer::Stille) >= 0);
			her[nabo::Mat] -= mat;
		}
		// Eget garn fra land. Seilas regner fisk fra båten selv.
		KREV(garn::Sett(bank,1,false,false));
		auto tatt = garn::Fang(bank,dag*103);
		int fisk = garn::Trekk(bank);
		KREV(fisk+tatt.tattAvSel == tatt.fanget && !garn::Trekk(bank));
		garnmat += fisk; sel += tatt.tattAvSel;
		her[nabo::Mat] += fisk;
		if (bank.revet) KREV(garn::Bot(bank));
		auto reise = handelsbaat::Morgen(handel,true,3,{nabo::Ved,2,nabo::Mat,1},der,0);
		for (int i = 0; i < nabo::GODS; ++i) der[i] += reise.hjem[i];
		if (handelsbaat::Bytt(handel,her,1).antall) ++bytter;
		int brent = fyrtaarn::Vakt(fyr,dag,4,her[nabo::Ved]);
		ved += brent; her[nabo::Ved] -= brent;
		KREV(fyrtaarn::Lyser(fyr,dag,true));
		for (unsigned kast = 0; kast < 100; ++kast)
		{
			grunn += fyrtaarn::Innseiling(fyr,dag,true,true,40,kast) == fyrtaarn::Utfall::Grunn;
			uten += fyrtaarn::Innseiling({},dag,true,true,40,kast) == fyrtaarn::Utfall::Grunn;
		}
		int mat = her[nabo::Mat]+der[nabo::Mat]+handel.last[nabo::Mat]+lott;
		for (const auto& [tur,u] : fl.turer) mat += u.mat;
		KREV(mat == 100+garnmat+fangst-spist && bank.fisk+garnmat+sel == 100);
		KREV(her[nabo::Ved]+der[nabo::Ved]+handel.last[nabo::Ved]+ved == 110);
	}
	KREV(hjemme && bytter && fl.turer.empty() && grunn < uten);
	std::cout << AAR << " dager, turer " << hjemme << ", fangst " << fangst << ", lott " << lott
		<< ", spist " << spist << ", garn " << garnmat << ", sel " << sel << ", bytter " << bytter
		<< ", natt " << natt << ", grunn " << grunn << " mot " << uten << '\n';
}
