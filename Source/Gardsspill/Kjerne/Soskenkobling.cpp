#include "Soskenkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::sosken
{
constexpr int UTGAVE = 1;
enum class Slekt { Ingen, Hele, Halve, Uvisst };

static Slekt Baand(const familie::Person& a, const familie::Person& b)
{
	if (!Sosken(a, b)) return Slekt::Ingen;
	if (a.mor < 0 || b.mor < 0 || a.far < 0 || b.far < 0 || a.mor == a.far || b.mor == b.far) return Slekt::Uvisst;
	return std::minmax(a.mor, a.far) == std::minmax(b.mor, b.far) ? Slekt::Hele : Slekt::Halve;
}

static std::map<int, familie::Person> Levende(const Bygd& g)
{
	std::map<int, familie::Person> her;
	const auto ta = [&](const Folk& f)
	{
		auto& p = her[f.id]; p.id = f.id; p.mor = f.mor; p.far = f.far;
	};
	for (const Folk& f : g.folk) ta(f);
	for (const auto& tur : g.ferder) for (const Folk& f : tur.folk) ta(f);
	return her;
}

void Tikk(Kobling& k, const Bygd& g)
{
	if (g.tikk <= k.tikk) return;
	k.tikk = g.tikk;
	const bool morgen = g.tikk > 0 && g.tikk % DOGN == 0;
	if (!morgen && std::none_of(g.hendelser.begin(), g.hendelser.end(), [](const Hendelse& h) { return h.slag == Hendelse::Krangel; })) return;
	const auto her = Levende(g);
	for (const auto& h : g.hendelser) if (h.slag == Hendelse::Krangel)
	{
		++k.krangler;
		const auto a = her.find(h.folk), b = her.find(h.med);
		if (a == her.end() || b == her.end()) { ++k.ukjente; continue; }
		const auto s = Baand(a->second, b->second);
		k.mellomSosken += s != Slekt::Ingen;
		k.mellomHalve += s == Slekt::Halve;
	}
	if (!morgen) return;
	k.sist = {}; k.sist.folk = int(her.size());
	std::set<int> idag;
	for (auto a = her.begin(); a != her.end(); ++a)
	{
		k.sett.insert(a->first);
		for (auto b = her.begin(); b != a; ++b)
		{
			const auto s = Baand(a->second, b->second);
			if (s == Slekt::Ingen) continue;
			idag.insert(a->first); idag.insert(b->first);
			++k.sist.par; k.sist.halve += s == Slekt::Halve; k.sist.uvisse += s == Slekt::Uvisst;
		}
	}
	k.sist.medSosken = int(idag.size()); k.pardogn += k.sist.par;
	k.medSosken.insert(idag.begin(), idag.end());
}

void Skriv(std::ostream& o, const Kobling& k)
{
	const auto& s = k.sist;
	o << UTGAVE << ' ' << k.tikk << ' ' << k.krangler << ' ' << k.mellomSosken << ' ' << k.mellomHalve << ' ' << k.ukjente << ' '
	  << k.pardogn << ' ' << s.folk << ' ' << s.medSosken << ' ' << s.par << ' ' << s.halve << ' ' << s.uvisse << ' ' << k.sett.size() << ' ';
	for (int id : k.sett) o << id << ' ' << k.medSosken.contains(id) << ' ';
}

bool Les(std::istream& i, Kobling& k)
{
	Kobling ny; auto& s = ny.sist; int v = 0, n = 0;
	if (!(i >> v) || v != UTGAVE || !(i >> ny.tikk >> ny.krangler >> ny.mellomSosken >> ny.mellomHalve >> ny.ukjente
		>> ny.pardogn >> s.folk >> s.medSosken >> s.par >> s.halve >> s.uvisse >> n)) return false;
	if (ny.tikk < -1 || ny.mellomHalve < 0 || ny.mellomSosken < ny.mellomHalve || ny.ukjente < 0 ||
		ny.mellomSosken + 1LL * ny.ukjente > ny.krangler || s.halve < 0 || s.uvisse < 0 || s.halve + 1LL * s.uvisse > s.par ||
		ny.pardogn < s.par || s.medSosken < 0 || s.medSosken > s.folk || s.folk > n || s.par > 1LL * s.medSosken * (s.medSosken - 1) / 2) return false;
	while (n--)
	{
		int id = 0; bool med = false;
		if (!(i >> id >> med) || id < 0 || !ny.sett.insert(id).second) return false;
		if (med) ny.medSosken.insert(id);
	}
	if (ny.medSosken.size() < size_t(s.medSosken)) return false;
	k = std::move(ny); return true;
}
}
