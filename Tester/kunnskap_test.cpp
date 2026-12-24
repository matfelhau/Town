#include "../Source/Gardsspill/Kjerne/Kunnskap.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::kunnskap;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Fortsett(Arkiv& a, Fag fag, bool bok, bool elev)
{
	KREV(Borte(a,1) == (!bok && !elev));
	KREV(!Borte(a,1) && !Kan(a,fag,1));
	KREV(Finnes(a,fag) == (bok || elev));
	KREV(!LaerBort(a,fag,1,3) && !SkrivNed(a,fag,1));
	KREV(LaerBort(a,fag,2,3) == elev);
	KREV(!Borte(a,2));
	KREV(Borte(a,3) == (elev && !bok));
	KREV(Finnes(a,fag) == bok);
	KREV(Studer(a,fag,4) == bok && Kan(a,fag,4) == bok);
	KREV(!Borte(a,4) && Finnes(a,fag) == bok);
	KREV(Finnes(a,Fag::Sanke) && Kan(a,Fag::TenneIld,5));
}

int main()
{
	for (auto fag : {Fag::Smi,Fag::Bake})
	for (bool bok : {false,true})
	for (bool elev : {false,true})
	{
		Arkiv a, kopi;
		KREV(!Finnes(a,fag) && !SkrivNed(a,fag,1) && !Studer(a,fag,1));
		KREV(Innflytter(a,fag,1) && !LaerBort(a,fag,1,1));
		if (bok) KREV(SkrivNed(a,fag,1) && !SkrivNed(a,fag,1));
		if (elev) KREV(LaerBort(a,fag,1,2) && !LaerBort(a,fag,1,2));
		std::stringstream s; Skriv(s,a); KREV(Les(s,kopi) && a == kopi);
		Fortsett(a,fag,bok,elev); Fortsett(kopi,fag,bok,elev);
		KREV(a == kopi);
	}
	Arkiv a;
	KREV(!Innflytter(a,Fag::Antall,1) && !Innflytter(a,Fag::Smi,0));
	KREV(Innflytter(a,Fag::Smi,9) && Innflytter(a,Fag::Bake,9));
	KREV(Borte(a,9) == 2 && Kan(a,Fag::Sanke,10) && Kan(a,Fag::TenneIld,10));
	KREV(SkrivNed(a,Fag::Sanke,10));
	for (auto tekst : {"2 0","1 -1","1 1 2 0","1 3 0 0 0 0 0 2 1 1","1 3 0 0 0 0 0 1 -1","1 4 0"})
	{
		const auto foer = a;
		std::istringstream s(tekst); KREV(!Les(s,a) && a == foer);
	}
	std::cout << "OK 8 forløp\n";
}
