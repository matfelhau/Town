#include "../Source/Gardsspill/Kjerne/Bottekjede.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::bottekjede;

static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Brann Last(const Brann& b)
{
	std::stringstream fil; Skriv(fil, b); Brann kopi;
	KREV(Les(fil, kopi) && kopi == b); return kopi;
}

static void Naboer()
{
	const std::vector<Tak> tak{{0,0,0},{1,4,0},{2,8,0},{3,-1,0},{4,0,2},{5,13,0}};
	Brann b = Lyn(tak, 1, 0, 0);
	for (int t = 1; t <= GNISTER; ++t)
	{
		Steg(b, {}, false); KREV(b.hus.at(0).flamme == START + VEKST * t);
		KREV(b.hus.at(1).flamme == (t == GNISTER ? START : 0) && !b.hus.at(2).flamme);
	}
	b = Last(b);
	for (int t = 0; t < BRENNETID + GNISTER; ++t) Steg(b, {}, false);
	KREV(!Brenner(b));
	for (int id = 0; id < 6; ++id) KREV(b.hus.at(id).nede == (id <= 2));
	auto vest = Lyn(tak, -1, 0, 0);
	for (int t = 0; t < GNISTER; ++t) Steg(vest, {}, false);
	KREV(vest.hus.at(3).flamme == START && !vest.hus.at(1).flamme);
}

static int Tid(int folk, int vei, bool regn)
{
	Brann b = Lyn({{0,INT_MIN,INT_MAX}}, 1, 1, 0);
	Kjede k{0, vei, {}}; for (int i = 0; i < folk; ++i) k.folk.push_back(i);
	int t = 0;
	while (Brenner(b))
	{
		KREV(++t <= BRENNETID);
		const auto rekke = Steg(b, {k}, regn);
		KREV(int(rekke.size()) == folk);
		for (int i = 0; i < folk; ++i)
		{
			KREV(rekke[i].id == i && rekke[i].hus == 0 && rekke[i].rute >= 0 && rekke[i].rute <= vei);
			if (i) KREV(rekke[i].rute >= rekke[i-1].rute);
		}
		if (folk >= 2) KREV(rekke.front().rute == 0 && rekke.back().rute == vei);
	}
	KREV(Last(b) == b); return t;
}

static Brann Spill(int folk, int vei, bool regn, bool last)
{
	const std::vector<Tak> tak{{0,0,0},{1,1,0},{2,2,0},{3,3,1},{4,3,-1},{5,5,1},{6,6,0}};
	Brann b = Lyn(tak, (fro & 1) ? 1 : -1, int(fro % 3) - 1, fro);
	std::vector<Kjede> kjeder;
	for (auto h : tak)
	{
		Kjede k{h.id, vei, {}};
		for (int i = 0; i < folk; ++i) k.folk.push_back(h.id * 100 + i);
		kjeder.push_back(k);
	}
	for (int t = 0; Brenner(b); ++t)
	{
		KREV(t < int(tak.size()) * BRENNETID);
		Steg(b, kjeder, regn);
		if (last && t == 1) b = Last(b);
	}
	return b;
}

static void IkkeVerre(const Brann& foer, const Brann& etter)
{
	for (const auto& [id, a] : foer.hus)
	{
		const auto& b = etter.hus.at(id);
		KREV(b.alder <= a.alder && b.verst <= a.verst && (!b.nede || a.nede));
	}
}

int main()
{
	Naboer();
	KREV(Tid(3,6,false) < Tid(2,6,false) && Tid(2,6,false) < Tid(2,12,false));
	KREV(Tid(0,1,true) < Tid(0,1,false));
	auto b = Lyn({{0,0,0}},0,0,0);
	KREV(Steg(b, {{0,5,{1,1,2,-1}}}, false).size() == 2);
	for (const char* feil : {"2 0 0 0", "1 2 0 0", "1 0 0 -1", "1 0 0 1 0 0 0 13 0 13 0", "1 0 0 1 0 0 0 1 12 12 0", "1 0 0 1 0 0"})
	{
		const auto gammel = b; std::istringstream fil(feil); KREV(!Les(fil, b) && b == gammel);
	}
	for (fro = 1; fro <= 100; ++fro)
	{
		const auto vanlig = Spill(0,6,false,false);
		KREV(vanlig == Spill(0,6,false,true) && vanlig == Spill(0,6,false,false));
		for (int vei = 1; vei <= 16; ++vei) for (int n = 0; n <= 6; ++n)
		{
			const auto a = Spill(n,vei,false,false);
			IkkeVerre(a, Spill(n+1,vei,false,false));
			IkkeVerre(a, Spill(n,vei,true,false));
			IkkeVerre(Spill(n,vei+1,false,false), a);
		}
	}
	std::cout << "Bøttekjede: 100 frø og 11200 sammenligninger for hver av hjelpere, regn og avstand OK\n";
}
