#include "../Source/Gardsspill/Kjerne/Tyverikobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>

using namespace gard;
using namespace gard::tyverikobling;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static Maaling Last(const Maaling& m)
{
	std::stringstream s; Skriv(s,m); Maaling ny; KREV(Les(s,ny) && ny == m); return ny;
}

static void SisteFisk()
{
	Bygd g; g.NyDal(17); Maaling m;
	for (auto& f : g.folk) f.sult = tall::SULT_SPISER-1;
	for (Vare v : {FISK,KAAL,BAER}) Juks::Ta(g,v,g.Antall(v));
	KREV(Juks::Gi(g,FISK,1) == 1);
	for (int d = 1; d <= 3; ++d)
	{
		g.tikk = (d-1)*DOGN;
		const auto fil = g.Lagre(); int tatt = 0;
		for (const Rad& r : Morgen(m,g)) if (r.tatt.antall)
		{
			KREV(r.tatt.grunn == tyveri::Grunn::Sult && r.tatt.vare == FISK && r.id == m.folk.begin()->first);
			tatt += r.tatt.antall;
		}
		KREV(tatt == (d == 3) && Morgen(m,g).empty() && Last(m) == m && g.Lagre() == fil);
	}
	for (const char* feil : {"","0 0 0","1 -1 0","1 0 1","1 2 -1","1 1 100001","1 1 1 1","1 2 1 0"})
	{
		auto kopi = m; std::istringstream s(feil); KREV(!Les(s,kopi) && kopi == m);
	}
}

static void Start(Bygd& g, int fro)
{
	g.NyVerden(fro,41); g.vanskelighet = Vanskelighet::Hard;
	const auto b = g.ting.at(g.Alle(Slag::Baal).at(0));
	for (int y = b.y-4; y <= b.y+4 && g.Alle(Slag::Tomt).empty(); ++y)
		for (int x = b.x-4; x <= b.x+4; ++x) if (g.Bygg(Slag::Hus,x,y) >= 0) break;
	const Jobb jobb[] = {Jobb::Fiske,Jobb::Hogg,Jobb::Bygg,Jobb::Gruve};
	int n = 0; for (const auto& f : g.folk) if (!f.barn) g.GiJobb(f.id,jobb[n++ % 4]);
}

static void Dogn(Bygd& g, bool barna, bool familier)
{
	if (familier)
	{
		if (g.Dag() == 2 || g.Dag() == 3) Provespiller{}.Sett(g,Slag::Hus);
		for (const auto& f : g.folk) if (!f.barn && !f.gammel && (f.jobb == Jobb::Ingen ||
			(f.jobb == Jobb::Gruve && g.Antall(STEIN) >= 30) || (f.jobb == Jobb::Bygg && g.Alle(Slag::Hus).size() >= 3)))
			g.GiJobb(f.id,Provespiller::Med(g,Jobb::Hogg) < 2 && Provespiller::Med(g,Jobb::Fiske) >= 3 ? Jobb::Hogg : Jobb::Fiske);
	}
	// Velg før døgnskiftet, så det kommer med i den nye morgenens meninger.
	const bool vinter = g.Tid(g.Dag()+1) == Aarstid::Vinter;
	const bool synlig = g.Matbod().barn || g.porsjon.valg == rasjon::Porsjon::BarnaForst; // Rasjonflate.cpp
	const auto valg = barna && vinter && synlig ? rasjon::Porsjon::BarnaForst : rasjon::Porsjon::Full;
	if (valg != g.porsjon.valg) g.VelgPorsjon(valg);
	for (int i = 0; i < DOGN; ++i) g.Tikk();
}

static void Spill(int fro, bool barna, int dager, bool familier)
{
	Bygd g, uten, last; Start(g,fro); Start(uten,fro);
	Maaling m, kopi; int sult = 0, urett = 0, lest = 0, vinter = 0, prioritet = 0, tok = 0;
	for (int d = 1; d <= dager; ++d)
	{
		Dogn(g,barna,familier); Dogn(uten,barna,familier);
		if (d > dager/2) { Dogn(last,barna,familier); Morgen(kopi,last); }
		const bool kaldt = g.Tid() == Aarstid::Vinter; vinter += kaldt; prioritet += g.porsjon.valg == rasjon::Porsjon::BarnaForst;
		const bool barnHer = std::any_of(g.folk.begin(),g.folk.end(),[](const Folk& f) { return f.barn; });
		for (const Rad& r : Morgen(m,g))
		{
			++lest; sult += r.liv.sult; urett += r.liv.urett; KREV(!r.liv.gjeld);
			if (!r.tatt.antall) continue;
			KREV(r.tatt.til == r.id && r.tatt.antall == 1 && r.tatt.grunn != tyveri::Grunn::Gjeld);
			std::cout << "tatt " << fro << ' ' << barna << ' ' << g.Dag() << ' ' << kaldt << ' ' << r.id << ' ' << int(r.tatt.grunn) << ' ' << int(r.tatt.vare) << ' ' << barnHer << ' ' << g.Finn(r.id)->navn << '\n'; ++tok;
		}
		if (d > dager/2) KREV(kopi == m);
		if (d == dager/2 || d == dager)
		{
			const auto fil = g.Lagre(); KREV(uten.Lagre() == fil);
			if (d == dager/2) { KREV(last.Last(fil) && last.Lagre() == fil); kopi = Last(m); }
			else KREV(last.Lagre() == fil && Last(m) == kopi);
		}
	}
	std::cout << "sum " << fro << ' ' << barna << ' ' << dager << ' ' << vinter << ' ' << prioritet << ' ' << lest << ' ' << sult << ' ' << urett << ' ' << tok << std::endl;
}

int main(int argc, char** argv)
{
	SisteFisk();
	const int n = argc > 1 ? std::stoi(argv[1]) : 1, start = argc > 2 ? std::stoi(argv[2]) : 1;
	KREV(n > 0 && n <= 10000 && start > 0 && start <= 10000);
	// Samme frø og jobber med begge rasjonsvalg. Uten argumenter bare en kort kontroll.
	const bool familier = argc < 4 || std::string(argv[3]) != "lite";
	for (int i = start; i < start+n; ++i) for (bool barna : {false,true}) Spill(7919*i,barna,argc > 1 ? 5*4*AARSDAGER : 2,familier);
}
