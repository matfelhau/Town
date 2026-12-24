#include "../Source/Gardsspill/Kjerne/Tidevann.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::tidevann;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Grenser()
{
	KREV(!Lavvann(LAVT-1) && Lavvann(LAVT));
	KREV(Lavvann(PERIODE-1) && !Lavvann(PERIODE));
	Strand s, kopi;
	std::stringstream tom; Skriv(tom,s); KREV(Les(tom,kopi) && kopi == s);
	EtterStorm(s,1,PLASSER-1);
	KREV(Sank(s,0) == Funn::Planke && Sank(s,1) == Funn::Planke);
	const auto full = s;
	for (int i : {-1,PLASSER}) KREV(Sank(s,i) == Funn::Tom && s == full);
	KREV(Sank(s,PLASSER-1) == Funn::Planke);
	s.plass[0] = Funn::Ukjent;
	std::stringstream fil; Skriv(fil,s); KREV(Les(fil,kopi) && kopi == s);
	KREV(Sank(kopi,0) == Funn::Ukjent);
	for (int n : {-1,int(Funn::Ukjent)+1})
	{
		std::stringstream feil; feil << 1 << ' ' << 1 << ' ' << n;
		for (int j = 1; j < PLASSER; ++j) feil << " 0";
		const auto foer = s;
		KREV(!Les(feil,s) && s == foer);
	}
}

int main()
{
	Grenser();
	int lav = 0, flo = 0, ventet = 0;
	Strand tom;
	for (int t = 0; t < gard::DOGN; ++t)
	{
		if (Lavvann(t) != Lavvann(t+1)) Lavvann(t) ? ++flo : ++lav;
		KREV(TilFots(Sted::Strand,t) && !TilFots(Sted::Skjaer,t));
		KREV(TilFots(Sted::Fjaere,t) == Lavvann(t));
		KREV(KanSeile(false,t) && KanSeile(true,t) != Lavvann(t));
		ventet = KanSeile(true,t) ? 0 : ventet+1;
		KREV(ventet <= PERIODE-LAVT && Sank(tom,t%PLASSER) == Funn::Tom);
	}
	KREV(lav == 2 && flo == 2 && KanSeile(true,gard::DOGN));
	EtterStorm(tom,0,17); KREV(tom == Strand{});
	for (unsigned fro = 0; fro < 256; ++fro)
	{
		Strand a, b;
		EtterStorm(a,1,fro); EtterStorm(b,1,fro);
		KREV(a == b && a.plass[0] != Funn::Tom);
		const auto funn = a.plass[0];
		KREV(Sank(a,0) == funn && Sank(a,0) == Funn::Tom);
		std::stringstream s; Skriv(s,a); KREV(Les(s,b) && a == b);
		EtterStorm(b,1,77); KREV(a == b);
		const auto forrige = a;
		EtterStorm(a,2,~fro); EtterStorm(b,2,~fro);
		KREV(a == b && a.plass[0] != Funn::Tom);
		for (int i = 0; i < PLASSER; ++i)
		{
			if (forrige.plass[i] != Funn::Tom) KREV(a.plass[i] == forrige.plass[i]);
			KREV(Sank(a,i) == Sank(b,i) && Sank(b,i) == Funn::Tom);
		}
		EtterStorm(b,1,fro); KREV(a == b);
	}
	for (auto tekst : {"2 1 0 0 0 0 0 0 0 0","1 -1 0 0 0 0 0 0 0 0","1 1 4 0 0 0 0 0 0 0","1 1 0"})
	{
		std::istringstream s(tekst); KREV(!Les(s,tom) && tom == Strand{});
	}
	std::cout << "OK 256 frø\n";
}
