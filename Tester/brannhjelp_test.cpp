#include "../Source/Gardsspill/Kjerne/Brannhjelp.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::brannhjelp;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Brann Last(const Brann& b)
{
	std::stringstream f;
	Skriv(f,b);
	Brann kopi;
	KREV(Les(f,kopi) && kopi == b);
	return kopi;
}

int main()
{
	Brann b = Last({});
	KREV(!Slukk(b) && !Tenn(b,-1) && !Tenn(b,0,-2));
	KREV(Tenn(b,0) && !Hent(b,1,GRENSE,true,0));
	KREV(!Tenn(b,0,1) && Berg(b,0,Skatt::Ku) && !Berg(b,0,Skatt::Brev));
	KREV(!Berg(b,1,Skatt::Ku) && !Berg(b,1,Skatt::Antall));
	KREV(Berg(b,1,Skatt::Brev) && Berg(b,2,Skatt::Redskap));
	KREV(Last(b).reddet == std::array<int,3>{0,1,2});
	for (int mot : {MIN_MOT,GRENSE})
	{
		int ute = 0;
		for (unsigned fro = 0; fro < GRENSE; ++fro)
		{
			Brann hus;
			KREV(Tenn(hus,7,0) && !Berg(hus,0,Skatt::Ku));
			KREV(!Hent(hus,0,mot,true,fro) && !Hent(hus,1,mot,false,fro));
			KREV(!Hent(hus,1,MIN_MOT-1,true,fro) && !Hent(hus,1,GRENSE+1,true,fro));
			KREV(Berg(hus,3,Skatt::Brev) && !Hent(hus,3,mot,true,fro));
			auto kopi = Last(hus);
			KREV(Hent(hus,1,mot,true,fro) && Hent(kopi,1,mot,true,fro) && hus == kopi);
			KREV(!Hent(hus,2,mot,true,fro) && !Berg(hus,1,Skatt::Ku));
			KREV(Slukk(hus) && !Slukk(hus) && !Berg(hus,2,Skatt::Ku));
			ute += Last(hus).ute;
		}
		KREV(ute == GRUNN+mot/2);
	}
	KREV(!Husly(b,1,3,3,true,true) && Slukk(b));
	KREV(!Husly(b,0,3,3,true,true) && !Husly(b,1,2,3,true,true));
	KREV(!Husly(b,1,3,3,false,true) && !Husly(b,1,3,3,true,false));
	Morgen(b,true); KREV(!b.samliv);
	KREV(Husly(b,1,3,3,true,true) && !Husly(b,2,3,3,true,true));
	for (int j = 0; j < 2*MAKS_SAMLIV; ++j) Morgen(b,true);
	KREV(Last(b).samliv == MAKS_SAMLIV);
	for (int j = 0; j <= 2*MAKS_SAMLIV; ++j) Morgen(b,false);
	KREV(Last(b).samliv == -MAKS_SAMLIV);
	for (auto tekst : {"2 0 1 2 0 -1 -1 -1 0 -1 0","1 0 1 1 0 -1 -1 -1 0 -1 0","1 0 1 -1 1 -1 -1 -1 0 -1 0",
		"1 0 -1 2 0 -1 -1 -1 0 -1 0","1 0 1 2 0 3 3 -1 0 -1 0","1 0 1 2 1 2 -1 -1 0 -1 0",
		"1 0 1 2 0 -1 -1 -1 0 1 0","1 0 1 2 0 -1 -1 -1 1 0 0","1 0 1 2 0 -1 -1 -1 1 -1 1","1 0 1"})
	{
		std::istringstream f(tekst);
		auto kopi = b;
		KREV(!Les(f,kopi) && kopi == b);
	}
	std::cout << "OK, 200 redningsforsøk, tre valg og husly\n";
}
