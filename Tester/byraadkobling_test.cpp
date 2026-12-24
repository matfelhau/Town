// Uten argumenter to døgn. Ellers antall frø, første nummer, år og valgfritt «jobber» for faste jobber.
#include "../Source/Gardsspill/Kjerne/Byraadkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::byraadkobling;

static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream fil; Skriv(fil,m); Maaling kopi; KREV(Les(fil,kopi) && kopi == m); return kopi;
}

static void Kunnskap()
{
	Bygd g; g.Start(60,40);
	auto& v = g.utland; v.byer.resize(3); v.vet.resize(3);
	auto& b = v.byer[0]; b.lever = true; b.hus = 5; b.folk.resize(8);
	for (auto& f : b.folk) f.alder = nabo::VOKSEN;
	b.lager[nabo::Mat] = 5*b.MatPerDag();
	KREV(Kjent(g,0,{}).empty() && Egen(g,0).matdager == 5);
	b.naboer = {1,2}; v.Venn(1,0) = -60;
	KREV(Kjent(g,0,{}).size() == 1);
	v.vet[1].krigere = 99; v.byer[1].folk.resize(500); v.byer[1].lager[nabo::Mat] = 100000;
	auto kjente = Kjent(g,0,{}); KREV(kjente[0].styrke == b.Krigere() && kjente[0].tillit == -60);
	b.kjenner = true; b.tillit = 25;
	nabo::Flokk f; f.fra = 1; f.til = 0; f.aerend = nabo::Aerend::Angrep; f.gikk = 1; f.vakter = 1;
	v.flokker.push_back(f);
	Maaling m; Morgen(m,g); KREV(m.byer.at(0).husker.empty());
	g.tikk = DOGN; v.flokker[0].hjem = true; v.flokker[0].gikk = 2;
	Morgen(m,g); kjente = Kjent(g,0,m.byer.at(0));
	KREV(kjente.size() == 2 && kjente[0].by == nabo::VI && kjente[0].tillit == 25);
	KREV(kjente[1].sisteUrett == 2 && kjente[1].styrke == 1);
	auto kopi = Last(m); Morgen(kopi,g); KREV(kopi == m);
	for (const char* s : {"2 0 0","1 2 -1","1 2 1 0 0 1 0 -2 3 0 0","1 2 1 0 0 1 0 -2 1 0 1 0 1 0 0","1 2 1 0 0"})
	{
		std::istringstream inn(s); KREV(!Les(inn,kopi) && kopi == m);
	}
	g.tikk += DOGN; b.grunnlagt = g.Dag(); Morgen(m,g); KREV(m.byer.at(0).husker.empty());
}

struct Tall
{
	int plan[int(byraad::Valg::Antall)+1]{}, tur[int(nabo::Aerend::Antall)]{}, krav = 0, samme = 0, maal = 0;
	void Tell(const Maaling& m, const Bygd& g)
	{
		KREV(m.dag == g.Dag());
		for (const auto& [nr,r] : m.byer) ++plan[int(byraad::KanUtfore(r.plan) ? r.plan.hva : byraad::Valg::Antall)];
		const auto sjekk = [&](int fra, int til, byraad::Valg hva) {
			const auto i = m.byer.find(fra);
			if (i != m.byer.end() && byraad::KanUtfore(i->second.plan) && i->second.plan.hva == hva)
			{
				++samme; maal += i->second.plan.mot == til;
			}
		};
		const auto& v = g.utland;
		for (const auto& f : v.flokker) if (!f.hjem && f.fra >= 0 && f.gikk == m.dag)
		{
			++tur[int(f.aerend)];
			if (f.aerend == nabo::Aerend::Handel) sjekk(f.fra,f.til,byraad::Valg::Handle);
			if (f.aerend == nabo::Aerend::Angrep) sjekk(f.fra,f.til,byraad::Valg::Angripe);
		}
		if (v.krav.by >= 0 && v.krav.frist == m.dag+nabo::FRIST) { ++krav; sjekk(v.krav.by,nabo::VI,byraad::Valg::Kreve); }
	}
	void Vis(int d) const
	{
		std::cout << fro << " dag " << d;
		for (int n : plan) std::cout << ' ' << n;
		for (int n : tur) std::cout << ' ' << n;
		std::cout << ' ' << krav << ' ' << samme << ' ' << maal << std::endl;
	}
};

static void Jobber(Bygd& g)
{
	const auto& baal = g.ting.at(g.Alle(Slag::Baal).at(0));
	for (int y = baal.y-4; y <= baal.y+4 && g.Alle(Slag::Tomt).empty(); ++y)
		for (int x = baal.x-4; x <= baal.x+4; ++x) if (g.Bygg(Slag::Hus,x,y) >= 0) break;
	const Jobb jobb[] = {Jobb::Fiske,Jobb::Hogg,Jobb::Bygg,Jobb::Gruve};
	int nr = 0;
	for (const auto& f : g.folk) if (!f.barn) g.GiJobb(f.id,jobb[nr++ % 4]);
}

static void Spill(int dager, bool faste)
{
	Bygd g, uten, last; g.NyVerden(fro,41); uten.NyVerden(fro,41);
	if (faste) { Jobber(g); Jobber(uten); }
	Maaling m, kopi; Provespiller a,b,c; Tall tall;
	const int kontroll = std::min(dager,2*nabo::AAR);
	KREV(!g.utland.byer.empty());
	for (int d = 0; d < dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			if (!faste) a.Tikk(g,100);
			if (i+1 == DOGN) Morgen(m,g);
			g.Tikk();
			if (d < kontroll) { if (!faste) b.Tikk(uten,100); uten.Tikk(); }
			if (d >= kontroll/2 && d < kontroll)
			{
				if (!faste) c.Tikk(last,100);
				if (i+1 == DOGN) Morgen(kopi,last);
				last.Tikk();
			}
		}
		tall.Tell(m,g);
		if ((d+1)%nabo::AAR == 0 || d+1 == dager) { tall.Vis(d+1); tall = {}; }
		if (d+1 == kontroll/2 || d+1 == kontroll)
		{
			const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
			if (d+1 == kontroll/2) { KREV(last.Last(fil) && last.Lagre() == fil); c = a; kopi = Last(m); }
			else KREV(last.Lagre() == fil && Last(m) == kopi);
		}
		if (d >= kontroll/2 && d < kontroll) KREV(kopi == m);
	}
	Last(m);
}

int main(int argc, char** argv)
{
	Kunnskap();
	const int n = argc > 1 ? std::stoi(argv[1]) : 1, start = argc > 2 ? std::stoi(argv[2]) : 1, aar = argc > 3 ? std::stoi(argv[3]) : 2;
	KREV(n > 0 && n <= 10000 && start > 0 && start <= 10000 && aar > 0 && aar <= 100);
	for (int i = 0; i < n; ++i) { fro = (start+i) * 7919; Spill(argc > 1 ? aar*nabo::AAR : 2,argc > 4 && std::string(argv[4]) == "jobber"); }
}
