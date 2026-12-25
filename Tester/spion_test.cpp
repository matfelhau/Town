#include "../Source/Gardsspill/Kjerne/Spion.h"
#include <climits>
#include <iostream>
#include <sstream>

using namespace gard::spion;
constexpr Liv HJEM{2, 1, true, true}, BY{2, 3, true, true};
constexpr Nytt SANT{4, 32};
#define SJEKK(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)

static bool Last(const Besok& b, Besok& kopi)
{
	std::stringstream s; Skriv(s, b); return Les(s, kopi) && b == kopi;
}

int main()
{
	for (auto feil : {"1 0 -1 2 1 0", "1 0 1 -1 1 0", "1 0 1 2 -1 0", "1 0 1 2 1 -1", "1 0 1 2 0 2"})
	{
		Besok uendret;
		std::istringstream i(feil);
		SJEKK(!Les(i, uendret) && uendret == Besok{});
	}
	Besok tom;
	for (auto liv : {Liv{-1, 0, true, true}, Liv{0, -1, true, true}})
		SJEKK(!Ankom(tom, 0, 0, 1, 1, true, liv) && tom == Besok{});
	SJEKK(!Ankom(tom, -1, 0, 1, 1, true, BY));
	SJEKK(!Ankom(tom, 0, -1, 1, 1, true, BY));
	SJEKK(!Ankom(tom, 0, 1, -1, 1, true, BY));
	SJEKK(!Ankom(tom, 0, 0, 1, 0, true, BY));
	SJEKK(Meld(tom, 1, BY, SANT, 0) == Kveld{} && tom == Besok{});
	for (int hjem : {0, 1})
	{
		Besok ny, kopi;
		SJEKK(Ankom(ny, 0, hjem, 1-hjem, 1, true, {1, 0, true, true}) && Last(ny, kopi));
		SJEKK(Meld(ny, 1, BY, {1, -1}, 0) == Kveld{} && ny == kopi);
		SJEKK(Meld(ny, 1, {0, 0, true, true}, {1, 0}, 0).avslort && ny.rolle == Rolle::Avslort);
		SJEKK(Last(ny, kopi));
	}
	Besok dobbel;
	SJEKK(Ankom(dobbel, 0, 0, 1, 1, true, HJEM));
	SJEKK(Meld(dobbel, 1, BY, SANT, 0).avslort);
	SJEKK(Meld(dobbel, 2, BY, {1, 3}, 0).svar == Nytt{});

	Besok b, kopi;
	SJEKK(Last(b, kopi));
	SJEKK(!Ankom(b, 7, 2, 2, 4, true, HJEM));
	for (Liv liv : {BY, Liv{2, 1, false, true}, Liv{1, 1, true, true}})
	{
		Besok gjest;
		SJEKK(Ankom(gjest, 7, 2, 3, 4, true, liv) && gjest.rolle == Rolle::Gjest);
		auto k = Meld(gjest, 4, liv, SANT, 0);
		SJEKK(k.spor && !k.sendt && !k.avslort);
	}
	SJEKK(Ankom(b, 7, 2, 3, 4, false, HJEM) && b.rolle == Rolle::Gjest);
	SJEKK(!Meld(b, 4, {2, 1, true, false}, SANT, 0).spor);
	b = {};
	SJEKK(Ankom(b, 7, 2, 3, 4, true, HJEM) && b.rolle == Rolle::Speider);
	SJEKK(!Ankom(b, 8, 2, 3, 5, false, BY));
	SJEKK(Meld(b, 3, BY, SANT, 0) == Kveld{} && Meld(b, 4, BY, {-1, 0}, 0) == Kveld{});
	auto uten = b, mange = b;
	SJEKK(Meld(uten, 4, BY, {0, 2}, 0).sendt);
	SJEKK(Meld(mange, 4, BY, {INT_MAX, 2}, 75).sendt);
	SJEKK(Meld(mange, 5, BY, {INT_MAX, 2}, 74).avslort);
	int avslort = 0;
	for (unsigned fro = 0; fro < 100; ++fro)
	{
		Besok a = b, tro = b;
		SJEKK(Last(a, kopi));
		auto k = Meld(a, 4, BY, SANT, fro);
		SJEKK(k.spor && k == Meld(kopi, 4, BY, SANT, fro) && a == kopi);
		SJEKK(Meld(a, 4, BY, SANT, 99) == Kveld{} && a == kopi);
		if (fro >= 20)
		{
			SJEKK(!k.avslort && k.sendt && k.svar == SANT && a.rolle == Rolle::Speider);
			continue;
		}
		++avslort;
		SJEKK(k.avslort && !k.sendt && a.rolle == Rolle::Dobbel);
		SJEKK(Meld(tro, 4, HJEM, SANT, fro).avslort && tro.rolle == Rolle::Avslort);
		SJEKK(Meld(tro, 5, BY, SANT, 99) == Kveld{});
		SJEKK(Last(a, kopi));
		int dag = 5;
		for (auto sant : {SANT, Nytt{0, 0}, Nytt{INT_MAX, INT_MAX}})
		{
			auto svar = Meld(a, dag, BY, sant, fro);
			SJEKK(svar == Meld(kopi, dag, BY, sant, fro) && a == kopi);
			SJEKK(svar.sendt && !svar.avslort && svar.svar.vakter != sant.vakter && svar.svar.lager != sant.lager);
			SJEKK(svar.svar.vakter >= 0 && svar.svar.lager >= 0);
			++dag;
		}
	}
	SJEKK(avslort == 20);
	for (auto feil : {"2 7 2 3 4 1", "1 7 2 2 4 1", "1 7 2 3 4 4", "1 7 2 3 0 3", "1 7 2 3", "1 -1 2 3 4 1"})
	{
		auto gammel = b;
		std::istringstream i(feil);
		SJEKK(!Les(i, b) && b == gammel);
	}
	std::cout << "Spion OK, " << avslort << " av 100 avslørt med fire vakter\n";
}
