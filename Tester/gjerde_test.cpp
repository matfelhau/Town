#include "../Source/Gardsspill/Kjerne/Gjerde.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::gjerde;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Grenser()
{
	Naboer n;
	KREV(Flytt(n,1) && Flytt(n,1) && Flytt(n,-1));
	const int foer = n.krangel;
	KREV(Flytt(n,-1) && n.skritt == 0 && n.krangel == foer);
	for (int i = 0; i < GRENSE; ++i) PassHus(n);
	KREV(n.grunn == Grunn::Ingen && n.krangel == 0 && n.vennskap == GRENSE);
	KREV(Laan(n,0));
	Naboer lest;
	std::stringstream s; Skriv(s,n); KREV(Les(s,lest) && lest == n);
	for (int i = 0; i < GRENSE; ++i) KREV(Flytt(n,1) && Flytt(n,-1));
	KREV(n.krangel == GRENSE);
	std::stringstream full; Skriv(full,n); KREV(Les(full,lest) && lest == n);
}

int main()
{
	Grenser();
	for (int a = 0; a < 2; ++a)
	for (int b = 0; b < 2; ++b)
	for (int retning : {-1,1})
	{
		Naboer n, kopi;
		if (a) KREV(Laan(n,0) && !Laan(n,0));
		if (b) KREV(Laan(n,1) && !Laan(n,1));
		for (int j = 0; j < MAKS_SKRITT; ++j) KREV(Flytt(n,retning));
		KREV(!Flytt(n,retning) && n.grunn == Grunn::Grense);
		Morgen(n);
		std::stringstream s; Skriv(s,n); KREV(Les(s,kopi) && kopi == n);
		for (int dag = 2; dag <= GRENSE+FRIST; ++dag)
		{
			int foer = n.krangel;
			Morgen(n); Morgen(kopi); KREV(n == kopi);
			KREV(Hos(n,0) == a && Hos(n,1) == 1-b);
			if (dag == FRIST && a+b) KREV(n.grunn == Grunn::Stige && n.krangel > foer);
			else KREV(foer ? n.krangel < foer : n.krangel == 0);
		}
		KREV(!n.krangel && n.grunn == Grunn::Ingen);
		KREV(Lever(n,0) == bool(a) && Lever(n,1) == bool(b));
		KREV(!Lever(n,0) && !Lever(n,1) && Hos(n,0) == 0 && Hos(n,1) == 1);
		KREV(n.vennskap == 0 && Flytt(n,-retning) && !n.krangel);
	}
	Naboer n;
	KREV(!Laan(n,-1) && !Lever(n,2) && !Flytt(n,0));
	KREV(Laan(n,1) && Lever(n,1) && n.vennskap == TAKK);
	KREV(Flytt(n,1)); PassHus(n); KREV(n.krangel < STRID && n.vennskap == 2*TAKK);
	for (auto tekst : {"2 0 0 0 0 0 0","1 -1 0 0 0 0 0","1 0 0 0 1 0 0","1 0 0 0 0 0 2","1 0"})
	{
		const auto foer = n;
		std::istringstream s(tekst); KREV(!Les(s,n) && n == foer);
	}
	std::cout << "OK 8 naboforløp\n";
}
