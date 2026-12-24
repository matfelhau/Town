#include "Utpost.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::utpost
{
constexpr int VERSJON = 1;

static bool Gyldig(const Lag& lag)
{
	if (lag.empty() || lag.size() > MAKS_FOLK) return false;
	for (int nr : lag) if (nr <= 0 || std::count(lag.begin(), lag.end(), nr) != 1) return false;
	return true;
}

bool Start(Post& p, const Lag& lag)
{
	if (!p.folk.empty() || !Gyldig(lag)) return false;
	p.folk = lag;
	return true;
}

static int Plass(const Post& p, Vare vare, int antall)
{
	if (p.folk.empty() || vare < 0 || vare >= VARER || antall <= 0) return 0;
	return std::min(antall, INT_MAX - p.varer[vare]);
}

Sending SendMat(Post& p, Vare vare, int antall, std::uint32_t slump)
{
	if (std::find(std::begin(MAT), std::end(MAT), vare) == std::end(MAT)) return {};
	const int sendt = Plass(p, vare, antall);
	const int tapt = slump % 100 < TAP_PROSENT ? sendt - sendt / TAP_DELER : 0;
	p.varer[vare] += sendt - tapt;
	return {sendt, sendt - tapt, tapt};
}

int Lever(Post& p, Vare vare, int antall)
{
	const int n = Plass(p, vare, antall);
	if (n) p.varer[vare] += n;
	return n;
}

static int Ta(Post& p, Vare vare, int antall)
{
	if (p.folk.empty() || vare < 0 || vare >= VARER || antall <= 0) return 0;
	const int n = std::min(antall, p.varer[vare]);
	p.varer[vare] -= n;
	return n;
}

int SendHjem(Post& p, Vare vare, int antall) { return Ta(p, vare, antall); }

static int Behov(const Lag& lag) { return int(lag.size()) * MAALTIDER; }
static long long Mat(const Post& p)
{
	long long n = 0;
	for (Vare v : MAT) n += p.varer[v];
	return n;
}

Rapport Morgen(Post& p, bool serFremmede, const Lag& avloesere)
{
	Rapport r;
	if (p.folk.empty()) return r;
	r.fremmede = serFremmede;
	int trenger = Behov(p.folk);
	if (Mat(p) >= trenger)
	{
		for (Vare v : MAT)
		{
			r.spist[v] = Ta(p, v, trenger);
			trenger -= r.spist[v];
		}
		++p.dager;
		if (p.dager < BYTTE && Mat(p) > 0) return r;
	}
	r.hjem = p.folk;
	bool bytt = p.dager == BYTTE && Gyldig(avloesere) && Mat(p) >= Behov(avloesere);
	if (bytt) for (int nr : p.folk) if (std::find(avloesere.begin(), avloesere.end(), nr) != avloesere.end()) bytt = false;
	if (bytt) { p.folk = avloesere; p.dager = 0; }
	else { r.medHjem = p.varer; p = {}; }
	return r;
}

void Skriv(std::ostream& o, const Post& p)
{
	o << VERSJON << ' ' << p.dager << ' ' << p.folk.size() << ' ';
	for (int nr : p.folk) o << nr << ' ';
	for (int n : p.varer) o << n << ' ';
}

bool Les(std::istream& i, Post& p)
{
	int versjon = 0, n = 0; Post ny;
	if (!(i >> versjon) || versjon != VERSJON || !(i >> ny.dager >> n) || ny.dager < 0 || ny.dager >= BYTTE || n < 0 || n > MAKS_FOLK) return false;
	ny.folk.resize(n);
	for (int& nr : ny.folk) if (!(i >> nr)) return false;
	for (int& antall : ny.varer) if (!(i >> antall) || antall < 0) return false;
	if (n ? !Gyldig(ny.folk) : ny != Post{}) return false;
	p = ny;
	return true;
}
}
