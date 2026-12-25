#include "../Source/Gardsspill/Kjerne/Rettssak.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::rettssak;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; std::exit(1); } } while (false)

static Sak Last(const Sak& s)
{
	std::stringstream f;
	Skriv(f,s);
	Sak kopi;
	KREV(Les(f,kopi) && kopi == s);
	return kopi;
}

static void Grenseverdier()
{
	// Begge sider kan ha null tillit. Da er de likevel hørt, og får ikke forklare seg på nytt.
	for (int tillit : {0,MAKS})
	{
		Sak s{0,1};
		KREV(Hor(s,Side::Klager,tillit) && Hor(s,Side::Anklaget,tillit,true));
		KREV(!Hor(s,Side::Klager,1) && !Hor(s,Side::Anklaget,1));
		KREV(Vurder(Last(s),{1,0,0},false) == Svar{Utfall::Unnskyldning});
	}
	// Ved største mulige bevisvekt kan den strengeste loven akkurat gi dom.
	Sak s{MAKS,MAKS};
	KREV(Hor(s,Side::Klager,MAKS) && Hor(s,Side::Anklaget,0) && Hor(s,Side::Vitne,MAKS));
	const Lov streng{3*MAKS,MAKS,MAKS};
	KREV(Vurder(Last(s),streng,false) == Svar{Utfall::Dom});
	KREV(Vurder(s,streng,true) == Svar{Utfall::Fri,MAKS});
	for (Lov feil : {Lov{3*MAKS+1,0,0},Lov{1,-1,0},Lov{1,MAKS+1,0},Lov{1,0,-1},Lov{1,0,MAKS+1}})
		KREV(Vurder(s,feil,false) == Svar{});
}

int main()
{
	Grenseverdier();
	const Lov lov{50,10,7};
	for (int bevis = -MAKS; bevis <= MAKS; ++bevis)
	{
		Sak a{11,bevis}, b = Last(a);
		KREV(Hor(a,Side::Klager,60) && Hor(b,Side::Anklaget,40,true));
		KREV(Vurder(a,lov,true) == Svar{} && Vurder(b,lov,false) == Svar{});
		a = Last(a); b = Last(b);
		KREV(Hor(a,Side::Anklaget,40,true) && Hor(b,Side::Klager,60) && a == b);
		KREV(!Hor(a,Side::Anklaget,0) && !Hor(a,Side::Klager,0) && a == b);
		KREV(Vurder(a,lov,false).utfall == (bevis >= 30 ? Utfall::Dom : Utfall::Fri));
		KREV(Vurder(a,lov,true) == Svar{Utfall::Fri,bevis >= 30 ? 7 : 0});
		for (int vitne : {-MAKS,-1,0,1,MAKS})
		{
			auto s = a;
			KREV(Hor(s,Side::Vitne,vitne) && !Hor(s,Side::Vitne,0));
			KREV(Vurder(Last(s),lov,false).utfall == (bevis+vitne >= 30 ? Utfall::Dom : Utfall::Fri));
		}
	}
	Sak s{10,50};
	KREV(!Hor(s,Side::Klager,1,true) && !Hor(s,Side::Vitne,101) && !Hor(s,Side::Anklaget,-1));
	KREV(Hor(s,Side::Klager,0) && Hor(s,Side::Anklaget,0,true));
	KREV(Vurder(s,lov,true) == Svar{Utfall::Unnskyldning});
	KREV(Vurder(s,{51,10,7},false) == Svar{Utfall::Fri});
	KREV(Vurder(s,{50,9,7},false) == Svar{Utfall::Dom});
	KREV(Vurder(s,{0,9,7},false) == Svar{});
	s.angrer = false;
	KREV(Vurder(s,lov,false) == Svar{Utfall::Dom});
	for (auto tekst : {"2 1 0 0 0 0 0 0","1 1 0 0 -1 0 0 1","1 1 0 0 0 1 0 0",
		"1 1 0 0 0 0 2 0","1 1 -101 0 0 0 0 0","1 1 0 -2 0 0 0 0","1 1 0 0"})
	{
		std::istringstream f(tekst);
		auto kopi = s;
		KREV(!Les(f,kopi) && kopi == s);
	}
	std::cout << "OK, 201 bevisverdier, begge rekkefølger og fem vitneutsagn\n";
}
