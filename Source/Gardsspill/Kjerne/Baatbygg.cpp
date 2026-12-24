#include "Baatbygg.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>
#include <set>
#include <utility>

namespace gard::baatbygg
{
constexpr int UTGAVE = 1, HEL = 100;
constexpr const char* NAVN[] = {"Gull", "Tern", "Otter", "Seal", "Puffin", "Heron", "Swan", "Osprey"};

static bool Finnes(int slag) { return slag >= 0 && slag < int(std::size(BAATER)); }
bool Klar(const Verft& v) { return Finnes(v.paaLand.slag) && v.paaLand.ved == BAATER[v.paaLand.slag].ved; }

bool Start(Verft& v, int slag)
{
	Skrog& s = v.paaLand;
	if (!Finnes(slag) || (s.slag != -1 && (!s.pause || s.slag != slag))) return false;
	s.slag = slag; s.pause = false;
	return true;
}

bool Stopp(Verft& v)
{
	Skrog& s = v.paaLand;
	if (s.slag < 0 || s.pause || Klar(v)) return false;
	s.pause = true;
	return true;
}

Brukt Bygg(Verft& v, int ved, int arbeid)
{
	Skrog& s = v.paaLand;
	if (!Finnes(s.slag) || s.pause || ved <= 0 || arbeid <= 0) return {};
	const Slag& b = BAATER[s.slag];
	const int n = std::min(ved, b.ved - s.ved);
	const int gjort = std::min(arbeid, n * b.arbeidPerVed - s.arbeid);
	s.arbeid += gjort;
	const int bord = s.arbeid / b.arbeidPerVed;
	s.ved += bord; s.arbeid %= b.arbeidPerVed;
	return {bord, gjort};
}

int Sjosett(Verft& v, seilas::Flaate& f, uint32_t slump)
{
	if (!Klar(v) || f.neste <= 0 || f.neste == INT_MAX || f.baater.count(f.neste) || v.slag.count(f.neste)) return -1;
	std::set<std::string> tatt;
	for (const auto& [id, b] : f.baater) tatt.insert(b.navn);
	const std::string grunn = NAVN[slump % std::size(NAVN)];
	std::string navn = grunn;
	for (size_t n = 2; tatt.count(navn); ++n) navn = grunn + "-" + std::to_string(n);
	const int nr = f.NyBaat(navn);
	v.slag.emplace(nr, v.paaLand.slag); v.paaLand = {};
	return nr;
}

void Morgen(Verft& v, const seilas::Flaate& f)
{
	std::erase_if(v.slag, [&](const auto& b) { return !f.baater.count(b.first); });
}

Brukt Lapp(const Verft& v, seilas::Flaate& f, int nr, int ved, int arbeid)
{
	const auto s = v.slag.find(nr); const auto i = f.baater.find(nr);
	if (s == v.slag.end() || !Finnes(s->second) || i == f.baater.end() || i->second.ute || ved <= 0 || arbeid <= 0) return {};
	const Slag& b = BAATER[s->second];
	const int mangler = HEL - i->second.stand;
	const int n = std::min({ved, arbeid / b.arbeidPerLapp, (mangler + b.lappPerVed - 1) / b.lappPerVed});
	if (!n) return {};
	f.Lapp(nr, n * b.lappPerVed);
	return {n, n * b.arbeidPerLapp};
}

void Skriv(std::ostream& o, const Verft& v)
{
	const auto& s = v.paaLand;
	o << UTGAVE << ' ' << s.slag << ' ' << s.ved << ' ' << s.arbeid << ' ' << s.pause << ' ' << v.slag.size() << ' ';
	for (auto [nr, slag] : v.slag) o << nr << ' ' << slag << ' ';
}

bool Les(std::istream& i, Verft& v, const seilas::Flaate& f)
{
	Verft ny; Skrog& s = ny.paaLand; int utgave = 0, n = 0;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> s.slag >> s.ved >> s.arbeid >> s.pause >> n) || n < 0 || size_t(n) > f.baater.size()) return false;
	if (s != Skrog{})
	{
		if (!Finnes(s.slag) || s.ved < 0 || s.arbeid < 0) return false;
		const Slag& b = BAATER[s.slag];
		if (s.ved > b.ved || s.arbeid >= b.arbeidPerVed || (Klar(ny) && (s.arbeid || s.pause))) return false;
	}
	std::set<std::string> navn;
	for (const auto& [id, b] : f.baater) if (b.navn.empty() || !navn.insert(b.navn).second) return false;
	while (n--)
	{
		int nr = 0, slag = 0;
		if (!(i >> nr >> slag) || !f.baater.count(nr) || !Finnes(slag) || !ny.slag.emplace(nr, slag).second) return false;
	}
	v = std::move(ny);
	return true;
}
}
