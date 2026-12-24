// ryktekobling_test [første frø] [antall] [0 begge, 1 liten eller 2 stor]
// Med argumenter prøves den vanlige dalen i to år. Begge størrelser måles etter sju døgn.
#include "../Source/Gardsspill/Kjerne/Ryktekobling.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace gard;
using namespace gard::ryktekobling;
#define KREV(x) do { if (!(x)) throw std::runtime_error("Linje " + std::to_string(__LINE__) + ": " #x); } while (false)
constexpr int UKE = 7;

static Bok Last(const Bok& b)
{
	std::stringstream fil; Skriv(fil,b); Bok lest;
	KREV(Les(fil,lest) && lest == b); return lest;
}

static void Kontroll()
{
	Bygd g; g.NyDal(1);
	auto& a = g.folk.at(0); auto& b = g.folk.at(1); auto& c = g.folk.at(2);
	const auto& baal = g.ting.at(g.Alle(Slag::Baal).at(0));
	for (auto& f : g.folk) { f.x = baal.x+1; f.y = baal.y; }
	auto prat = [](Folk& x, Folk& y) { x.pratet.insert(y.id); y.pratet.insert(x.id); };
	prat(b,c);
	Bok bok; KREV(!Start(g,bok,-1,1,0) && Start(g,bok,b.id,1,0));
	prat(a,b); ++g.tikk;
	const auto n = EtterTikk(g,bok);
	KREV(n.forsok == 1 && n.vedBaal == 1 && n.horte == 1 && !rykte::Finn(bok.historie,c.id));
	KREV(EtterTikk(g,bok) == Nytt{});
	auto lest = Last(bok); ++g.tikk; KREV(EtterTikk(g,lest) == Nytt{});
	g.tikk += DOGN; b.pratet.clear(); a.pratet.clear(); c.pratet.clear(); prat(b,c);
	KREV(EtterTikk(g,lest).forsok == 1);
	for (auto tekst : {"2 1 1 0 1 0","1 -1 0 0 1 0","1 1 1 2 1 2 1 2 1 0","1 0 0 1 1"})
	{
		auto kopi = bok; std::istringstream inn(tekst); KREV(!Les(inn,kopi) && kopi == bok);
	}
}

static void Spill(int fro, bool stor, int dager)
{
	Bygd g, uten, last;
	for (Bygd* dal : {&g,&uten}) { if (stor) Juks::Lag(*dal,Juks::Oppsett::Stor,fro,0); else dal->NyDal(fro); }
	Bok b, lest;
	KREV(Start(g,b,g.folk.front().id,1,uint32_t(fro)*7919u));
	const auto fra = g.folk.size();
	int forsok = 0, baal = 0, nye = 0;
	const int slutt = dager*DOGN;
	for (int t = 1; t <= slutt; ++t)
	{
		g.Tikk(); uten.Tikk();
		const auto n = EtterTikk(g,b); forsok += n.forsok; baal += n.vedBaal; nye += n.horte;
		g.hendelser.clear(); uten.hendelser.clear();
		if (t > slutt/2)
		{
			last.Tikk(); KREV(EtterTikk(last,lest) == n); last.hendelser.clear();
		}
		if (t == slutt/2) { KREV(last.Last(g.Lagre())); lest = Last(b); }
		if (t % DOGN) continue;
		const auto fasit = g.Lagre(); KREV(fasit == uten.Lagre());
		if (t >= slutt/2) KREV(last.Lagre() == fasit && lest == b);
		if (t == UKE*DOGN)
		{
			int her = 0, ledd = 0;
			for (const Folk& f : g.folk) her += rykte::Finn(b.historie,f.id) != nullptr;
			for (const auto& o : b.historie.hort)
			{
				int d = 0; for (auto* p = &o; p->fra >= 0; p = rykte::Finn(b.historie,p->fra)) ++d;
				ledd = std::max(ledd,d);
			}
			KREV(nye+1 == int(b.historie.hort.size()));
			std::cout << fro << (stor ? " stor " : " liten ") << fra << " " << g.folk.size() << " " << forsok << " " << baal
				<< " " << nye << " " << her << " " << ledd << std::endl;
		}
	}
}

int main(int argc, char** argv)
{
	try
	{
		Kontroll();
		const int fra = argc > 1 ? std::stoi(argv[1]) : 1, antall = argc > 2 ? std::stoi(argv[2]) : 1, valg = argc > 3 ? std::stoi(argv[3]) : 0;
		KREV(fra >= 0 && fra < 1000000 && antall > 0 && antall <= 10 && valg >= 0 && valg <= 2);
		std::cout << "Frø bygd start slutt forsøk vedBål nye hørtHer lengsteKjede\n";
		for (int i = fra; i < fra+antall; ++i)
		{
			if (valg != 2) Spill(i,false,argc > 1 ? 2*4*AARSDAGER : UKE);
			if (valg != 1) Spill(i,true,UKE);
		}
		std::cout << "OK med og uten kobling og etter lasting\n";
	}
	catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
