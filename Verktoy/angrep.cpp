// C++20 sammen med Herjing.cpp. Samme frø per oppsett, antall som argument (standard 40).
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <utility>
using namespace gard::herjing;

static Slag Bygd(int fro, int vakter, int styrke, bool mur, bool varsel)
{
	auto s = NyttSlag(48,40,fro); std::mt19937 r(fro);
	for (int i = 0; i < 4; ++i) s.hus.push_back({100+i,12+i*7,15,4,4});
	Lager mat{200,22,26,4,3}; mat.gods[0] = 200; s.lager.push_back(mat);
	if (mur)
	{
		for (int x = 7; x <= 40; ++x) { Mur(s,x,9,x == 24); Mur(s,x,32,false); }
		for (int y = 10; y < 32; ++y) { Mur(s,7,y,false); Mur(s,40,y,false); }
	}
	for (int i = 0; i < 8; ++i)
	{
		Kar k; k.id = 50+i; k.x = 20+i; k.y = 0; k.angriper = true;
		k.styrke = 100; k.mot = 70; k.grusom = int(r()%61); s.folk.push_back(k);
	}
	for (int i = 0; i < 12; ++i)
	{
		Kar k; k.id = i+1; k.x = 12+2*i; k.y = 22; k.hjem = 100+i%4;
		k.rolle = i < vakter ? Rolle::Vakt : Rolle::Voksen;
		k.styrke = i < vakter ? styrke : 80; k.mot = 10+int(r()%85); s.folk.push_back(k);
	}
	s.minst = 2; Start(s,varsel); return s;
}

int main(int argc, char** argv)
{
	const int N = argc > 1 ? std::atoi(argv[1]) : 40;
	if (N < 1 || N > 10000) return 2;
	constexpr int GRENSE = 10*LENGST;
	int stopp = 0;
	std::puts("vakter styrke mur varsel ferdig bygd angriper doedeB saaredeB doedeA saaredeA fanger brent mat snitt p95 maks fro");
	for (int v : {2,8}) for (int s : {80,140}) for (int m : {0,1}) for (int a : {0,1})
	{
		int vant = 0, db = 0, sb = 0, da = 0, sa = 0, fanger = 0, brent = 0, mat = 0, tid = 0;
		std::vector<std::pair<int,int>> lengder;
		for (int fro = 1; fro <= N; ++fro)
		{
			auto b = Bygd(fro,v,s,m,a);
			for (int i = 0; i < GRENSE && !b.ferdig; ++i) Tikk(b);
			if (!b.ferdig)
			{
				std::fprintf(stderr,"Ikke ferdig etter %d tikk, oppsett %d %d %d %d frø %d\n",GRENSE,v,s,m,a,fro);
				++stopp; continue;
			}
			auto u = Resultat(b); vant += u.vant; db += int(u.doedeB.size()); sb += int(u.saaredeB.size());
			da += int(u.doedeA.size()); sa += int(u.saaredeA.size()); fanger += int(u.fanger.size());
			brent += int(u.brent.size()); mat += u.stjaalet[0]; tid += b.tikk; lengder.emplace_back(b.tikk,fro);
		}
		std::sort(lengder.begin(),lengder.end());
		const int n = int(lengder.size()); if (!n) continue;
		auto [maks,fro] = lengder.back();
		std::printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %.1f %d %d %d\n",
			v,s,m,a,n,n-vant,vant,db,sb,da,sa,fanger,brent,mat,double(tid)/n,lengder[(95*n-1)/100].first,maks,fro);
	}
	return stopp ? 1 : 0;
}
