#include "Tidevann.h"
#include <istream>
#include <ostream>

namespace gard::tidevann
{
bool Lavvann(int tikk) { return tikk%PERIODE >= LAVT; }
bool TilFots(Sted sted, int tikk)
{
	return sted == Sted::Strand || (sted == Sted::Fjaere && Lavvann(tikk));
}
bool KanSeile(bool stor, int tikk) { return !stor || !Lavvann(tikk); }

void EtterStorm(Strand& s, int nummer, unsigned slump)
{
	if (nummer <= s.sisteStorm) return;
	s.sisteStorm = nummer;
	int antall = 1 + int(slump%PLASSER);
	slump /= PLASSER;
	for (auto& p : s.plass) if (p == Funn::Tom)
	{
		p = DRIVGODS[slump%std::size(DRIVGODS)];
		slump /= std::size(DRIVGODS);
		if (!--antall) break;
	}
}

Funn Sank(Strand& s, int plass)
{
	if (plass < 0 || plass >= PLASSER) return Funn::Tom;
	const auto funn = s.plass[plass];
	s.plass[plass] = Funn::Tom;
	return funn;
}

void Skriv(std::ostream& o, const Strand& s)
{
	o << UTGAVE << ' ' << s.sisteStorm;
	for (auto p : s.plass) o << ' ' << int(p);
	o << '\n';
}

bool Les(std::istream& i, Strand& s)
{
	int v, n;
	Strand ny;
	if (!(i >> v >> ny.sisteStorm) || v != UTGAVE || ny.sisteStorm < 0) return false;
	for (auto& p : ny.plass)
	{
		if (!(i >> n) || n < 0 || n > int(Funn::Ukjent)) return false;
		p = Funn(n);
	}
	s = ny;
	return true;
}
}
