#include "../Source/Gardsspill/Kjerne/Smie.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
using namespace gard::smie;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", steg " << steg << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

int main()
{
	int arvet = 0, lappet = 0, knekt = 0, smeltet = 0;
	for (int fro = 1; fro <= 100; ++fro)
	{
		Smie s; std::mt19937 r(fro);
		std::set<int> laget, finnes;
		std::vector<int> folk{1,2,3,4,5}; int neste = 6;
		for (int steg = 1; steg <= 500; ++steg)
		{
			const int i = int(r()%folk.size()), id = folk[i];
			const auto jobb = [&](Bestilling b){
				KREV(Bestill(s,b));
				const auto u = Smi(s,{0,"A",STOE_HENDER},0,{100,100,100,0},steg,r());
				KREV(u.gjort && s.ko.empty()); return u.redskap;
			};
			if (finnes.size() < 8)
			{
				const int ny = jobb({Bestilling::Smi,Slag::Hakke,id});
				KREV(ny >= 0 && laget.insert(ny).second && finnes.insert(ny).second);
				KREV(Gi(s,ny,id,"B"));
			}
			else
			{
				auto& t = s.ting[r()%s.ting.size()]; const int nr = t.id;
				switch (r()%6)
				{
				case 0: KREV(Gi(s,nr,id,"B")); break;
				case 1: KREV(Gi(s,nr,-1,"") && t.eier == -1); break;
				case 2:
				{
					const int til = r()%2 ? folk[(i+1)%folk.size()] : -1;
					arvet += int(Borte(s,id,til,"C").size()); folk[i] = neste++;
					break;
				}
				case 3:
					if (KanLappes(t))
					{
						const int liv = t.liv;
						KREV(jobb({Bestilling::Lapp,t.slag,-1,nr}) == nr && s.Finn(nr)->liv > liv);
						++lappet;
					}
					break;
				case 4:
					if (t.Brukket())
					{
						jobb({Bestilling::Smelt,t.slag,-1,nr}); KREV(finnes.erase(nr) == 1); ++smeltet;
					}
					break;
				case 5:
					if (t.Brukket()) break;
					KREV(Gi(s,nr,id,"B"));
					for (int igjen = int(r()%2000)+1; igjen > 0; --igjen)
					{
						const int liv = t.liv;
						const bool brakk = Bruk(s,id,Fag::Gruve,r());
						KREV(t.liv < liv && brakk == t.Brukket());
						if (brakk) { ++knekt; break; }
					}
				}
			}
			std::set<int> sett, eiere; int jern = s.tapt+s.skrap;
			for (const auto& t : s.ting)
			{
				KREV(sett.insert(t.id).second);
				jern += t.jern;
				if (t.eier < 0) continue;
				KREV(eiere.insert(t.eier).second);
				KREV(std::find(folk.begin(),folk.end(),t.eier) != folk.end());
			}
			KREV(sett == finnes && jern == s.inn);
			if (steg%50 == 0)
			{
				std::stringstream ut; Skriv(ut,s); Smie kopi;
				KREV(Les(ut,kopi) && kopi == s); s = kopi;
			}
		}
	}
	std::cout << arvet << " arv, " << lappet << " lappet, " << knekt << " knekt, " << smeltet << " smeltet\n";
	return !arvet || !lappet || !knekt || !smeltet;
}
