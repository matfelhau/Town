#include "../Source/Gardsspill/Kjerne/Isolasjon.h"
#include <iostream>
#include <sstream>

using namespace gard::isolasjon;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)

int main()
{
	const Person stille[] = {{-1, -1, -1}}, ute[] = {{1, 1, 1}}, begge[] = {{1, 1, 1}, {-1, -1, -1}};
	Hus a, b, c;
	PROV(Morgen(a, true, stille, 50) == Valg::Stengt);
	PROV(Morgen(b, true, ute, 50) == Valg::Aapent);
	PROV(Morgen(c, true, begge, GRUNN - 1) == Valg::Stengt);
	PROV(Morgen(b, true, stille, 0) == Valg::Aapent);
	PROV(Mat(b, 3, 1, 9) == Maaltid{1, 0, 2});
	for (int behov = 0; behov <= 20; ++behov)
		for (int eget = 0; eget <= 20; ++eget)
			for (int nabo = 0; nabo <= 20; ++nabo)
			{
				auto m = Mat(a, behov, eget, nabo);
				PROV(m.hjemme == (eget < behov ? eget : behov));
				PROV(m.paaTrappen >= 0 && m.paaTrappen <= nabo);
				PROV(m.mangler == (behov > eget + nabo ? behov - eget - nabo : 0));
				PROV(m.hjemme + m.paaTrappen + m.mangler == behov);
			}
	PROV(Mat(a, 2, -1, -1) == Maaltid{0, 0, 2});

	Skap fullt;
	fullt.fill(2);
	for (int p = 0; p < ANTALL; ++p)
	{
		Skap eneste{};
		eneste[p] = 1;
		int feil = 0;
		for (int s = 0; s < PROSENT; ++s)
		{
			PROV(Stell(p, false, fullt, s) == Kur{p, 1, -1});
			PROV(Stell(p, true, eneste, s) == Kur{p, 1, -1});
			PROV(Stell(p, true, {}, s) == Kur{});
			Kur k = Stell(p, true, fullt, s);
			PROV(k == Stell(p, true, fullt, s));
			PROV(k.brukt == 1 && k.urt >= 0 && k.urt < ANTALL);
			PROV(k.netter == (k.urt == p ? -1 : 1));
			if (k.urt != p) ++feil;
		}
		PROV(feil == FEIL);
	}
	PROV(Stell(ANTALL, true, fullt, 0) == Kur{});

	for (int s = 0; s < PROSENT; ++s)
	{
		Hus hus, kopi;
		auto valg = Morgen(hus, true, begge, s);
		PROV(valg == Morgen(kopi, true, begge, s));
		PROV(valg == (s < GRUNN ? Valg::Stengt : Valg::Aapent));
		std::stringstream fil;
		Skriv(fil, hus);
		Hus lest;
		PROV(Les(fil, lest));
		PROV(Morgen(lest, true, ute, 99) == valg);
		PROV(Mat(lest, 4, 1, 3) == Mat(hus, 4, 1, 3));
		PROV(Morgen(lest, false, ute, 99) == Valg::Frisk);
		PROV(Morgen(lest, true, ute, 99) == Valg::Aapent);
	}
	std::istringstream ukjent("999 0"), kortFil("1"), stor("1 999"), liten("1 -1");
	PROV(!Les(ukjent, a) && !Les(kortFil, a) && a.valg == Valg::Stengt);
	PROV(Les(stor, a) && a.valg == Valg::Stengt);
	PROV(Les(liten, a) && a.valg == Valg::Frisk);
	std::cout << "OK: 9261 måltider, 100 frø, " << ANTALL << " urter og lagring.\n";
}
