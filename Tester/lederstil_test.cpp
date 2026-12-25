#include "../Source/Gardsspill/Kjerne/Lederstil.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
using namespace gard::lederstil;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Tilstand Last(const Tilstand& t)
{
	std::stringstream s; Skriv(s,t); Tilstand ny; KREV(Les(s,ny) && ny == t); return ny;
}

static void Stilene()
{
	Tilstand t = Last({}); const Utslag tom = Virkning(t);
	KREV(tom.arbeid == 100 && !tom.humor && !tom.respekt && !*tom.sagt);
	for (Stil stil : {Stil::Snill, Stil::Streng, Stil::Graadig})
	{
		t = {}; KREV(Kveld(t,1,17,stil,false)); const Utslag u = Virkning(Last(t));
		KREV(!u.respekt && *u.sagt && std::string(u.sagt).size() <= 22);
		if (stil == Stil::Snill) KREV(u.arbeid == 98 && u.humor == 5 && std::string(u.sagt) == "They listen to us");
		if (stil == Stil::Streng) KREV(u.arbeid == 110 && u.humor == -4 && std::string(u.sagt) == "Always in a hurry");
		if (stil == Stil::Graadig) KREV(u.arbeid == 92 && u.humor == -8 && std::string(u.sagt) == "They want it all");
		for (int dag = 2; dag <= 8; ++dag)
		{
			Tilstand peker = t; KREV(Kveld(peker,dag,17,stil,false) && Kveld(t,dag,17,stil,true));
			KREV(Virkning(peker).respekt < Virkning(t).respekt);
		}
		const auto v = Virkning(t); KREV(v.respekt == 6 && v.arbeid == u.arbeid+6 && v.humor == u.humor+3);
		for (int dag = 9; dag <= 15; ++dag) KREV(Kveld(t,dag,17,stil,false) && t.respekt == (dag < 14 ? 14-dag : 0));
	}
}

static Tilstand Forlop()
{
	Tilstand t; KREV(Kveld(t,1,0,Stil::Snill,true) && t.respekt == 2);
	Tilstand k = Last(t);
	for (int dag = 2; dag <= 60; ++dag)
	{
		const int leder = dag < 4 ? 0 : 8; const bool bidro = dag%4 != 0;
		KREV(Kveld(t,dag,leder,Stil::Streng,bidro) && Kveld(k,dag,leder,Stil::Streng,bidro));
		KREV(k == t && Virkning(k).arbeid == Virkning(t).arbeid);
		if (dag == 2) KREV(t.respekt == 4 && Virkning(t).arbeid == 114);
		if (dag == 4) KREV(!t.respekt);
		if (dag == 5) KREV(t.respekt == 2);
		k = Last(k);
	}
	return t;
}

int main()
{
	Stilene(); Tilstand t = Forlop(); const Tilstand foer = Forlop(); KREV(t == foer);
	KREV(!Kveld(t,60,8,Stil::Snill,true) && !Kveld(t,59,8,Stil::Snill,true));
	KREV(!Kveld(t,61,-1,Stil::Snill,true) && !Kveld(t,61,8,Stil::Antall,true) && !Kveld(t,61,8,Stil(-1),true));
	KREV(t == foer);
	for (const char* tekst : {"", "2 1 1 2 0", "1 1 1 2", "1 0 1 0 0", "1 -1 1 0 0", "1 3 -1 0 0",
		"1 4 1 7 1", "1 1 1 3 1", "1 2 1 -1 2", "1 2 1 2 3", "1 2 1 2 -1", "1 2147483648 1 1 0"})
	{
		std::istringstream s(tekst); KREV(!Les(s,t) && t == foer);
	}
	std::cout << "Lederstil: tre stiler, respekt, lederskifte og lagring i 60 dager OK\n";
}
