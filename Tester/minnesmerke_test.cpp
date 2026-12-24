#include "../Source/Gardsspill/Kjerne/Minnesmerke.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::minnesmerke;
static uint32_t fro = 0;
static int sjekker = 0;
#define KREV(x) do { ++sjekker; if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Merke Last(const Merke& m)
{
	std::stringstream s; Skriv(s,m); s << 42;
	Merke n; int slutt; KREV(Les(s,n) && n == m && s >> slutt && slutt == 42); return n;
}

static Merke Bolger()
{
	Merke m = Last({});
	for (int dag = 1; dag < 8; ++dag) KREV(!Morgen(m,dag,false,{}).reist && !m.reist);
	const std::vector<Tap> tap{{8,"Åse Li",true},{5,"Åse Li",true},{7,"Bo",false},{5,"Annet",true},{-1,"Ida",true},{6," ",true},{9,"A\nB",true}};
	KREV(!Morgen(m,8,true,tap).reist && m.rader.size() == 2 && !m.rolig);
	KREV(!Innskrift(m,8) && !Innskrift(m,7) && Forbi(m,1,true,{{5,Baand::Familie}},0) == -1);
	for (int dag = 9; dag <= 10; ++dag) KREV(Morgen(m,dag,false,tap).navn.empty());
	KREV(!Morgen(m,11,true,tap).reist && !m.rolig); // ny bølge rett før merket skulle reises
	Merke n = Last(m);
	for (int dag = 12; dag <= 14; ++dag)
	{
		const auto s = Morgen(m,dag,false,tap);
		KREV(s == Morgen(n,dag,false,tap) && m == n && s.reist == (dag == 14));
		if (s.reist) KREV(s.navn == std::vector<int>({5,8}));
		else KREV(s.navn.empty());
	}
	KREV(m.reist == 14 && Innskrift(m,5) && Innskrift(m,5)->navn == "Åse Li" && Innskrift(m,8)->navn == "Åse Li");
	KREV(Morgen(m,14,true,{{7,"Bo",true}}) == Nytt{} && m == n);
	KREV(!Morgen(m,15,false,{{7,"Bo",true}}).reist && !Innskrift(m,7));
	KREV(Forbi(m,1,true,{{7,Baand::Familie}},0) == -1 && Innskrift(m,5));
	m = Last(m); Morgen(m,17,false,{}); KREV(m.rolig == 1);
	KREV(Morgen(m,18,false,{}).navn.empty()); const auto s = Morgen(m,19,false,{});
	KREV(!s.reist && s.navn == std::vector<int>{7} && Innskrift(m,7)->dag == 19 && m.reist == 14);
	for (int dag = 20; dag <= 1000; ++dag) KREV(Morgen(m,dag,false,tap) == Nytt{});
	KREV(Innskrift(m,7)->navn == "Bo" && Innskrift(m,5)->dag == 14);
	return Last(m);
}

static void Besok(const Merke& start)
{
	const std::vector<Minne> a{{8,Baand::Venn},{5,Baand::Venn},{42,Baand::Familie},{7,Baand::Kjent}};
	const std::vector<Minne> b(a.rbegin(),a.rend());
	for (fro = 0; fro < PROSENT; ++fro)
	{
		Merke m = start, n = Last(m);
		const int svar = Forbi(m,10,true,a,fro);
		KREV(svar == Forbi(n,10,true,b,fro) && m == n && svar == (fro < 55 ? 5 : -1));
		n = Last(m); KREV(Forbi(n,10,true,a,0) == -1 && m == n);
		KREV(Forbi(n,11,true,{{5,Baand::Kjent}},fro) == (fro < 20 ? 5 : -1));
		KREV(Forbi(n,12,true,{{5,Baand::Kjent},{7,Baand::Familie}},fro) == (fro < 85 ? 7 : -1));
		KREV(Forbi(n,13,false,a,0) == -1 && Forbi(n,13,true,a,0) == -1);
		KREV(Forbi(n,5,true,a,0) == -1 && Forbi(n,14,true,{},0) == -1 && Forbi(n,15,true,{{7,Baand::Antall}},0) == -1);
		Morgen(n,1001,false,{}); KREV(Forbi(n,10,true,a,0) == 5);
	}
}

int main()
{
	const Merke start = Bolger(); Besok(start);
	fro = 0; Merke m = start;
	for (const char* tekst : {"", "2 0 0 0 0 0", "1 -1 0 0 0 0", "1 4 4 4 0 0", "1 4 3 4 0 0", "1 1 0 0 100001",
		"1 4 3 4 1 7 4 97 Bo 0", "1 4 3 4 1 7 4 2 B", "1 4 3 4 1 7 4 1 B2 0", "1 4 3 4 1 7 0 2 Bo 0",
		"1 4 3 4 1 7 5 2 Bo 0", "1 4 3 4 2 7 4 2 Bo 7 4 2 Bo 0", "1 4 3 4 1 7 4 2 Bo 1 7", "1 4 3 4 1 7 4 2 Bo 2 8 8",
		"1 4 3 4 1 7 4 2 Bo 10001", "1 1 0 0 0 1 8", "1 4 3 4 1 7 4 2 Bo 1"})
	{
		std::istringstream i(tekst); KREV(!Les(i,m) && m == start);
	}
	std::cout << sjekker << " sjekker, 0 feil\n";
}
