#include "Tap226.h"
#include "Juks.h"
#include "Provespiller.h"
#include <cstdlib>
#include <iostream>

using namespace gard;

static void Sjekk(const Bygd& g, int fro)
{
	using namespace tap226;
	auto krev = [&](bool ok, int v) {
		if (!ok) { std::cerr << "Avvik ved frø " << fro << ", dag " << g.Dag() << ", vare " << v << '\n'; std::exit(1); }
	};
	for (int v = 0; v < VARER; ++v)
	{
		krev(Juks::Avvik(g,Vare(v)) == 0,v);
		long long tap = tap226::tall.sum[Ran][v]+tap226::tall.sum[Ulver][v]+tap226::tall.sum[Rotter][v]+tap226::tall.sum[Brann][v];
		krev(tap == g.teller.tapt[v] && tap226::tall.sum[Salg][v] == g.teller.solgt[v],v);
		if (v != VED && v != FISK && v != KAAL && v != BAER) continue;
		long long sum = 0;
		for (const auto& rad : tap226::tall.sum) sum += rad[v];
		krev(sum == g.brukt[v],v);
	}
	krev(g.villmark.bod.Stemmer(),-1);
}

// Tving begge farer på samme tikk slik at vi også prøver skillet mellom dem i år uten brann.
static void Kontroll()
{
	tap226::tall = {};
	Bygd g;
	g.Start(40,30); g.vanskelighet = Vanskelighet::Hard;
	g.NyTing(Slag::Baal,20,15);
	g.NyFolk("Bo",18,17); g.NyFolk("Ada",19,17);
	for (int j = 0; j < 2; ++j)
	{
		const int id = g.NyTing(Slag::Lager,12,10+4*j,3,2);
		g.GiVarer(id,KAAL,j ? 20 : 100); g.GiVarer(id,VED,j ? 100 : 40);
	}
	g.tikk = (8*AARSDAGER-g.Vinterdager())*DOGN+vinterfare::SKJER-1;
	g.farer.f[int(vinterfare::Slag::Rotter)] = {g.Dag(),g.Dag()+2};
	g.farer.f[int(vinterfare::Slag::Brann)] = {g.Dag(),g.Dag()};
	g.Tikk();
	Sjekk(g,0);
	const auto& sum = tap226::tall.sum;
	if (sum[tap226::Rotter][KAAL] != 72 || sum[tap226::Brann][KAAL] != 6 || sum[tap226::Brann][VED] != 75)
	{
		std::cerr << "Feil i fordelingen av tap mellom rotter og brann\n";
		std::exit(1);
	}
}

static void Spill(int fro, int dager)
{
	tap226::tall = {};
	Bygd g;
	g.NyVerden(fro,5);
	Provespiller spiller;
	Sjekk(g,fro);
	for (int d = 0; d < dager; ++d)
	{
		for (int t = 0; t < DOGN; ++t) { spiller.Tikk(g,100); g.Tikk(); }
		Sjekk(g,fro);
	}
	for (bool ved : {false,true})
	{
		const auto sum = [ved](const auto& rad) { return ved ? rad[VED] : rad[FISK]+rad[KAAL]+rad[BAER]; };
		std::cout << fro << (ved ? " ved " : " mat ") << sum(g.laget) << ' ' << sum(g.brukt);
		for (const auto& rad : tap226::tall.sum) std::cout << ' ' << sum(rad);
		std::cout << std::endl;
	}
	const auto& b = g.villmark.bod;
	long long laget = 0, spist = 0, raatnet = 0, brukt = 0;
	for (int j = 0; j < villvarer::SLAG; ++j) if (villvarer::Om(villvarer::Slag(j)).metthet > 0)
	{
		laget += b.laget[j]; spist += b.spist[j]; raatnet += b.raatnet[j]; brukt += b.brukt[j];
	}
	std::cout << fro << " villmat " << laget << ' ' << spist << ' ' << raatnet << ' ' << brukt << std::endl;
}

int main(int argc, char** argv)
{
	const int n = argc > 1 ? std::atoi(argv[1]) : 1;
	if (n < 1 || n > 10) return 2;
	Kontroll();
	std::cout << "fro vare laget brukt spist varme ingenPlass gruve smie bygg solgt sendt ran fakkel ulver rotter brann\n";
	std::cout << "fro villmat laget spist raatnet brukt\n";
	for (int j = 1; j <= n; ++j) Spill(j,argc > 1 ? 20*AARSDAGER : 2);
}
