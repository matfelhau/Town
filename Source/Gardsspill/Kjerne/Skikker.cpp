#include "Skikker.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <utility>

namespace gard::skikker
{
constexpr int UTGAVE = 1;
static bool Gyldig(Hendelse h) { return int(h) >= 0 && int(h) < int(std::size(REGLER)); }

static bool Samme(const Skikk& k, Hendelse h, int dag)
{
	return k.grunn == h && (!REGLER[int(h)].flereDatoer || (dag - k.start) % AAR == 0);
}

void Morgen(Skikker& s, int dag)
{
	if (dag <= s.dag) return;
	s.dag = dag;
	std::erase_if(s.liste, [dag](const Skikk& k) { return dag - k.sist >= MINNETID; });
}

void Merk(Skikker& s, Hendelse h)
{
	if (s.dag < 1 || !Gyldig(h)) return;
	const auto gammel = std::find_if(s.liste.begin(), s.liste.end(), [&](const Skikk& k) { return Samme(k, h, s.dag); });
	int start = s.dag;
	if (gammel != s.liste.end())
	{
		if (gammel->sist == s.dag) return;
		start = gammel->start;
		s.liste.erase(gammel);
	}
	if (s.liste.size() == MAKS) s.liste.erase(s.liste.begin());
	s.liste.push_back({h, start, s.dag});
}

std::vector<Skikk> Idag(const Skikker& s)
{
	std::vector<Skikk> ut;
	for (const Skikk& k : s.liste)
	{
		const int siden = s.dag - k.start;
		const int etter = REGLER[int(k.grunn)].etter;
		if (siden >= etter && (siden - etter) % AAR == 0) ut.push_back(k);
	}
	return ut;
}

void Skriv(std::ostream& o, const Skikker& s)
{
	o << UTGAVE << ' ' << s.dag << ' ' << s.liste.size() << ' ';
	for (const Skikk& k : s.liste) o << int(k.grunn) << ' ' << k.start << ' ' << k.sist << ' ';
}

bool Les(std::istream& i, Skikker& s)
{
	Skikker ny; int utgave = 0, n = 0;
	if (!(i >> utgave >> ny.dag >> n) || utgave != UTGAVE || ny.dag < 0 || n < 0 || n > MAKS) return false;
	while (n--)
	{
		int h = 0; Skikk k;
		if (!(i >> h >> k.start >> k.sist) || !Gyldig(Hendelse(h)) || k.start < 1 || k.sist < k.start || k.sist > ny.dag || ny.dag - k.sist >= MINNETID) return false;
		k.grunn = Hendelse(h);
		if (!Samme(k, k.grunn, k.sist) || (!ny.liste.empty() && ny.liste.back().sist > k.sist)) return false;
		for (const auto& annen : ny.liste) if (Samme(annen, k.grunn, k.start)) return false;
		ny.liste.push_back(k);
	}
	s = std::move(ny);
	return true;
}
}
