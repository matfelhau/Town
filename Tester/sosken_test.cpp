#include "../Source/Gardsspill/Kjerne/Sosken.h"
#include "../Source/Gardsspill/Kjerne/Skole.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard::sosken;
using gard::familie::Person;
using gard::person::Fag;
using gard::skole::SKOLE_FRA;
using gard::familie::VOKSEN_ALDER;
static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Person Folk(int id, int mor, int far, int alder)
{
	Person p; p.id = id; p.mor = mor; p.far = far; p.alder = alder; p.barn = alder < VOKSEN_ALDER; return p;
}
static Bok Last(const Bok& b)
{
	std::stringstream fil; Skriv(fil, b); Bok kopi; KREV(Les(fil, kopi) && kopi == b); return kopi;
}

static void Familie()
{
	const auto a = Folk(1,0,8,VOKSEN_ALDER), liten = Folk(2,9,0,1);
	KREV(Sosken(a,liten) && Sosken(liten,a) && !Sosken(a,a));
	KREV(Sosken(a,Folk(3,0,8,3)) && Sosken(a,Folk(3,9,8,3)) && Sosken(a,Folk(3,8,-1,3)));
	KREV(!Sosken(Folk(4,-1,9,25),Folk(5,-1,8,25)));
	KREV(Passe({},a,liten,false) == Pass::Alene && Passe({},liten,a,true) == Pass::Nei);
	for (int alder = 0; alder < VOKSEN_ALDER; ++alder)
	{
		auto eldre = Folk(1,0,8,alder);
		KREV(Passe({},eldre,liten,false) == Pass::Nei);
		KREV(Passe({},eldre,liten,true) == (alder < SKOLE_FRA ? Pass::Nei : Pass::MedVoksen));
		eldre.barn = false; KREV(Passe({},eldre,liten,false) == Pass::Nei);
	}
	Bok b; KREV(Krangle(b,liten,a,Grunn::Leke,50));
	KREV(Passe(b,a,liten,true) == Pass::Nei);
	Morgen(b,DAGER); KREV(Passe(b,a,liten,false) == Pass::Alene);
}

static Bok Spill(bool last)
{
	const auto a = Folk(1,0,8,35), b = Folk(2,9,0,30), c = Folk(3,4,5,35);
	const Arbeid smie{0,Fag::Smi};
	Bok bok; Morgen(bok,1);
	KREV(Fart(bok,a,smie,b,smie) == 120 && Fart(bok,a,smie,c,smie) == 100);
	KREV(Fart(bok,a,smie,b,{1,Fag::Smi}) == 100 && Fart(bok,a,smie,b,{0,Fag::Kokk}) == 100);
	KREV(Fart(bok,a,{},b,{}) == 100 && !Krangle(bok,a,c,Grunn::Mat,fro));
	const auto grunn = Grunn(fro % 3);
	KREV(Krangle(bok,a,b,grunn,fro) && !Krangle(bok,b,a,Grunn::Leke,fro+20));
	for (int dag = 1; dag <= DAGER; ++dag)
	{
		Morgen(bok,dag); Morgen(bok,dag);
		KREV(bok.uenige.at({1,2}).igjen == DAGER+1-dag && Fart(bok,b,smie,a,smie) == 0);
		KREV(!Krangle(bok,a,b,Grunn::Plass,0));
		if (dag == 2 && last) bok = Last(bok);
	}
	Morgen(bok,DAGER+1);
	if (fro < 10)
	{
		KREV(bok.uenige.size() == 1 && Fart(bok,a,smie,b,smie) == 100);
		const auto& nag = bok.uenige.at({1,2});
		KREV(nag.grunn == grunn && nag.blirNag && !nag.igjen);
		auto senere = Last(bok); Morgen(senere,INT_MAX);
		KREV(Forson(senere,b.id,a.id,fro % 2 ? Mote::Bryllup : Mote::Grav));
		KREV(Fart(senere,a,smie,b,smie) == 120 && !Forson(senere,a.id,b.id,Mote::Grav));
	}
	else KREV(bok.uenige.empty() && Fart(bok,a,smie,b,smie) == 120);
	return bok;
}

static void Grenser()
{
	const auto a = Folk(0,8,9,SKOLE_FRA), b = Folk(1,8,10,SKOLE_FRA), voksen = Folk(2,8,9,VOKSEN_ALDER);
	const Arbeid verksted{0,Fag::Smi};
	KREV(Sosken(a,b) && Sosken(b,a));
	KREV(Passe({},voksen,Folk(1,8,10,0),false) == Pass::Alene);
	KREV(Passe({},voksen,b,true) == Pass::Nei);
	KREV(Fart({},a,verksted,b,verksted) == SAMMEN);
	for (Fag fag : {Fag::Ingen,Fag::Antall}) KREV(Fart({},a,{0,fag},b,{0,fag}) == PROSENT);
	Bok bok;
	KREV(!Krangle(bok,a,b,Grunn::Antall,0));
	KREV(Krangle(bok,a,b,Grunn::Mat,NAG_SJANSE));
	KREV(Last(bok).uenige.size() == 1);
	Bok tom; KREV(Last(tom) == tom);
	for (const char* feil : {"1 0 1 0 1 0 -1 1","1 0 1 0 1 0 1 -1","1 0 1 0 1 0 1 2"})
	{
		std::istringstream s(feil); KREV(!Les(s,bok));
	}
}

int main()
{
	Grenser();
	Familie();
	Bok b; Morgen(b,3);
	for (const char* feil : {"2 1 0","1 -1 0","1 1 -1","1 1 1 0 0 1 1 1","1 1 1 2 1 0 1 0","1 1 1 0 1 3 1 0",
		"1 1 1 0 1 0 4 1","1 1 1 0 1 0 0 0","1 1 1 0 1 0 1","1 1 2 0 1 0 1 0 0 1 1 2 0"})
	{
		const auto foer = b; std::istringstream inn(feil); KREV(!Les(inn,b) && b == foer);
	}
	for (fro = 0; fro < 100; ++fro) { const auto bok = Spill(false); KREV(bok == Spill(true) && bok == Spill(false)); }
	std::cout << "Søsken: 100 frø, 90 forsoninger og 10 gamle nag med kjent grunn OK\n";
}
