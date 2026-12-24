#include "../Source/Gardsspill/Kjerne/Avling.h"
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
using namespace gard::avling;
using gard::DOGN;
namespace tall = gard::tall;

static void Krev(bool ok, const char* hva) { if (!ok) throw std::runtime_error(hva); }

static Plante Kopi(const Plante& p)
{
	std::stringstream fil; Skriv(fil, p);
	Plante ny; Krev(Les(fil, ny) && p == ny, "ulik etter lasting");
	return ny;
}

static void ProvSlag(int nr)
{
	const Slag& s = SLAG[nr];
	Krev(s.vekst > 0 && s.vekst <= 8*DOGN && s.vann > 0 && s.gir > 0 && s.hoster > 0, "ugyldig tabell");
	int tid = VAAR;
	while (tid < VINTER && !KanSaa(nr,tid)) ++tid;
	Krev(tid < VINTER && !KanSaa(nr,VINTER), "feil såtid");
	Plante p{nr};
	Voks(p,true,VINTER,DOGN);
	Krev(!p.alder && Visner(p) && !Host(p,100), "vokste om vinteren");
	p = Plante{nr};
	int tikk = tid * tall::AARSDAGER * DOGN;
	Voks(p,true,tid,1); Krev(p.vann==s.vann-1,"feil vannmengde"); p=Plante{nr};
	for (int runde=0; runde<s.hoster; ++runde)
	{
		for (int j=0; j<s.vekst; ++j, ++tikk)
		{
			Krev(!Moden(p) && !Host(p,100), "for tidlig høst");
			Voks(p,p.vann==0,tikk/(DOGN*tall::AARSDAGER),1);
		}
		Krev(Moden(p), "rakk ikke å modne");
		p=Kopi(p);
		Krev(Host(p,GOD_KVALITET)==s.gir+s.ekstra && !Host(p,100), "dobbelt eller feil utbytte");
		p=Kopi(p);
	}
	Voks(p,true,VAAR,s.vekst);
	Krev(Visner(p) && !Moden(p) && !Host(p,100), "flere høster enn tillatt");
}

static std::string Sesong(int fro, bool last)
{
	std::mt19937 rng(fro);
	Plante p{int(rng()%ANTALL)};
	std::ostringstream spor;
	int start=0;
	while (start<VINTER && !KanSaa(p.slag,start)) ++start;
	for (int j=start*tall::AARSDAGER*4; j<4*tall::AARSDAGER*4; ++j)
	{
		Voks(p,rng()%3==0,j/(4*tall::AARSDAGER),DOGN/4);
		if (last && j%3==1) p=Kopi(p);
		spor << Host(p,int(rng()%101)) << ' '; Skriv(spor,p);
	}
	return spor.str();
}

int main()
{
	int fro=1;
	try
	{
		for (int i=0; i<ANTALL; ++i) ProvSlag(i);
		for (int kvalitet : {0,50,100})
		{
			Plante p{KAAL}; Voks(p,true,VAAR,tall::MODEN-1); Krev(!Moden(p), "kål for tidlig");
			p=Kopi(p); Voks(p,false,VAAR,1); Voks(p,false,VINTER,DOGN);
			Krev(Host(p,kvalitet)==tall::GIR_KAAL && !Host(p,kvalitet), "feil kålmengde");
		}
		Plante p{KAAL}; Voks(p,false,VAAR,TORKETID-1);
		Krev(!p.alder && !Visner(p), "tørr vekst");
		auto q=Kopi(p); Voks(q,true,VAAR,1);
		Krev(!q.tort && q.alder==1, "vann i siste øyeblikk");
		Voks(p,false,VAAR,1); Voks(p,true,VAAR,std::numeric_limits<int>::max());
		Krev(Visner(p) && !Moden(p), "visnet plante våknet");
		for (const char* feil : {"", "2 0 0 0 0 0", "1 -1 0 0 0 0", "1 0 0 0", "1 0 0 1 1 0", "1 0 -1 0 0 0", "1 0 0 0 0 2", "1 0 0 999999 0 0"})
		{
			std::istringstream fil(feil); auto forrige=p;
			Krev(!Les(fil,p) && p==forrige,"skadet lagring");
		}
		for (; fro<=200; ++fro) Krev(Sesong(fro,false)==Sesong(fro,true),"ulik fortsettelse");
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
	std::cout << ANTALL << " avlinger og 200 frø prøvd\n";
}
