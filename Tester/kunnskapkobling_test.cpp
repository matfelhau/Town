#include "../Source/Gardsspill/Kjerne/Kunnskapkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::kunnskapkobling;
static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Kilder()
{
	Bygd g; g.Start(30,20);
	const int j = int(person::Fag::Hogg);
	Forsok f;
	auto& m = f.fag[1][j];
	Folk p; p.id = 1; p.person.topp[j] = NIVAA[1]-1; g.folk.push_back(p);
	Morgen(f,g); KREV(!m.kjent && !m.borte);
	g.folk[0].person.topp[j] = NIVAA[1];
	Morgen(f,g); KREV(m.alene == 1 && !m.borte);
	g.ferder.emplace_back(); g.ferder.back().folk.swap(g.folk);
	Morgen(f,g); KREV(m.alene == 2 && !m.borte);
	p.id = 2; p.person.topp[j] = NIVAA[1]; g.folk.push_back(p);
	Morgen(f,g); KREV(m.kjent == 3 && m.alene == 2 && !m.borte);
	g.ferder.clear(); Morgen(f,g); KREV(m.alene == 3 && !m.borte);
	g.folk.front().id = 3; Morgen(f,g); KREV(m.alene == 4 && !m.borte);
	g.folk.clear(); Morgen(f,g); Morgen(f,g);
	KREV(m.borte == 1 && m.kjent == 5 && m.kilde.mestere.empty());
	g.folk.push_back(p); Morgen(f,g); KREV(m.alene == 5 && m.borte == 1);
	for (auto tekst : {"2 0 3 15","1 -1 3 15","1 1 3 15 0 1 0 0","1 1 3 15 1 1 0 2 1 1"})
	{
		Forsok kopi = f; std::istringstream s(tekst); KREV(!Les(s,kopi) && kopi == f);
	}
}

static void Spill(int dager)
{
	Bygd g,uten,last; g.NyVerden(fro); uten.NyVerden(fro);
	Provespiller a,b,c; Forsok f,kopi;
	for (int d = 1; d <= dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk();
			b.Tikk(uten,100); uten.Tikk();
			if (d > dager/2) { c.Tikk(last,100); last.Tikk(); }
		}
		Morgen(f,g);
		for (size_t n = 0; n < f.fag.size(); ++n)
			for (int j = 1; j < person::FAG; ++j)
			{
				std::set<int> ventet;
				for (const Folk* p : uten.AlleFolk()) if (p->person.topp[j] >= NIVAA[n]) ventet.insert(p->id);
				KREV(ventet == f.fag[n][j].kilde.mestere);
			}
		if (d > dager/2) Morgen(kopi,last);
		const auto l = g.Lagre(); KREV(uten.Lagre() == l);
		if (d == dager/2)
		{
			std::stringstream s; Skriv(s,f);
			KREV(last.Last(l) && Les(s,kopi)); c = a;
		}
		if (d >= dager/2) KREV(kopi == f && last.Lagre() == l);
		KREV(f.dager == d);
	}
	for (size_t n = 0; n < f.fag.size(); ++n)
		for (int j = 1; j < person::FAG; ++j)
		{
			const auto& m = f.fag[n][j];
			KREV(m.alene <= m.kjent && m.kjent + m.borte <= dager);
			if (m.kjent) std::cout << fro << ' ' << NIVAA[n] << ' ' << person::Fagnavn(person::Fag(j)) << ' '
				<< m.kjent << ' ' << m.alene << ' ' << m.borte << '\n';
		}
}
int main(int argc, char** argv)
{
	const int antall = argc > 1 ? std::atoi(argv[1]) : 1, fra = argc > 2 ? std::atoi(argv[2]) : 1;
	if (antall < 1 || fra < 1 || antall > 100 || fra > 10000) return 2;
	Kilder();
	for (int i = fra; i < fra+antall; ++i) { fro = i*7919; Spill(argc > 1 ? 8*AARSDAGER : 2); }
}
