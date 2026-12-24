#include "../Source/Gardsspill/Kjerne/Bryllup.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::bryllup;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static gard::familie::Person Folk(int id, int mor = -1)
{
	gard::familie::Person f; f.id = id; f.mor = mor; f.alder = 30; return f;
}
static void Grenser()
{
	By by{{Folk(1),Folk(0),Folk(2,0)}, {}, {},12,false};
	const Plan par{1,0,1}, siste{1,0,INT_MAX};
	KREV(Avtal(by,1,0,0,0) == par && Avtal(by,1,0,INT_MAX-1,0) == siste);
	KREV(Gjester(by,Plan{1,2,1}) == std::vector<int>{0});
	for (int id : {0,1})
	{
		Plan p = par; by.sorg = {id};
		KREV(Morgen(p,by,1) == 0 && p == par);
		by.sorg.clear(); KREV(Morgen(p,by,2) == 3 && p == Plan{});
	}
	std::istringstream inn("1 1 0 0 1 1 0 -1 1 1 -1 2");
	Plan p; const Plan straks{1,0,0};
	KREV(Les(inn,p) && p == straks && Morgen(p,by,0) == 3);
	KREV(Les(inn,p) && p == Plan{} && Les(inn,p) && p == Plan{});
}

int main()
{
	Grenser();
	By by{{Folk(0,5),Folk(1,2),Folk(3,5),Folk(2),Folk(4),Folk(6,7)},{Folk(5,8),Folk(7,8)}, {},100,false};
	KREV(Avtal(by,0,0,1,0) == Plan{} && Avtal(by,0,5,1,0) == Plan{});
	for (auto [a,b] : {std::pair{0,3},{1,2},{0,6}})
	{
		KREV(Avtal(by,a,b,1,0) == Plan{});
		Plan p{a,b,1}; KREV(Morgen(p,by,1) == 0 && p == Plan{});
	}
	for (int i : {0,1})
	{
		By endret = by;
		auto& f = endret.her[i]; f.barn = true;
		Plan p = Avtal(by,0,1,0,0);
		KREV(Avtal(endret,0,1,0,0) == Plan{} && Morgen(p,endret,1) == 0 && p == Plan{});
		f.barn = false; f.partner = 4;
		p = Avtal(by,0,1,0,0);
		KREV(Avtal(endret,0,1,0,0) == Plan{} && Morgen(p,endret,1) == 0 && p == Plan{});
		endret.her.erase(endret.her.begin()+i);
		p = Avtal(by,0,1,0,0); KREV(Morgen(p,endret,1) == 0 && p == Plan{});
	}

	for (unsigned fro = 0; fro < 100; ++fro)
	{
		By dal = by;
		Plan p = Avtal(dal,0,1,10,fro);
		KREV(p == Avtal(dal,0,1,10,fro) && p.dag == 11 + int(fro%3));
		const auto gjester = Gjester(dal,p);
		KREV(gjester == std::vector<int>({2,3,6}) && Mat(gjester) == 5);
		KREV(Morgen(p,dal,p.dag-1) == 0);
		int dag = p.dag; dal.sultevinter = true;
		for (int i = 0; i < 12; ++i) KREV(Morgen(p,dal,dag++) == 0);
		std::stringstream s; Skriv(s,p); Plan kopi; KREV(Les(s,kopi) && kopi == p);
		dal.sultevinter = false;
		for (int id : {0,1,2,3,6})
		{
			dal.sorg = {id}; KREV(Morgen(p,dal,dag) == 0 && Morgen(kopi,dal,dag) == 0); ++dag;
		}
		dal.sorg = {4}; dal.mat = 22;
		KREV(Morgen(p,dal,dag) == 0 && Morgen(kopi,dal,dag) == 0); ++dal.mat; ++dag;
		const int brukt = Morgen(p,dal,dag);
		KREV(brukt == 5 && Morgen(kopi,dal,dag) == brukt && p == Plan{} && kopi == p);
		dal.mat -= brukt; KREV(dal.mat == 18 && Morgen(p,dal,dag) == 0);
	}
	KREV(Avtal(by,0,1,INT_MAX,1) == Plan{});
	Plan p{0,1,2}; std::istringstream s("1 0 0 1 1 -8 1 2 2 0 1 3");
	KREV(Les(s,p) && p == Plan{} && Les(s,p) && p == Plan{} && !Les(s,p));
	std::cout << "Bryllup OK\n";
}
