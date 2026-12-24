#include "../Source/Gardsspill/Kjerne/Streik.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::streik;
using mening::Sak;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Tilstand Last(const Tilstand& t)
{
	std::stringstream s; Skriv(s,t); Tilstand ny; KREV(Les(s,ny) && ny == t); return ny;
}

static Tilstand Forlop()
{
	Tilstand t = Last({}), nabo; mening::Tilstand m, n;
	mening::Forhold vondt, godt; vondt.rettferdig = false; vondt.arbeidsvei = 40;
	godt.matdager = 4; godt.seng = godt.varme = godt.bosted = true; godt.venner = 4;
	constexpr int D = mening::DAGER;
	for (int dag = 1; dag <= D; ++dag)
	{
		mening::Morgen(m,vondt); mening::Morgen(n,godt);
		KREV(Morgen(t,m,dag) == (dag == D));
		KREV(!Morgen(nabo,n,dag) && !Streiker(nabo));
		KREV(!Morgen(t,m,dag) && !Morgen(t,m,dag-1));
	}
	KREV(t.sak == Sak::Mat && Streiker(t));
	Tilstand kopi = Last(t);
	for (auto* s : {&t,&kopi})
	{
		KREV(!Morgen(*s,n,D+1) && Streiker(*s)); // selv en god dag er ingen samtale
		KREV(!Lytt(*s,0,0,Sak::Mat) && !Lytt(*s,-1,1,Sak::Mat) && !Lytt(*s,0,-1,Sak::Mat));
		KREV(!Lytt(*s,0,1,Sak::Seng) && s->sak == Sak::Mat);
		KREV(Lytt(*s,0,1,Sak::Mat) && !Streiker(*s) && s->hort == D+1);
		KREV(!Lytt(*s,0,1,Sak::Antall));
	}
	KREV(t == kopi); kopi = Last(t);
	// En som fremdeles er misfornøyd, gir dem likevel tid til å gjøre noe med saken.
	for (int d = 1; d <= D; ++d)
	{
		mening::Morgen(m,vondt);
		KREV(Morgen(t,m,D+1+d) == (d == D));
		KREV(Morgen(kopi,m,D+1+d) == (d == D) && kopi == t);
	}
	return Last(t);
}

int main()
{
	const Tilstand klar = Forlop(); KREV(Forlop() == klar);
	Tilstand t; mening::Tilstand m; m.daarlige = mening::DAGER-1;
	m.bidrag[int(Sak::Varme)] = m.bidrag[int(Sak::Seng)] = -15;
	m.bidrag[int(Sak::Igar)] = -30; m.mening = -60;
	KREV(!Morgen(t,m,10)); m.daarlige++;
	KREV(Morgen(t,m,11) && t.sak == Sak::Seng); // lik vekt
	Tilstand a; m.bidrag[int(Sak::Varme)] = m.bidrag[int(Sak::Seng)] = 0;
	KREV(Morgen(a,m,11) && Last(a).sak == Sak::Igar);
	mening::Forhold f; f.rettferdig = false;
	mening::Tilstand kortvarig; Tilstand b;
	for (int d = 1; d < mening::DAGER; ++d) { mening::Morgen(kortvarig,f); KREV(!Morgen(b,kortvarig,d)); }
	f.matdager = 4; f.seng = f.varme = f.bosted = true; f.venner = 4;
	mening::Morgen(kortvarig,f); KREV(!kortvarig.daarlige && !Morgen(b,kortvarig,mening::DAGER));
	for (const char* feil : {"","1 5 0","0 5 0 0","2 5 0 0","1 -1 0 9","1 5 -1 0","1 5 6 9","1 6 4 9","1 4 0 0","1 9 5 0","1 5 0 -1","1 5 0 10","1 2147483648 0 0"})
	{
		std::istringstream s(feil); Tilstand u = klar; KREV(!Les(s,u) && u == klar);
	}
	std::istringstream grenser("1 5 5 9 1 10 5 0 1 2147483647 0 7");
	KREV(Les(grenser,t) && !Streiker(t)); KREV(Les(grenser,t) && t.sak == Sak::Mat);
	KREV(Les(grenser,t) && t.sak == Sak::Rett);
	std::cout << "Streik OK\n";
}
