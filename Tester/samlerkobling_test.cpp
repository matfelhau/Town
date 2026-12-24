// Uten argumenter to døgn. Med antall frø og valgfritt første nummer to år per frø.
#include "../Source/Gardsspill/Kjerne/Samlerkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::samlerkobling;
static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil,m); Maaling kopi; KREV(Les(fil,kopi) && kopi == m); return kopi;
}

static void Grense()
{
	Bygd g; g.Start(60,40); g.NyTing(Slag::Baal,15,18);
	const int lager = g.NyTing(Slag::Lager,3,5,3,2); g.GiVarer(lager,KAAL,1);
	int barn = -1;
	for (int x : {3,9})
	{
		g.NyTing(Slag::Hus,x,13,3,2);
		const int a = g.NyFolk("Ada",x,9), b = g.NyFolk("Bo",x+1,9);
		g.Finn(a)->partner = b; g.Finn(b)->partner = a;
		barn = g.NyFolk("Ida",x,10); Folk& f = *g.Finn(barn); f.barn = true; f.alder = skole::LEKER_FRA; f.mor = a; f.far = b;
	}
	Maaling m; KREV(Last(m) == m); const auto forste = Se(m,g);
	KREV(forste.barn == 2 && forste.besok == 1 && !forste.netter);
	Maaling kopi = Last(m); KREV(Se(m,g,1) == Dagstall{} && m == kopi);
	g.tikk += DOGN; const auto neste = Se(m,g);
	KREV(neste.netter == 1 && neste.mat == 1 && g.Mat() == 1 && neste == Se(kopi,g) && kopi == m);
	m.barn.at(barn).streker = barnestrek::OPPFINNSOM;
	g.Finn(barn)->barn = false;
	livslop::Grav grav; grav.hvem.id = 100; g.graver.push_back(grav); g.Finn(barn)->far = 100;
	const int nr = int(m.samlinger.ting.size()); m.samlinger.ting.emplace(nr,samler::Funn{1,100,false});
	g.tikk += DOGN; const auto voksen = Se(m,g);
	KREV(voksen.oppfinnsomme == 1 && !m.barn.contains(barn) && voksen.arvet == 1 && m.samlinger.ting.at(nr).eier == barn);
	kopi = Last(m);
	for (const char* feil : {"2","1 -1","1 1 1 1 5 0 3 0 1 -1 -1 0 0 0 0","1 1 1 0 1 -1 -1 0 0 0 -1","1 1 1 0 1 -1 -1 0 0 0 2 1 1 0 0 1 1 0 0","1 1 1 0 1 -1 -1 0 0 0 1 1 1 1"})
	{
		std::istringstream s(feil); KREV(!Les(s,kopi) && kopi == m);
	}
}

static void Spill(int dager)
{
	Bygd g, uten, last; g.NyVerden(fro,41); uten.NyVerden(fro,41);
	Maaling m, bakst, kopi, med; Provespiller a, b, c; Dagstall sum; int bakte = 0;
	for (int dag = 0; dag < dager; ++dag)
	{
		const auto s = Se(m,g), k = Se(bakst,g,1);
		KREV(m.dag == g.Dag() && !s.kaker && k.kaker <= 1 && m.samlinger == bakst.samlinger && m.besok == bakst.besok);
		KREV(s.mat <= g.Mat() && s.mat <= gjest::MALTID && s.gaver <= s.funn && s.trodd <= s.rop);
		sum.funn += s.funn; sum.gaver += s.gaver; sum.arvet += s.arvet; sum.barn += s.barn; sum.rop += s.rop; sum.trodd += s.trodd;
		sum.oppfinnsomme += s.oppfinnsomme; sum.besok += s.besok; sum.netter += s.netter; sum.mat += s.mat; sum.hjalp += s.hjalp; sum.invitasjoner += s.invitasjoner; bakte += k.kaker;
		if (dag >= dager/2) KREV(s == Se(kopi,last) && k == Se(med,last,1) && kopi == m && med == bakst);
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); b.Tikk(uten,100); uten.Tikk();
			if (dag >= dager/2) { c.Tikk(last,100); last.Tikk(); }
		}
		if (dag+1 == dager/2 || dag+1 == dager)
		{
			const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
			if (dag+1 == dager/2) { KREV(last.Last(fil) && last.Lagre() == fil); c = a; kopi = Last(m); med = Last(bakst); }
			else KREV(last.Lagre() == fil && Last(m) == kopi && Last(bakst) == med);
		}
	}
	KREV(sum.funn == int(m.samlinger.ting.size()));
	std::cout << fro << ' ' << dager << ' ' << g.folk.size() << ' ' << sum.funn << ' ' << sum.gaver << ' ' << sum.arvet << ' ' << sum.barn << ' ' << sum.rop << ' ' << sum.trodd << ' ' << sum.oppfinnsomme << ' ' << bakte << ' ' << sum.besok << ' ' << sum.netter << ' ' << sum.mat << ' ' << sum.hjalp << ' ' << sum.invitasjoner << std::endl;
}
int main(int argc, char** argv)
{
	Grense();
	const int n = argc > 1 ? std::stoi(argv[1]) : 1, start = argc > 2 ? std::stoi(argv[2]) : 1;
	KREV(n > 0 && n <= 10000 && start > 0 && start <= 10000);
	std::cout << "frø dager folk funn gaver arv barnedager rop trodd oppfinnsomme kaker_med_bakst besøk netter mat hjalp invitasjoner\n";
	for (int i = 0; i < n; ++i) { fro = (start+i)*7919; Spill(argc > 1 ? 8*AARSDAGER : 2); }
}
