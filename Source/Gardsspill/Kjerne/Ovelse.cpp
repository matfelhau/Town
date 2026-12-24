#include "Ovelse.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::ovelse
{
static bool Gyldig(const Tropp& folk)
{
	return !folk.empty() && folk.size() <= MAKS_LAG && folk.begin()->first > 0;
}

int Ov(Lag& l, const Tropp& folk, int ledig)
{
	if (!Gyldig(folk) || folk.size() < 2) return 0;
	const int pris = int(folk.size())*ARBEID_PER_PERSON;
	if (ledig < pris) return 0;
	bool fremgang = false;
	for (auto a = folk.begin(); a != folk.end(); ++a)
		for (auto b = std::next(a); b != folk.end(); ++b)
		{
			int& n = l.sammen[{a->first,b->first}];
			if (n < MAKS_OKTER) { ++n; fremgang = true; }
		}
	return fremgang ? pris : 0;
}

void Velg(Lag& l, const Tropp& folk)
{
	l.kaptein = 0;
	l.falt = false;
	if (!Gyldig(folk)) return;
	int best = 0;
	for (auto [id,tillit] : folk)
		if (tillit > best) { best = tillit; l.kaptein = id; }
}

void Fall(Lag& l, int person)
{
	if (person > 0 && l.kaptein == person) { l.kaptein = 0; l.falt = true; }
}

int Mot(const Lag& l, const Tropp& folk)
{
	if (!Gyldig(folk)) return 0;
	int antall = 0, sum = 0;
	for (auto a = folk.begin(); a != folk.end(); ++a)
		for (auto b = std::next(a); b != folk.end(); ++b)
		{
			++antall;
			auto i = l.sammen.find({a->first,b->first});
			if (i != l.sammen.end()) sum += i->second;
		}
	const int ledelse = l.falt ? -TAP : (folk.contains(l.kaptein) ? MED_KAPTEIN : 0);
	return GRUNNMOT + ledelse + PER_OKT*sum/std::max(1,antall);
}

void Skriv(std::ostream& o, const Lag& l)
{
	o << UTGAVE << ' ' << l.kaptein << ' ' << int(l.falt) << ' ' << l.sammen.size() << '\n';
	for (const auto& [par,n] : l.sammen) o << par.first << ' ' << par.second << ' ' << n << '\n';
}

bool Les(std::istream& i, Lag& l)
{
	Lag ny;
	int v, falt, antall;
	if (!(i >> v >> ny.kaptein >> falt >> antall) || v != UTGAVE || ny.kaptein < 0 ||
		falt < 0 || falt > 1 || (falt && ny.kaptein) || antall < 0) return false;
	ny.falt = falt != 0;
	for (int j = 0; j < antall; ++j)
	{
		int a, b, n;
		if (!(i >> a >> b >> n) || a <= 0 || b <= a || n <= 0 || n > MAKS_OKTER ||
			!ny.sammen.emplace(std::pair{a,b},n).second) return false;
	}
	l = std::move(ny);
	return true;
}
}
