#include "../Source/Gardsspill/Kjerne/Kronike.h"
#include "../Source/Gardsspill/Kjerne/Tall.h"
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
using namespace gard::kronike;

static void Krev(bool ok, const char* hva) { if (!ok) throw std::runtime_error(hva); }

static Kronike Kopi(const Kronike& k)
{
	std::stringstream fil; Skriv(fil,k);
	Kronike ny; Krev(Les(fil,ny) && ny.Alle()==k.Alle(), "ulik etter lasting");
	return ny;
}

static void Tekst()
{
	const int aar = 4*gard::tall::AARSDAGER;
	Kronike k;
	k.Legg({Bryllup,aar,2,"Anne Marie and Jo","Elm Hill"});
	k.Legg({Dod,aar+1,4,"Old Bo","River Bend"});
	k.Legg({Grunnlagt,1,1,"Oak's End","Deep Wood"});
	const std::string side = k.Side(1);
	Krev(side.find("Oak's End") < side.find("Anne Marie and Jo") && side.find("Elm Hill")!=std::string::npos, "navn og rekkefølge");
	Krev(side.find("Old Bo")==std::string::npos && k.Side(2).find("Old Bo")!=std::string::npos && k.Side(3).empty(), "årsskifte");
	Krev(side==k.Side(1) && side==Kopi(k).Side(1),"ustabil tekst");
	for (int i=0; i<6; ++i) k.Legg({Fodsel,i+1,0,"Bo",""});
	Krev(k.Side(1).find("Six children were born")!=std::string::npos && k.Side(1).find("Bo")==std::string::npos, "seks fødsler");
	for (int slag=0; slag<Antall; ++slag)
	{
		Kronike a,b;
		a.Legg({slag,1,1,"",""}); b.Legg({slag,2,1,"",""});
		Krev(!a.Side(1).empty() && a.Side(1)!=b.Side(1), "mangler variasjon");
		for (int dag=3; dag<=5; ++dag) a.Legg({slag,dag,1,"",""});
		Krev(a.Side(1).starts_with("Four "), "samler ikke like hendelser");
	}
	for (const char* feil : {"", "2 0 ", "1 -1 ", "1 501 ", "1 1 200 2 3 0  0  ", "1 1 0 1 1 99999 ", "1 1 0 1 1 4 Bo", "1 1 0 0 1 0  0  "})
	{
		std::istringstream fil(feil); auto forrige=k.Alle();
		Krev(!Les(fil,k) && forrige==k.Alle(),"skadet lagring");
	}
}

static Kronike Mange(int fro, bool last)
{
	std::mt19937 rng(fro);
	Kronike k;
	k.Legg({Grunnlagt,1,0,"Elm Hill",""});
	k.Legg({Krig,2,0,"Cloud Vale",""});
	for (int i=0; i<800; ++i)
	{
		k.Legg({Fodsel,i+3,1+int(rng()%20),"Child "+std::to_string(i),"Home"});
		if (i==550 && last) k=Kopi(k);
	}
	Krev(k.Alle().size()==500 && k.Alle()[0].slag==Grunnlagt && k.Alle()[1].slag==Krig,"grunnlegging eller krig forsvant");
	Krev(!k.Legg({Fodsel,900,0,"",""}), "svak hendelse tok plassen til en sterk");
	return k;
}

int main()
{
	int fro=1;
	try
	{
		Tekst();
		for (; fro<=50; ++fro)
		{
			auto a=Mange(fro,false), b=Mange(fro,true);
			Krev(a.Alle()==b.Alle() && a.Side(1)==b.Side(1),"ulik fortsettelse");
		}
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
	std::cout << "50 frø, 8 slag og 500 hendelser per krønike prøvd\n";
}
