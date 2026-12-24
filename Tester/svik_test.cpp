#include "../Source/Gardsspill/Kjerne/Svik.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::svik;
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
	KREV(!Start(s,-1,Valg::Tvunget,true) && !Start(s,0,Valg::Antall,true));
	KREV(Start(s,0,Valg::HoldtLoftet,false) && Mistenk(s,0));
	KREV(!Avslor(s,true,Familie::Blir) && Avslor(s,false,Familie::Blir));
	KREV(Frikjent(s,0) && Omdoemme(s) > 0 && Tillatt(Last(s)) == Ansvar::Vakt);
	for (auto valg : {Valg::ForlotVenn,Valg::Tvunget,Valg::VilleReddeLiv,Valg::EgenFordel})
		for (auto familie : {Familie::Blir,Familie::Flytter,Familie::JobberDobbelt})
		{
			Sak a;
			KREV(Start(a,2,valg,true) && !Start(a,1,valg,false));
			KREV(Mistenk(a,1) && !Mistenk(a,2) && !Frikjent(a,1));
			KREV(!Omdoemme(a) && !Proev(a,Ansvar::Lite,true,true));
			auto b = Last(a);
			KREV(Avslor(a,true,familie) && Avslor(b,false,familie));
			KREV(Omdoemme(a) > Omdoemme(b) && Frikjent(a,1) && !Frikjent(a,2));
			KREV(!Avslor(a,false,familie) && !Proev(a,Ansvar::Lite,false,true));
			for (int dag = 0; dag < VENTETID; ++dag)
			{
				KREV(!Proev(a,Ansvar::Vakt,true,true));
				KREV(Tillatt(a) == (dag < SMAA ? Ansvar::Lite : Ansvar::Vanlig));
				KREV(Proev(a,Tillatt(a),true,true));
				a = Last(a);
				KREV(!Proev(a,Ansvar::Lite,true,true));
				Morgen(a); Morgen(b);
			}
			KREV(Tillatt(a) == Ansvar::Vakt && Tillatt(b) == Ansvar::Lite);
			KREV(Proev(a,Ansvar::Vakt,true,false) && Tillatt(Last(a)) == Ansvar::Lite);
			KREV(!a.steg && !a.dager);
			for (int dag = 0; dag < VAKT; ++dag) { KREV(Proev(b,Ansvar::Lite,true,true)); Morgen(b); }
			KREV(b.steg == SMAA && Tillatt(b) == Ansvar::Vanlig);
		}
	for (auto tekst : {"2 0 -1 0 1 0 0 0 0 0 0","1 0 -1 0 1 1 0 0 0 0 0","1 0 -1 0 1 0 1 0 0 2 1",
		"1 0 -1 0 2 0 1 0 0 0 0","1 0 -1 0 1 0 1 3 0 0 0","1 0 -1 0 1 0 0 0 1 0 0","1 0 -1"})
	{
		std::istringstream f(tekst);
		auto kopi = s;
		KREV(!Les(f,kopi) && kopi == s);
	}
	std::cout << "OK, fem valg, tre familiesvar og " << VENTETID << " dager til ny vakt\n";
}
