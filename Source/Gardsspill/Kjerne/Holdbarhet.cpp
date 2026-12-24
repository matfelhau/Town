#include "Holdbarhet.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <ostream>
#include <tuple>

namespace gard::holdbarhet
{
constexpr int UTGAVE = 1, HOLDBAR = 36, KULDEFAKTOR = 2;
constexpr int MAKS_DAGER = KULDEFAKTOR * HOLDBAR;
constexpr int MAKS_PARTIER = int(VARER) * int(Antall) * MAKS_DAGER * MAKS_DAGER; // vare, behandling, alder, kalde døgn
constexpr int DAGER[][Antall] = {
	{}, {},                  // ved og stein er ikke mat
	{3, HOLDBAR, HOLDBAR},   // fisk
	{12, HOLDBAR, HOLDBAR},  // kål
	{4, HOLDBAR, HOLDBAR},   // bær
	{}, {}, {}               // jern, kull og krystaller
};
static_assert(sizeof(DAGER) / sizeof(DAGER[0]) == VARER);

static bool Utlopt(const Parti& p, int dag)
{
	// Tell halve døgn så en vinterdag bare bruker halvparten av en sommerdag.
	return 1LL * KULDEFAKTOR * (dag - p.dag) - p.kalde >= KULDEFAKTOR * DAGER[p.vare][p.behandling];
}
static bool Gyldig(const Parti& p, int dag)
{
	return p.vare >= 0 && p.vare < VARER && p.antall > 0 && p.dag >= 1 && p.dag <= dag &&
		p.behandling >= 0 && p.behandling < Antall && p.kalde >= 0 && p.kalde <= dag - p.dag && !Utlopt(p, dag);
}

static auto Nokkel(const Parti& p) { return std::tie(p.dag, p.kalde, p.vare, p.behandling, p.torking); }
static void Inn(std::vector<Parti>& partier, Parti p)
{
	const auto i = std::lower_bound(partier.begin(), partier.end(), p, [](const Parti& a, const Parti& b) { return Nokkel(a) < Nokkel(b); });
	if (i != partier.end() && Nokkel(*i) == Nokkel(p)) i->antall += p.antall;
	else partier.insert(i, p);
}

int Legg(Lager& l, Parti p)
{
	if (!Gyldig(p, l.dag) || p.torking) return 0;
	long long n = p.antall;
	for (const auto* liste : {&l.partier, &l.stativ.partier}) for (const Parti& a : *liste) if (a.vare == p.vare) n += a.antall;
	if (n > INT_MAX) return 0;
	Inn(l.partier, p);
	return p.antall;
}

static int Ut(Lager& l, int vare, int antall, bool fersk, Torkestativ* stativ)
{
	if (antall <= 0) return 0;
	int n = 0;
	for (Parti& p : l.partier) if (p.vare == vare && (!fersk || p.behandling == Fersk))
	{
		Parti del = p; del.antall = std::min(p.antall, antall - n);
		if (stativ) Inn(stativ->partier, del);
		p.antall -= del.antall; n += del.antall;
		if (n == antall) break;
	}
	std::erase_if(l.partier, [](const Parti& p) { return p.antall == 0; });
	return n;
}

int Ta(Lager& l, int vare, int antall) { return Ut(l, vare, antall, false, nullptr); }
int Royk(Lager& l, int vare, int antall)
{
	const int n = Ut(l, vare, antall, true, nullptr);
	if (n) Inn(l.partier, {vare, n, l.dag, Roykt});
	return n;
}
int Tork(Lager& l, int vare, int antall)
{
	int ledig = std::max(0, l.stativ.plass);
	for (const Parti& p : l.stativ.partier) ledig -= p.antall;
	return Ut(l, vare, std::min(ledig, antall), true, &l.stativ);
}

std::array<int, VARER> Morgen(int aarstid, Lager& l)
{
	std::array<int, VARER> svinn{};
	if (l.dag == INT_MAX) return svinn;
	++l.dag;
	const bool vinter = aarstid == VINTER;
	for (auto* liste : {&l.partier, &l.stativ.partier})
	{
		const bool stativ = liste == &l.stativ.partier;
		for (Parti& p : *liste)
		{
			if (vinter || (!stativ && l.kjeller)) ++p.kalde;
			if (Utlopt(p, l.dag)) { svinn[p.vare] += p.antall; p.antall = 0; }
			else if (stativ && ++p.torking == TORKEDAGER)
			{
				Inn(l.partier, {p.vare, p.antall, l.dag, Torket});
				p.antall = 0;
			}
		}
		std::erase_if(*liste, [](const Parti& p) { return p.antall == 0; });
	}
	return svinn;
}

void Skriv(std::ostream& o, const Lager& l)
{
	o << UTGAVE << ' ' << l.dag << ' ' << int(l.kjeller) << ' ' << l.stativ.plass << ' ';
	for (const auto* liste : {&l.partier, &l.stativ.partier})
	{
		o << liste->size() << ' ';
		for (const auto& p : *liste) o << p.vare << ' ' << p.antall << ' ' << p.dag << ' ' << p.behandling << ' ' << p.kalde << ' ' << p.torking << ' ';
	}
}

bool Les(std::istream& i, Lager& l)
{
	int utgave = 0, kjeller = 0; Lager ny;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.dag >> kjeller >> ny.stativ.plass)) return false;
	if (ny.dag < 1 || kjeller < 0 || kjeller > 1 || ny.stativ.plass < 0) return false;
	ny.kjeller = kjeller == 1;
	std::array<long long, VARER> sum{};
	int ledig = ny.stativ.plass;
	for (auto* liste : {&ny.partier, &ny.stativ.partier})
	{
		int n = 0;
		if (!(i >> n) || n < 0 || n > MAKS_PARTIER) return false;
		for (int j = 0; j < n; ++j)
		{
			Parti p;
			if (!(i >> p.vare >> p.antall >> p.dag >> p.behandling >> p.kalde >> p.torking) || !Gyldig(p, ny.dag)) return false;
			if ((sum[p.vare] += p.antall) > INT_MAX) return false;
			if (liste == &ny.partier) { if (p.torking) return false; }
			else
			{
				if (p.antall > ledig || p.behandling != Fersk || p.torking < 0 || p.torking >= TORKEDAGER || p.torking > ny.dag - p.dag) return false;
				ledig -= p.antall;
			}
			Inn(*liste, p);
		}
	}
	l = std::move(ny);
	return true;
}
}
