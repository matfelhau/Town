#include "../Source/Gardsspill/Kjerne/Tale.h"
#include <iostream>
#include <limits>
#include <sstream>
using namespace gard::tale;

#define KREV(x) do { if (!(x)) { std::cerr << "Feil på linje " << __LINE__ << ": " #x "\n"; return 1; } } while (false)
int main()
{
	Tale god, svak;
	KREV(!Hor(god,2,50) && !Hold(god,-1,1,7,100,90));
	KREV(!Hold(god,5,1,7,101,90) && !Hold(god,5,1,7,50,-1));
	KREV(Hold(god,5,1,7,100,90) && Hold(svak,5,1,7,0,90));
	for (Tale* t : {&god,&svak})
	{
		KREV(!Hor(*t,1,50) && !Hor(*t,2,101) && Hor(*t,2,80) && Hor(*t,3,10));
		KREV(!Hor(*t,2,0) && !Hold(*t,5,4,8,50,50) && !Hold(*t,4,1,7,50,50));
		KREV(!Virkning(*t,4,2,7) && !Virkning(*t,5,2,8) && !Virkning(*t,5,4,7));
	}
	// Den ene skifter mening om det harde vedtaket, den andre står på sitt.
	KREV(45 + Virkning(god,5,2,7) >= 50 && 45 + Virkning(god,5,3,7) < 50);
	KREV(55 + Virkning(svak,5,2,7) < 50);
	const int ja[] = {9,6,3,0}, nei[] = {-10,-6,-3,0};
	std::stringstream fil; Skriv(fil,god); Skriv(fil,svak); Skriv(fil,{});
	Tale a,b,c = god; KREV(Les(fil,a) && Les(fil,b) && Les(fil,c) && a == god && b == svak && c == Tale{});
	for (int d = 0; d <= 3; ++d)
	{
		KREV(Virkning(a,5+d,2,7) == ja[d] && Virkning(god,5+d,2,7) == ja[d]);
		KREV(Virkning(b,5+d,2,7) == nei[d] && Virkning(svak,5+d,2,7) == nei[d]);
	}
	KREV(Hold(a,6,9,7,50,50) && a.tillit.empty() && !Virkning(a,6,2,7));
	KREV(Hor(a,2,50) && !Virkning(a,6,2,7));
	for (const auto feil : {"", "2 5 1 7 100 90 0", "1 5 1 7 100 90 1 1 50", "1 5 1 7 100 90 2 2 80 2 80",
		"1 5 1 7 100 90 10001", "1 5 1 7 100 90 1 2", "1 5 1 7 100 90 1 2 -1", "1 -1 1 7 0 0 0"})
	{
		std::istringstream inn(feil); auto kopi = god; KREV(!Les(inn,kopi) && kopi == god);
	}
	for (int hardhet = 0; hardhet <= 100; ++hardhet)
	{
		int sist = -10;
		for (int evne = 0; evne <= 100; ++evne)
		{
			Tale t; KREV(Hold(t,0,0,0,evne,hardhet) && Hor(t,1,50));
			const int n = Virkning(t,0,1,0); KREV(sist <= n && n <= 10); sist = n;
			KREV(!Virkning(t,std::numeric_limits<int>::max(),1,0));
		}
	}
	std::cout << "OK 10201 kombinasjoner, tilhørere, tre dager og lagring\n";
}
