#include "Holdbarhetkobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard::holdbarhetkobling
{
constexpr int PLASS = 12;
constexpr Vare MAT[] = {FISK, BAER, KAAL};

static void Morgen(Forsok& f, const Bygd& g)
{
	while (f.lager.dag < g.Dag())
	{
		const auto tapt = holdbarhet::Morgen(int(g.Tid(f.lager.dag)), f.lager);
		for (Vare v : MAT) f.svinn[v] += tapt[v];
	}
}

static void Flytt(Tilstand& s, Vare v, int endring, bool vinter)
{
	if (endring > 0) s.inn[v] += endring;
	else s.ut[v] -= endring;
	for (Forsok* f : {&s.vanlig, &s.tork})
	{
		if (endring > 0) holdbarhet::Legg(f->lager, {v, endring, f->lager.dag});
		else
		{
			const int savnet = -endring - holdbarhet::Ta(f->lager, v, -endring);
			f->manglet[v] += savnet;
			if (vinter) f->vintermangel[v] += savnet;
		}
	}
}

void LesAv(Tilstand& s, const Bygd& g)
{
	if (s.sist.empty() && s.vanlig.lager.partier.empty() && s.tork.lager.partier.empty() && s.tork.lager.stativ.partier.empty())
		s.vanlig.lager.dag = s.tork.lager.dag = g.Dag();
	Morgen(s.vanlig, g); Morgen(s.tork, g);
	const bool vinter = g.Tid() == Aarstid::Vinter;
	for (int id : g.Alle(Slag::Lager)) s.sist.try_emplace(id);
	// Ta ut før innlegging, også når et helt lager forsvinner.
	for (auto i = s.sist.begin(); i != s.sist.end(); )
	{
		const auto t = g.ting.find(i->first);
		const bool borte = t == g.ting.end() || t->second.slag != Slag::Lager;
		for (Vare v : MAT)
		{
			const int n = borte ? 0 : t->second.varer[v];
			if (n < i->second[v]) { Flytt(s, v, n - i->second[v], vinter); i->second[v] = n; }
		}
		if (borte) i = s.sist.erase(i); else ++i;
	}
	for (auto& [id, sist] : s.sist)
	{
		const auto& t = g.ting.at(id);
		for (Vare v : MAT) if (t.varer[v] > sist[v])
		{
			Flytt(s, v, t.varer[v] - sist[v], vinter); sist[v] = t.varer[v];
		}
	}

	// Ett stativ. La to dagers mat ligge klar, og prioriter fisken som har kortest holdbarhet.
	auto& l = s.tork.lager; l.stativ.plass = PLASS;
	int overskudd = -holdbarhet::TORKEDAGER * g.MatPerDag();
	for (const auto& p : l.partier) overskudd += p.antall;
	for (Vare v : MAT) if (overskudd > 0) overskudd -= holdbarhet::Tork(l, v, overskudd);
}

void Skriv(std::ostream& o, const Tilstand& s)
{
	o << s.sist.size() << ' ';
	for (const auto& [id, sist] : s.sist) { o << id << ' '; for (Vare v : MAT) o << sist[v] << ' '; }
	for (Vare v : MAT) o << s.inn[v] << ' ' << s.ut[v] << ' ';
	for (const Forsok* f : {&s.vanlig, &s.tork})
	{
		holdbarhet::Skriv(o, f->lager);
		for (Vare v : MAT) o << f->svinn[v] << ' ' << f->manglet[v] << ' ' << f->vintermangel[v] << ' ';
	}
}

bool Les(std::istream& i, Tilstand& s)
{
	Tilstand ny; int n;
	if (!(i >> n) || n < 0 || n > 1000000) return false;
	Teller finnes{};
	while (n--)
	{
		int id;
		if (!(i >> id) || id < 0 || ny.sist.contains(id)) return false;
		auto& sist = ny.sist[id];
		for (Vare v : MAT)
		{
			if (!(i >> sist[v]) || sist[v] < 0) return false;
			finnes[v] += sist[v];
		}
	}
	for (Vare v : MAT) if (!(i >> ny.inn[v] >> ny.ut[v]) || ny.ut[v] < 0 || ny.inn[v] < ny.ut[v] || ny.inn[v] - ny.ut[v] != finnes[v]) return false;
	for (Forsok* f : {&ny.vanlig, &ny.tork})
	{
		if (!holdbarhet::Les(i, f->lager)) return false;
		Teller igjen{};
		for (const auto* liste : {&f->lager.partier, &f->lager.stativ.partier}) for (const auto& p : *liste) igjen[p.vare] += p.antall;
		for (Vare v : MAT)
		{
			if (!(i >> f->svinn[v] >> f->manglet[v] >> f->vintermangel[v]) || f->svinn[v] < 0 || f->svinn[v] > ny.inn[v] || f->vintermangel[v] < 0 ||
				f->manglet[v] < f->vintermangel[v] || f->manglet[v] > ny.ut[v] || ny.inn[v] - f->svinn[v] - igjen[v] != ny.ut[v] - f->manglet[v]) return false;
		}
	}
	if (ny.vanlig.lager.dag != ny.tork.lager.dag || ny.vanlig.lager.stativ.plass || ny.vanlig.lager.kjeller || ny.tork.lager.kjeller ||
		(ny.tork.lager.stativ.plass != PLASS && ny.tork.lager.stativ.plass != 0)) return false;
	s = std::move(ny); return true;
}
}
