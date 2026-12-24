#include "../Source/Gardsspill/Kjerne/Avlingkobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
using namespace gard::avlingkobling;
static int fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void EnRute()
{
	Bygd g; g.Start(40,24); const int id = g.NyTing(Slag::Aaker,3,4);
	auto& t = g.ting.at(id); Forsok f;
	auto tikk = [&]{ ++g.tikk; Folg(f,g,avling::GOD_KVALITET); };
	t.saadd = 1; tikk(); t.vaat = 1; tikk();
	for (int i = 1; i < tall::MODEN; ++i) tikk();
	KREV(avling::Moden(f.jord.at(id).planter[0]) && f.sum[0].mat == 0);
	t.vaat = t.saadd = 0; tikk(); tikk();
	KREV(f.sum[0].mat == tall::GIR_KAAL && f.sum[0].arbeid == 3*tall::ARBEID_JORD);
	std::stringstream s; Skriv(s,f); Forsok kopi; KREV(Les(s,kopi) && f == kopi);
	std::istringstream feil("77 0 0"); KREV(!Les(feil,kopi) && f == kopi);
}

static void Spill(int dager)
{
	Bygd g,uten,last; g.NyVerden(fro); uten.NyVerden(fro);
	Provespiller a,b,c; Forsok f,kopi;
	for (int d = 1; d <= dager; ++d)
	{
		for (int i = 0; i < DOGN; ++i)
		{
			a.Tikk(g,100); g.Tikk(); Folg(f,g,0);
			b.Tikk(uten,100); uten.Tikk();
			if (d > dager/2) { c.Tikk(last,100); last.Tikk(); Folg(kopi,last,0); }
		}
		const auto l = g.Lagre(); KREV(uten.Lagre() == l);
		if (d == dager/2)
		{
			std::stringstream s; Skriv(s,f);
			KREV(last.Last(l) && Les(s,kopi)); c = a;
		}
		if (d >= dager/2) KREV(kopi == f && last.Lagre() == l);
	}
	for (int i = 0; i < avling::ANTALL; ++i)
	{
		const auto& u = f.sum[i]; KREV(u.mat >= 0 && u.arbeid >= 0 && u.arbeid%tall::ARBEID_JORD == 0);
		std::cout << fro << ' ' << avling::SLAG[i].navn << ' ' << u.mat << ' ' << u.arbeid/tall::ARBEID_JORD << ' '
			<< (u.arbeid ? double(u.mat)*NATT*100/u.arbeid : 0) << '\n';
	}
}
int main(int argc, char** argv)
{
	const int antall = argc > 1 ? std::atoi(argv[1]) : 1, fra = argc > 2 ? std::atoi(argv[2]) : 1;
	if (antall < 1 || fra < 1 || antall > 1000 || fra > 10000) return 2;
	EnRute(); std::cout << "fro slag mat jobber matPerArbeidsdag\n";
	for (int i = fra; i < fra+antall; ++i) { fro = i*7919; Spill(argc > 1 ? 8*AARSDAGER : 2); }
}
