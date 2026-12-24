#include "../Source/Gardsspill/Kjerne/Vertshus.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
using namespace gard::vertshus;

static void Krev(bool ok, const char* hva) { if (!ok) throw std::runtime_error(hva); }
static Utfall Prov(const Vertshus& v) { return Kveld(v.gjester,v.mat,v.plasser,v.slump); }

static void Grenser()
{
	const std::vector<Gjest> alene={{0,true,0},{0,true,0}};
	Krev(Kveld(alene,2,0,1)==Utfall{} && Kveld(alene,2,-1,1)==Utfall{},"stengt vertshus");
	auto u=Kveld(alene,-1,2,1);
	Krev(u.inne.size()==1 && !u.brukt && u.gladere.empty() && u.kjent.empty(),"alene uten mat");
	Krev(u.overnatter==u.inne && u.forteller==0 && !u.historie.empty(),"reisende uten historie");
	u=Kveld({{1,false,20}},2,3,1);
	Krev(u.gladere==u.inne && u.brukt==1 && u.historie.empty() && u.forteller==-1,"lokal gjest");
	u=Kveld({{1,false,20},{2,false,BEST},{3,true,30}},0,3,1);
	Krev(u.kjent.size()==2 && u.gladere.size()==2 && std::count(u.gladere.begin(),u.gladere.end(),2)==0,"samtale og humør");
	for (const char* feil : {"", "2 0 0 0 0", "1 -1 0 0 0", "1 1 -1 0 0", "1 0 0 -1 0", "1 0 0 0 1", "1 0 0 0 1 0 2 0", "1 0 0 0 1 0 0 101"})
	{
		Vertshus v{alene,1,2,1}, gammel=v;
		std::istringstream fil(feil);
		Krev(!Les(fil,v) && v==gammel,"skadet lagring");
	}
}

static void Kvelder(int fro, std::set<std::string>& historier)
{
	std::mt19937 rng(fro);
	Vertshus v;
	for (int kveld=0; kveld<20; ++kveld)
	{
		v.mat=int(rng()%25); v.plasser=int(rng()%35); v.slump=uint32_t(rng());
		v.gjester.clear();
		const int n=int(rng()%40);
		for (int j=0; j<n; ++j) v.gjester.push_back({j,j%3==0,int(rng()%101)});
		if (n) v.gjester.push_back(v.gjester.front());
		std::stringstream fil; Skriv(fil,v);
		Vertshus ny; Krev(Les(fil,ny) && ny==v,"ulik kø etter lasting");
		const Utfall u=Prov(v);
		Krev(Prov(ny)==u && Prov(v)==u,"ulik kveld");
		std::set<int> inne(u.inne.begin(),u.inne.end()), reisende, gladere, prat;
		Krev(inne.size()==u.inne.size() && int(inne.size())==std::min(n,v.plasser),"feil antall gjester");
		Krev(u.brukt==std::min(int(inne.size()),v.mat),"feil antall måltider");
		for (int id : inne)
		{
			Krev(id>=0 && id<n,"ukjent gjest");
			const auto& g=v.gjester[size_t(id)];
			if (g.reisende) reisende.insert(id);
			if (g.humor<BEST && (inne.size()>1 || u.brukt)) gladere.insert(id);
		}
		for (int id : u.gladere) Krev(gladere.erase(id)==1,"feil humør");
		Krev(gladere.empty(),"manglende humør");
		for (const auto& [a,b] : u.kjent)
		{
			Krev(a!=b && inne.count(a) && inne.count(b),"møter seg selv eller en utenfor");
			prat.insert(a); prat.insert(b);
		}
		Krev(inne.size()<2 || prat==inne,"ingen å snakke med");
		Krev(u.overnatter.size()==reisende.size() && std::set<int>(u.overnatter.begin(),u.overnatter.end())==reisende,"feil overnatting");
		if (reisende.empty()) Krev(u.forteller==-1 && u.historie.empty(),"historie uten reisende");
		else { Krev(reisende.count(u.forteller) && !u.historie.empty(),"ingen historie"); historier.insert(u.historie); }
	}
}

int main()
{
	int fro=1;
	try
	{
		Grenser(); std::set<std::string> historier;
		for (; fro<=100; ++fro) Kvelder(fro,historier);
		Krev(historier.size()>=30,"for få historier");
		std::cout << "2000 kvelder og " << historier.size() << " historier prøvd\n";
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
}
