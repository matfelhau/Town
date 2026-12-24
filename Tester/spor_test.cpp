#include "../Source/Gardsspill/Kjerne/Spor.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::spor;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Sak Last(const Sak& s)
{
	std::stringstream f;
	Skriv(f,s);
	Sak kopi;
	KREV(Les(f,kopi) && kopi == s);
	return kopi;
}

int main()
{
	Sak s = Last({});
	KREV(!Legg(s,Slag::Antall,1,0) && !Legg(s,Slag::Fot,-1,0) && !Legg(s,Slag::Fot,1,-1));
	KREV(Legg(s,Slag::Fot,0,7) && Legg(s,Slag::Fot,2,7) && !Legg(s,Slag::Fot,0,7));
	KREV(Legg(s,Slag::Borte,0,7) && !Legg(s,Slag::Vasket,2,7) && Legg(s,Slag::Vasket,2,9));
	KREV(Mistanke(s,0) == 0 && !Anklag(s,0));
	auto sen = Last(s);
	Morgen(sen,true);
	KREV(!Let(sen,7) && Undersok(sen,7) && !Anklag(sen,0));
	KREV(Undersok(sen,9) && Mistanke(sen,2) == VEKT[int(Slag::Vasket)]);
	for (int dag = 0; dag <= VARIGHET; ++dag)
	{
		auto vent = s;
		for (int j = 0; j < dag; ++j) { Morgen(vent,false); vent = Last(vent); }
		KREV(Let(vent,7) == (dag < VARIGHET ? 2 : 0));
		KREV(Undersok(vent,9) == (dag < VARIGHET));
	}

	KREV(!Let(s,8) && Let(s,7) == 2 && !Let(s,7) && !Anklag(s,0));
	Morgen(s,true);
	KREV(Undersok(s,7) && !Undersok(s,7) && Mistanke(s,0) == SIKKER);
	KREV(Anklag(s,0) && !FeilPerson(s));
	auto rett = Last(s);
	KREV(Oppklar(rett,0) && !FeilPerson(rett));
	KREV(!Oppklar(s,-1) && Oppklar(s,2) && FeilPerson(s));
	KREV(!Oppklar(s,0) && !Anklag(s,2) && !Legg(s,Slag::Fot,2,8));
	for (int j = 0; j < VARIGHET; ++j) Morgen(s,true);
	KREV(Last(s) == s && FeilPerson(s) && s.anklaget == 0 && s.skyldig == 2);

	for (auto tekst : {"2 -1 -1 0","1 0 -1 0","1 -1 -2 0","1 -1 -1 129","1 -1 -1 1 3 0 0 1 1",
		"1 -1 -1 1 0 0 0 0 0","1 -1 -1 1 0 0 0 4 0","1 -1 -1 1 0 0 0 1 2",
		"1 -1 -1 2 1 0 7 1 0 2 1 7 1 1","1 -1 -1 1 0 0"})
	{
		std::istringstream f(tekst);
		auto kopi = s;
		KREV(!Les(f,kopi) && kopi == s);
	}
	Sak full;
	for (int j = 0; j < MAKS_SPOR; ++j) KREV(Legg(full,Slag::Fot,1,j));
	KREV(!Legg(full,Slag::Fot,1,MAKS_SPOR) && Last(full) == full);
	std::cout << "OK, nysnø, tid, redskap, riktig og feil anklage\n";
}
