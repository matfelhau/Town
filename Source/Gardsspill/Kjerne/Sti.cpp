#include "Sti.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::sti
{
void Kart::Gikk(int x, int y)
{
	const Rute r{x,y};
	auto i = spor.find(r);
	if (i == spor.end())
	{
		// Behold de første nye rutene i fast koordinatrekkefølge, uavhengig av hvem som gikk først.
		if (Antall() >= MAKS_RUTER)
		{
			if (nye.empty() || r > *nye.rbegin()) return;
			spor.erase(*nye.rbegin()); nye.erase(std::prev(nye.end()));
		}
		nye.insert(r); i = spor.emplace(r, Spor{}).first;
	}
	i->second.idag = std::min(MAKS_IDAG, i->second.idag + 1);
}
void Kart::Morgen(bool vinter)
{
	nye.clear();
	for (auto i = spor.begin(); i != spor.end();)
	{
		Spor& s = i->second; const int mot = std::min(MAKS_SLITASJE, s.idag * SKRITT); s.idag = 0;
		if (mot > s.slitasje) s.slitasje += (mot - s.slitasje + TREGT - 1) / TREGT;
		else if (!vinter) s.slitasje -= (s.slitasje - mot + TREGT - 1) / TREGT;
		if (s.slitasje <= 0) i = spor.erase(i); else ++i;
	}
}
Nivaa Kart::Nivaaet(int slitasje)
{
	for (int n = int(std::size(grenser)) - 1; n > 0; --n) if (slitasje >= grenser[n].fra * SKRITT) return Nivaa(n);
	return Nivaa::Ingen;
}
Nivaa Kart::Trinn(int x, int y) const { return Nivaaet(Slitt(x, y)); }
int Fart(Nivaa trinn) { return grenser[size_t(trinn) < std::size(grenser) ? size_t(trinn) : 0].prosent; }
void Skriv(std::ostream& ut, const Kart& k)
{
	ut << VERSJON << ' ' << k.Antall() << '\n';
	for (const auto& [r,s] : k.spor) ut << r.first << ' ' << r.second << ' ' << s.slitasje << ' ' << s.idag << '\n';
}
bool Les(std::istream& inn, Kart& k)
{
	int v, n;
	if (!(inn >> v >> n) || v < 1 || v > VERSJON || n < 0 || n > MAKS_RUTER) return false;
	Kart ny;
	for (int i = 0; i < n; ++i)
	{
		Rute r; Kart::Spor s; if (!(inn >> r.first >> r.second >> s.slitasje >> s.idag)) return false;
		if (v == 1) // slitasjen var alle skrittene lagt sammen, og så sto det om ruten var brukt og ny i dag
		{
			int fersk; if (!(inn >> fersk) || s.slitasje < 1 || s.slitasje > MAKS_SLITASJE / SKRITT * 4 || s.idag < 0 || s.idag > 1 || fersk < 0 || fersk > s.idag) return false;
			s.slitasje = std::min(MAKS_SLITASJE, s.slitasje * GAMMEL);
		}
		if (s.slitasje < 0 || s.slitasje > MAKS_SLITASJE || s.idag < 0 || s.idag > MAKS_IDAG || (!s.slitasje && !s.idag) || !ny.spor.emplace(r, s).second) return false;
		if (!s.slitasje) ny.nye.insert(r);
	}
	k = std::move(ny); return true;
}
}
