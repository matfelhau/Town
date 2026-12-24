#include "Slektsmakt.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::slektsmakt
{
constexpr int VERSJON = 1, MAKS = 1000000, MINSTE = 1;
struct Kilde { int Slekt::*felt; int vekt; const char* tekst; };
static constexpr Kilde KILDER[] = {
	{&Slekt::folk, 2, "Living relatives"},
	{&Slekt::hus, 4, "Houses owned"},
	{&Slekt::arbeid, 1, "Work done"},
	{&Slekt::gode, 5, "Good deeds"},
	{&Slekt::urett, -6, "Unfair treatment of others"},
};
struct Rad { Plass plass; int vekt = 0; long long rest = 0; };
static Rad Vurder(int id, const Slekt& s)
{
	Rad r; r.plass.id = id;
	for (const Kilde& k : KILDER)
	{
		Grunn g{k.tekst, std::clamp(s.*k.felt, 0, MAKS) * k.vekt}; r.vekt += g.poeng;
		for (Grunn& a : r.plass.grunner) if (!a.tekst[0] || std::abs(g.poeng) > std::abs(a.poeng)) std::swap(g, a);
	}
	r.vekt = std::max(MINSTE, r.vekt); return r;
}

std::vector<Plass> Regn(const Slekter& slekter)
{
	std::vector<Rad> r; long long sum = 0;
	for (const auto& [id, s] : slekter) if (s.folk > 0)
	{
		r.push_back(Vurder(id, s)); sum += r.back().vekt;
	}
	if (r.empty()) return {};
	const auto sterkest = [](const Rad& a, const Rad& b) { return a.vekt != b.vekt ? a.vekt > b.vekt : a.plass.id < b.plass.id; };
	std::sort(r.begin(), r.end(), sterkest);

	// Én hundredel til hver så langt det rekker. Bare den største kan gå over halvparten.
	const int grunn = r.size() <= SUM ? 1 : 0;
	int igjen = SUM - grunn * int(r.size()); auto start = r.begin();
	if (r.size() > 1 && 1LL * start->vekt * igjen > (TAK - grunn) * sum)
	{
		start->plass.andel = TAK; igjen -= TAK - grunn; sum -= start->vekt; ++start;
	}
	int rester = igjen;
	for (auto i = start; i != r.end(); ++i)
	{
		const long long teller = 1LL * i->vekt * igjen;
		i->plass.andel = grunn + int(teller / sum); rester -= i->plass.andel - grunn; i->rest = teller % sum;
	}
	// Del ut de siste hundredelene etter størst rest, med samme rangering ved lik rest.
	std::sort(start, r.end(), [&](const Rad& a, const Rad& b) { return a.rest != b.rest ? a.rest > b.rest : sterkest(a, b); });
	for (int j = 0; j < rester; ++j) ++start[j].plass.andel;
	std::sort(r.begin(), r.end(), [&](const Rad& a, const Rad& b) { return a.plass.andel != b.plass.andel ? a.plass.andel > b.plass.andel : sterkest(a, b); });
	std::vector<Plass> ut; for (const Rad& rad : r) ut.push_back(rad.plass); return ut;
}

void Skriv(std::ostream& ut, const Slekter& slekter)
{
	ut << VERSJON << ' ' << slekter.size() << ' ';
	for (const auto& [id, s] : slekter) { ut << id << ' '; for (const Kilde& k : KILDER) ut << s.*k.felt << ' '; }
}
bool Les(std::istream& inn, Slekter& slekter)
{
	int v, n; Slekter ny;
	if (!(inn >> v >> n) || v != VERSJON || n < 0 || n > MAKS) return false;
	while (n--)
	{
		int id; Slekt s;
		if (!(inn >> id) || id < 0) return false;
		for (const Kilde& k : KILDER) if (!(inn >> s.*k.felt) || s.*k.felt < 0 || s.*k.felt > MAKS) return false;
		if (!ny.emplace(id, s).second) return false;
	}
	slekter = std::move(ny); return true;
}
}
