#include "../Source/Gardsspill/Kjerne/Barnestrek.h"
#include <iostream>
#include <sstream>

using namespace gard::barnestrek;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; return 1; } } while (false)

int main()
{
	Barn b, nabo;
	for (int n = 0; n < 2; ++n) KREV(EtterBakst(b, 0, 5).trodd);
	std::stringstream lagret;
	Skriv(lagret, b);
	Barn lest;
	KREV(Les(lagret, lest) && lest == b);
	KREV(EtterBakst(nabo, 0, 5).trodd);
	KREV(!Oppfinnsom(b));
	for (int n = 2; n < OPPFINNSOM; ++n)
	{
		auto svar = EtterBakst(b, 0, 5);
		KREV(svar.sprell == Sprell::Ulv && !svar.trodd && svar.brukt == 0);
		KREV(svar == EtterBakst(lest, 0, 5) && b == lest);
	}
	KREV(Oppfinnsom(b));
	for (auto tekst : {"2 1 2", "1 1", "1 -1 0", "1 3 5", "1 2 1", "1 0 6"})
	{
		std::istringstream feil(tekst);
		KREV(!Les(feil, lest) && lest == b);
	}
	int funnet = 0, skjult = 0, rop = 0;
	for (uint32_t fro = 0; fro < 10000; ++fro)
	{
		Barn a, kopi, tom;
		int laget = 1, brukt = 0, lager = laget;
		for (int gang = 0; gang < 2; ++gang)
		{
			auto s = EtterBakst(a, lager, fro);
			KREV(s == EtterBakst(kopi, lager, fro) && a == kopi);
			KREV(s.brukt == int(s.sprell == Sprell::Kake));
			if (s.sprell == Sprell::Kake)
			{
				--lager;
				if (s.avslort) ++funnet; else ++skjult;
			}
			if (s.sprell == Sprell::Ulv) ++rop;
			brukt += s.brukt;
			KREV(lager >= 0 && lager == laget - brukt);
			auto uten = EtterBakst(tom, -gang, fro);
			KREV(!uten.brukt && uten.sprell != Sprell::Kake);
		}
	}
	// Ingen helsetilstand kan endres. Hele utfallet er spor, tillit og brukt mat.
	KREV(funnet && skjult && rop);
	std::cout << funnet << " med spor, " << skjult << " uten spor, " << rop << " rop\n";
}
