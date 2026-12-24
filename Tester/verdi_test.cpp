#include "../Source/Gardsspill/Kjerne/Verdi.h"
#include <climits>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard;
using namespace gard::verdi;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok && ++feil <= 10) std::cerr << "Frø " << fro << ": " << hva << "\n";
}

static void Prisene()
{
	// Som i nabo::Verdi for fire voksne, ett hus og tre vinternetter.
	for (int v = 0; v < VARER; ++v)
	{
		const int grunn = v == VED ? 100 : 200, behov = v == VED ? 88 : v == STEIN ? 60 : 108;
		Krev(Verdi(v, {0,4,3}) == 2 * grunn && Verdi(v, {behov,4,3}) == grunn && Verdi(v, {2*behov,4,3}) == grunn * 40 / 100, "nivå mot nabobyen");
		for (int folk : {0,1,4,100,INT_MAX}) for (int dager : {0,1,3,INT_MAX})
		{
			int sist = INT_MAX;
			const auto sjekk = [&](int n) {
				const int pris = Verdi(v, {n,folk,dager});
				Krev(pris >= grunn / 4 && pris <= 4 * grunn && pris <= sist, "verdi utenfor grensene eller høyere med mer på lager");
				sist = pris;
			};
			for (int n = 0; n <= 1000; ++n) sjekk(n);
			sjekk(INT_MAX - 1); sjekk(INT_MAX);
		}
	}
	Krev(Verdi(VED,{50,4,3}) > Verdi(VED,{50,4,0}), "ved skal være mer verdt før våren");
	Krev(!Verdi(-1,{}) && !Verdi(INT_MAX,{}) && !Verdi(KAAL,{-1,0,0}), "ugyldig vare eller lager");
}

static void StoreTall()
{
	const Parti stor{FISK,INT_MAX,{INT_MAX,INT_MAX,INT_MAX}}, liten{VED,1,{0,1,1}};
	Krev(Rettferdig(stor,liten) == -INT_MAX, "stort tap");
	Krev(Rettferdig({VED,1,{1,1,1}},{FISK,INT_MAX,{0,INT_MAX,INT_MAX}}) == INT_MAX, "stor gevinst");
	Krev(Rettferdig({VED,1,{1,1,1}},{FISK,1,{INT_MAX,1,1}}) < 0, "ikke legg mer på fullt lager");
	Krev(Rettferdig({VED,2,{1,1,1}},{FISK,1,{0,1,1}}) < 0, "ingen gjeld");
	Krev(Rettferdig(0,INT_MAX) == INT_MAX && Rettferdig(INT_MAX,0) == -INT_MAX && !Rettferdig(100,100), "hele verdier");
}

static int Bytte(Parti a, Parti b, bool last, int fro)
{
	const int fram = Rettferdig(a,b);
	int fasit = 0;
	for (int i = 0; i < a.antall; ++i) { --a.lager.antall; fasit -= Verdi(a.vare,a.lager); }
	for (int i = 0; i < b.antall; ++i) { fasit += Verdi(b.vare,b.lager); ++b.lager.antall; }
	Krev(fram == fasit, "parti avviker fra én enhet om gangen", fro);
	if (last)
	{
		std::stringstream fil; Skriv(fil,a.lager); Skriv(fil,b.lager);
		Lager nyA, nyB;
		Krev(Les(fil,nyA) && Les(fil,nyB) && a.lager == nyA && b.lager == nyB, "lagring midt i byttet", fro);
		a.lager = nyA; b.lager = nyB;
	}
	const int retur = Rettferdig(b,a);
	Krev(retur == -fram, "gevinst eller tap ved retur", fro);
	return fram;
}

static int Runde(int fro, bool last)
{
	std::mt19937 rng(fro);
	const int a = int(rng()%VARER), b = (a + 1 + int(rng()%(VARER-1))) % VARER;
	const int gir = 1 + int(rng()%200), faar = 1 + int(rng()%200);
	const int folk = 1 + int(rng()%15), dager = int(rng()%7);
	Parti fra{a,gir,{gir+int(rng()%300),folk,dager}}, til{b,faar,{int(rng()%300),folk,dager}};
	return Bytte(fra,til,last,fro);
}

int main()
{
	Prisene(); StoreTall();
	for (int fro = 1; fro <= 1000; ++fro)
	{
		const int v = Runde(fro,false);
		Krev(v == Runde(fro,false) && v == Runde(fro,true), "ulik fortsettelse", fro);
	}
	// To like store husstander har overskudd av hver sin vare og mangler den andre.
	Krev(Rettferdig({FISK,10,{300,4,3}},{VED,10,{0,4,3}}) > 0 &&
		Rettferdig({VED,10,{300,4,3}},{FISK,10,{0,4,3}}) > 0, "begge skal tjene på byttet");
	for (const char* s : {"", "2 0 0 0", "1 0", "1 -1 0 0", "1 0 -1 0", "1 0 0 -1", "1 99999999999 1 1"})
	{
		std::istringstream fil(s); Lager l{12,3,1};
		Krev(!Les(fil,l) && l == Lager{12,3,1}, "ugyldig lagring endret lageret");
	}
	std::cout << "Vareverdi, frø 1–1000: " << feil << " feil\n";
	return feil ? 1 : 0;
}
