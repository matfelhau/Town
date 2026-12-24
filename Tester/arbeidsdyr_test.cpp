#include "../Source/Gardsspill/Kjerne/Arbeidsdyr.h"
#include <iostream>
#include <sstream>

using namespace gard::arbeidsdyr;
#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << '\n'; return 1; } } while (false)

int main()
{
	Dyr hund{Art::Hund, 10}, hest{Art::Hest, 20};
	Lass lass{20};
	Dyr ukjent{Art::Antall};
	KREV(!Morgen(ukjent, 3) && !Folg(ukjent, 7) && !Trekk(ukjent, lass, Underlag::Vei));
	KREV(!Morgen(hund, 0) && !Folg(hund, 7));
	KREV(!Morgen(hest, 2) && !Trekk(hest, lass, Underlag::Vei));
	KREV(Morgen(hund, 1) == 1 && Morgen(hest, 3) == 3);
	KREV(!Folg(hest, 7) && !Trekk(hund, lass, Underlag::Vei));
	KREV(!Folg(hund, 0) && Folg(hund, 7) && !Folg(hund, 7));
	int vei = Trekk(hest, lass, Underlag::Vei);
	KREV(vei > 0 && lass.framme == vei && lass.igjen == 20 - vei);
	std::stringstream fil;
	Skriv(fil, hund); Skriv(fil, hest);
	Dyr a{}, b{};
	KREV(Les(fil, a) && Les(fil, b) && a == hund && b == hest);
	for (auto t : {"2 0 0 0 0 0", "1 2 0 0 0 0", "1 0 20 7 0 0", "1 0 -1 0 0 0", "1 1 0"})
	{
		std::istringstream feil(t);
		KREV(!Les(feil, a) && a == hund);
	}
	Lass kopi = lass;
	for (int dag = 0; dag < 200; ++dag)
	{
		KREV(!Trekk(b, kopi, Underlag::Vei) && !Folg(a, 7));
		for (Dyr* d : {&a, &hund, &b, &hest}) { Hvil(*d); Morgen(*d, 3); }
		KREV(!Folg(a, 8) && Folg(a, 7) == !Gammelt(a));
		KREV(Folg(hund, 7) == !Gammelt(hund) && a == hund);
		int skog = Trekk(b, kopi, Underlag::Skog);
		if (!dag) KREV(skog > 0 && skog < vei);
		KREV(skog == Trekk(hest, lass, Underlag::Skog) && b == hest);
		KREV(lass.igjen == kopi.igjen && lass.framme == kopi.framme && lass.igjen + lass.framme == 20);
	}
	KREV(Gammelt(hund) && Gammelt(hest) && lass.igjen == 0 && lass.framme == 20);
	Lass nytt{3};
	KREV(!Trekk(hest, nytt, Underlag::Vei));
	for (int n = 0; n <= 100; ++n)
	{
		Dyr trekkdyr{Art::Hest, 20};
		Morgen(trekkdyr, 3);
		Lass last{n};
		for (int tur = 0; tur < 40; ++tur)
		{
			Hvil(trekkdyr);
			int levert = Trekk(trekkdyr, last, Underlag::Skog);
			KREV(!Trekk(trekkdyr, last, Underlag::Vei));
			KREV(levert >= 0 && last.igjen >= 0 && last.igjen + last.framme == n);
		}
		KREV(last.framme == n);
	}
	for (auto t : {"1 -1 0 0 0 0", "1 0 181 0 0 0", "1 1 121 0 0 0", "1 1 6 -1 0 0",
		"1 1 6 0 -1 0", "1 1 6 0 2 0", "1 1 6 1 0 -1", "1 1 6 1 0 2",
		"1 1 5 1 0 0", "1 1 6 0 0 1", "1 0 11 0 1 1"})
	{
		std::istringstream feil(t);
		KREV(!Les(feil, a) && a == hund);
	}
	std::istringstream grenser("1 0 0 0 0 0\n1 1 6 1 1 1\n1 0 180 0 1 0\n1 1 120 0 0 0");
	Dyr dyr;
	KREV(Les(grenser, dyr) && dyr.alder == 0 && !dyr.mett && !dyr.sliten);
	KREV(Les(grenser, dyr) && dyr.sliten && dyr.mett && dyr.folger == 1);
	KREV(Les(grenser, dyr) && Gammelt(dyr) && Morgen(dyr, 3) == 3 && dyr.alder == 180);
	KREV(Les(grenser, dyr) && Gammelt(dyr) && Morgen(dyr, 1) == 1 && dyr.alder == 120);
	Dyr valp{Art::Hund, 4}, fole{Art::Hest, 10};
	Lass lite{1};
	KREV(Morgen(valp, 1) && !Folg(valp, 1) && Morgen(valp, 1) && Folg(valp, 1));
	KREV(Morgen(fole, 3) && !Trekk(fole, lite, Underlag::Vei));
	KREV(Morgen(fole, 3) && Trekk(fole, lite, Underlag::Vei) == 1 && lite.framme == 1);
	std::cout << "101 lass, 200 morgener, vei " << vei << "\n";
}
