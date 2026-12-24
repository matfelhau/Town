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
	Spor& s = i->second; s.brukt = true; s.slitasje = std::min(MAKS_SLITASJE, s.slitasje + 1);
}
void Kart::Morgen()
{
	nye.clear();
	for (auto i = spor.begin(); i != spor.end();)
	{
		Spor& s = i->second;
		if (!s.brukt) s.slitasje -= TILBAKE;
		s.brukt = false;
		if (s.slitasje <= 0) i = spor.erase(i); else ++i;
	}
}
Nivaa Kart::Trinn(int x, int y) const
{
	auto i = spor.find({x,y});
	if (i != spor.end()) for (int n = int(std::size(grenser)) - 1; n > 0; --n)
		if (i->second.slitasje >= grenser[n].fra) return Nivaa(n);
	return Nivaa::Ingen;
}
int Fart(Nivaa trinn) { return grenser[size_t(trinn) < std::size(grenser) ? size_t(trinn) : 0].prosent; }
void Skriv(std::ostream& ut, const Kart& k)
{
	ut << VERSJON << ' ' << k.Antall() << '\n';
	for (const auto& [r,s] : k.spor) ut << r.first << ' ' << r.second << ' ' << s.slitasje << ' ' << int(s.brukt) << ' ' << k.nye.count(r) << '\n';
}
bool Les(std::istream& inn, Kart& k)
{
	int v, n;
	if (!(inn >> v >> n) || v != VERSJON || n < 0 || n > MAKS_RUTER) return false;
	Kart ny;
	for (int i = 0; i < n; ++i)
	{
		Rute r; int s, brukt, fersk;
		if (!(inn >> r.first >> r.second >> s >> brukt >> fersk) || s < 1 || s > MAKS_SLITASJE || brukt < 0 || brukt > 1 || fersk < 0 || fersk > brukt) return false;
		if (!ny.spor.emplace(r, Kart::Spor{s, brukt != 0}).second) return false;
		if (fersk) ny.nye.insert(r);
	}
	k = std::move(ny); return true;
}
}
