#include "../Source/Gardsspill/Kjerne/Husbygg.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
using namespace gard::husbygg;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", dag " << dag << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

int main()
{
	int bygget = 0, avvist = 0;
	for (int fro = 1; fro <= 4000; ++fro)
	{
		std::mt19937 r(fro);
		Hus h = fro%2 ? Nytt(r()) : Gammelt();
		h.slitt = int(r()%(HELT+1));
		std::array deler{Del::RomHoyre,Del::RomVenstre,Del::Etasje,Del::Puss,Del::Stein,Del::Reparasjon};
		int dag = 0;
		for (int runde = 0; runde < 2; ++runde)
		{
			std::shuffle(deler.begin(),deler.end(),r);
			for (Del d : deler)
			{
				++dag;
				const Hus foer = h; const Kost pris = Koster(h,d);
				if (Hindring(h,d) != Feil::Ingen)
				{
					KREV(!Start(h,d) && h == foer);
					KREV(!Bygg(h,pris.arbeid,dag) && h == foer);
					++avvist; continue;
				}
				KREV(pris.arbeid > 1 && pris.ved+pris.stein > 0 && pris.stein >= 0 && pris.ved >= 0);
				KREV(Start(h,d) && h.igjen == pris.arbeid);
				KREV(!Bygg(h,pris.arbeid-1,dag) && h.igjen == 1);
				const Hus nesten = h;
				for (Del annen : deler)
					KREV(Hindring(h,annen) == Feil::Opptatt && !Start(h,annen) && h == nesten);
				std::stringstream s; Skriv(s,h); Hus kopi; KREV(Les(s,kopi) && kopi == h);
				KREV(Koster(h,d) == pris && Bygg(h,1,dag) && Bygg(kopi,1,dag) && kopi == h);
				KREV(!Bygg(h,1,dag) && h == kopi && Hindring(h,d) != Feil::Ingen);
				++bygget;

				const bool rom = d == Del::RomHoyre || d == Del::RomVenstre, opp = d == Del::Etasje;
				KREV(Senger(h) >= Senger(foer) && Storrelse(h) >= Storrelse(foer));
				KREV(Senger(h) == Senger(foer)+(rom ? SENGER_ROM : opp ? SENGER_ETASJE : 0));
				KREV(Storrelse(h) == Storrelse(foer)+(rom ? STOR_ROM : opp ? STOR_ETASJE : 0));
				KREV((rom || opp) ? VedPerNatt(h) >= VedPerNatt(foer) : VedPerNatt(h) <= VedPerNatt(foer));
				KREV(Koster(h,Del::RomHoyre) == Koster(h,Del::RomVenstre));
				if (rom || opp) for (Del vegg : {Del::Puss,Del::Stein,Del::Reparasjon})
				{
					const auto a = Koster(foer,vegg), b = Koster(h,vegg);
					KREV(b.ved >= a.ved && b.stein >= a.stein && b.arbeid >= a.arbeid);
				}
				if (d == Del::Puss || d == Del::Stein) for (Del ny : {Del::RomHoyre,Del::Etasje})
				{
					const auto a = Koster(foer,ny), b = Koster(h,ny);
					// Stein kan spare ved sammenlignet med puss.
					KREV(b.arbeid > a.arbeid && b.stein >= a.stein && b.ved+b.stein >= a.ved+a.stein);
				}
			}
		}
		KREV(h.venstre && h.hoyre && h.etasje && h.vegg == Vegg::Stein && h.slitt < SLITT);
	}
	std::cout << bygget << " ferdige, " << avvist << " avvist\n";
}
