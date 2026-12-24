#include "../Source/Gardsspill/Kjerne/Vaktlagkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <sstream>

using namespace gard;
using namespace gard::vaktlagkobling;
static int fro;
#define KREV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #__VA_ARGS__ "\n"; std::exit(1); } } while (false)

static Forsok Last(const Forsok& f)
{
	std::stringstream s;
	Skriv(s,f);
	Forsok kopi;
	KREV(Les(s,kopi) && f == kopi);
	return kopi;
}

static void Skifte()
{
	Bygd g;
	g.Start(40,30);
	for (int j = 0; j < 4; ++j) g.NyFolk("Vakt",10+j,10);
	for (auto& p : g.folk) p.jobb = Jobb::Vakt;
	g.folk[0].partner = g.folk[1].id;
	g.folk[1].partner = g.folk[0].id;
	g.tikk = NATT;
	Forsok f = Last({});
	KREV(Folg(f,g) && f.lag.kjent && f.lag.vakt.size() == 2);
	const auto foer = Last(f);
	KREV(!Folg(f,g) && f == foer);
	g.tikk += DOGN;
	KREV(Folg(f,g) && f.lag.blir.empty() && f.lag.rolige == 1);
	KREV(f.lag.vakt == std::vector<int>{g.folk[2].id,g.folk[3].id});
	g.folk[0].barn = true;
	g.folk[1].jobb = Jobb::Bygg;
	g.ulver.sist = g.Dag();
	g.tikk += DOGN;
	KREV(Folg(f,g) && f.lag.blir.size() == 2 && !f.lag.rolige);
	g.folk.pop_back();
	g.tikk += DOGN;
	KREV(Folg(f,g) && f.lag.vakt == std::vector<int>{g.folk[2].id});
	g.folk.clear();
	g.tikk += DOGN;
	KREV(Folg(f,g) && f.lag.vakt.empty());
	for (auto tekst : {"2 0","1 -1","1 1 1","1 0 1 1 0 0 1 0 1"})
	{
		std::istringstream fil(tekst);
		auto kopi = f;
		KREV(!Les(fil,kopi) && kopi == f);
	}
}

struct Teller
{
	int tom = 0, alene = 0, kjente = 0, utenAvloser = 0;
	std::map<std::pair<int,int>,int> par;
	void Tell(const vaktlag::Lag& l)
	{
		utenAvloser += !l.blir.empty();
		kjente += l.kjent;
		if (l.vakt.empty()) ++tom;
		else if (l.vakt.size() == 1) ++alene;
		else { KREV(l.vakt.size() == 2 && l.vakt[0] != l.vakt[1]); ++par[std::minmax(l.vakt[0],l.vakt[1])]; }
	}
	void Vis(const char* navn, int dager) const
	{
		int sum = tom + alene;
		std::cout << fro << ' ' << navn << ' ' << tom << ' ' << alene << ' ' << kjente << ' ' << utenAvloser;
		for (auto [p,n] : par) { sum += n; std::cout << ' ' << p.first << '+' << p.second << '=' << n; }
		KREV(sum == dager);
		std::cout << std::endl;
	}
};

static void Spill(int dager)
{
	Bygd g, uten, last;
	g.NyVerden(fro); uten.NyVerden(fro);
	Provespiller a, b, c;
	Forsok fast, dugnad, x, y;
	Teller vakt, alle;
	for (int d = 1; d <= dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk();
			if (Folg(fast,g)) vakt.Tell(fast.lag);
			if (Folg(dugnad,g,true)) alle.Tell(dugnad.lag);
			b.Tikk(uten,100); uten.Tikk();
			if (d > dager/2)
			{
				c.Tikk(last,100); last.Tikk();
				Folg(x,last); Folg(y,last,true);
			}
		}
		const auto fil = g.Lagre();
		KREV(uten.Lagre() == fil);
		if (d == dager/2)
		{
			KREV(last.Last(fil)); c = a; x = Last(fast); y = Last(dugnad);
		}
		if (d >= dager/2) KREV(last.Lagre() == fil && x == fast && y == dugnad);
	}
	vakt.Vis("vakt",dager); alle.Vis("dugnad",dager);
}

int main(int argc, char** argv)
{
	const int n = argc > 1 ? std::atoi(argv[1]) : 1;
	if (n < 1 || n > 100) return 2;
	Skifte();
	std::cout << "fro valg tom alene kjente utenAvloser par=netter\n";
	for (int j = 1; j <= n; ++j) { fro = j*7919; Spill(argc > 1 ? 8*AARSDAGER : 2); }
}
