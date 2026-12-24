#include "../Source/Gardsspill/Kjerne/Svindel.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::svindel;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Selger Last(Selger s)
{
	std::stringstream f;
	Skriv(f,s);
	Selger kopi;
	KREV(Les(f,kopi) && kopi == s);
	return kopi;
}

int main()
{
	const Kjoper vanlig{true,false,false,false,false};
	const Tilbud aapen{Knep::Ingen,8,false,false};
	for (Knep knep : {Knep::Tommel,Knep::Sand})
	{
		Selger s;
		const Tilbud t{knep,8,true,false};
		KREV(!Flytt(s) && Handel(s,t,{}) == Svar{});
		KREV(Handel(s,{knep,8,false,false},vanlig) == Svar{});
		KREV(Handel(s,{knep,1,true,false},vanlig) == Svar{});
		KREV(Handel(s,{knep,2,true,false},vanlig) == Svar{1});
		KREV(Handel(s,{knep,INT_MAX,true,false},vanlig) == Svar{INT_MAX-INT_MAX/DEL});
		const bool sand = knep == Knep::Sand;
		KREV(Handel(s,t,{true,sand,!sand,false,false}) == Svar{6});
		KREV(Last(s) == Selger{});
		KREV(Handel(s,t,{true,!sand,sand,false,false}) == Svar{0,true});
		KREV(s.tillitsgjeld == TAP);
		auto drar = Last(s);
		KREV(Flytt(drar) && !Flytt(drar) && Last(drar).flyttet);
		KREV(Handel(drar,aapen,vanlig) == Svar{} && drar.tillitsgjeld == TAP);
		for (int j = 0; j < 3; ++j) KREV(Handel(s,t,vanlig).avslort);
		KREV(s.tillitsgjeld == MAKS_GJELD);
		for (int j = MAKS_GJELD; j > 0; --j)
		{
			auto kopi = Last(s);
			KREV(Handel(s,aapen,vanlig) == Svar{8} && Handel(kopi,aapen,vanlig) == Svar{8});
			KREV(s == kopi && s.tillitsgjeld == j-1);
		}
		KREV(!Flytt(s) && Handel(s,t,vanlig) == Svar{6});
	}
	Selger s;
	const Tilbud kur{Knep::Kur,1,true,true};
	KREV(Handel(s,kur,vanlig) == Svar{});
	for (bool frisk : {false,true})
	{
		const Kjoper syk{true,false,false,true,frisk};
		KREV(Handel(s,{Knep::Kur,1,true,false},syk) == Svar{});
		KREV(Handel(s,kur,syk) == Svar{1,false,frisk});
	}
	KREV(Handel(s,{Knep::Antall,1,true,true},vanlig) == Svar{});
	KREV(Handel(s,{Knep::Ingen,0,false,false},vanlig) == Svar{});
	s = {TAP,true};
	for (auto tekst : {"2 0 0","1 -1 0","1 7 0","1 0 1","1 1 -1","1 1 2","1 1"})
	{
		std::istringstream f(tekst);
		KREV(!Les(f,s) && s == Selger{TAP,true});
	}
	std::cout << "OK, tre knep, kontroll, flytting og gjenoppbygd tillit\n";
}
