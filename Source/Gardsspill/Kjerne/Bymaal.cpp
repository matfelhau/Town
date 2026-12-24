#include "Bymaal.h"
#include <algorithm>
#include <iterator>
#include <map>
#include <set>

namespace gard::bymaal
{
enum class Hva : int { Hjem, Folk, Lager, By, Barnebarn, Alliert, Mur };
struct Rad { Hva hva; int av; const char* tekst; }; // av er 0 når tallet kommer av bygda selv
static constexpr Rad RADER[] = {
	{Hva::Hjem, 0, "A house for every family"},
	{Hva::Folk, 20, "Grow to 20 people"}, // folketallene er målt av balansetråden: 20 rundt dag 32 og 30 rundt dag 63, så de andre målene ligger imellom
	{Hva::By, 1, "Meet another town"},
	{Hva::Lager, Bygd::NIVAAER, "Build a great storehouse"},
	{Hva::Alliert, 1, "Win an ally"},
	{Hva::Mur, 60, "Raise a wall around the town"}, // så mange ruter går det rundt hus, lager og bål med 20 til 30 folk
	{Hva::Folk, 30, "Grow to 30 people"},
	{Hva::Barnebarn, 1, "See a grandchild born here"},
	{Hva::Folk, 40, "Grow to 40 people"},
	{Hva::Folk, 50, "Grow to 50 people"}};
static_assert(std::size(RADER) == ANTALL);

const char* Tekst(int nr) { return nr < 0 || nr >= ANTALL ? "" : RADER[nr].tekst; }

// En familie er et par, eller en voksen med barn. De som bor alene, tar en ledig seng
static Naa Hjemmet(const Bygd& b)
{
	std::map<int, const Folk*> alle; std::map<int, int> storrelse; for (const Folk& f : b.folk) alle[f.id] = &f;
	const auto hode = [&](const Folk& f) { const Folk* v = &f; if (f.barn) for (int id : {f.far, f.mor}) if (const auto i = alle.find(id); i != alle.end()) v = i->second; return v->partner >= 0 && alle.count(v->partner) ? std::min(v->id, v->partner) : v->id; };
	for (const Folk& f : b.folk) ++storrelse[hode(f)];
	Naa n; n.av = 0; for (const auto& [id, antall] : storrelse) if (antall > 1 && !alle[id]->barn) { ++n.av; n.har += b.Hjem(*alle[id]) >= 0; }
	n.gjelder = n.av > 0; return n;
}

// Barnebarnet kan være flyttet, men besteforelderen må ha bodd her: en forelder som selv er født her
static Naa Barnebarnet(const Bygd& b)
{
	std::set<int> fodt; Naa n; const auto her = [](const auto& p) { return p.mor >= 0 || p.far >= 0; };
	for (const Folk& f : b.folk) if (her(f)) fodt.insert(f.id);
	for (const auto& g : b.graver) if (her(g.hvem)) fodt.insert(g.hvem.id);
	n.gjelder = !fodt.empty(); for (const Folk& f : b.folk) n.har |= fodt.count(f.mor) || fodt.count(f.far); return n;
}

Naa Se(const Bygd& b, int nr)
{
	if (nr < 0 || nr >= ANTALL) return {};
	const Rad& r = RADER[nr]; Naa n; n.gjelder = true; n.av = r.av; const auto vet = [&](auto hva) { int s = 0; for (const nabo::Vet& v : b.utland.vet) s += v.dag >= 0 && hva(v); return s; };
	switch (r.hva)
	{
	case Hva::Hjem: return Hjemmet(b);
	case Hva::Folk: n.har = int(b.folk.size()); break;
	case Hva::Lager: for (int id : b.Alle(Slag::Lager)) n.har = std::max(n.har, b.Trinnet(id).nivaa); n.gjelder = n.har > 0; break;
	case Hva::By: n.har = vet([](const nabo::Vet& v) { return v.sett || v.kjenner; }) > 0; n.gjelder = !b.utland.byer.empty(); break;
	case Hva::Barnebarn: return Barnebarnet(b);
	case Hva::Alliert: n.har = vet([](const nabo::Vet& v) { return v.alliert; }) > 0; n.gjelder = n.har || vet([](const nabo::Vet& v) { return v.lever && v.kjenner; }) > 0; break;
	case Hva::Mur: for (Slag s : {Slag::Mur, Slag::Port}) for (int id : b.Alle(s)) { const Ting& t = b.ting.at(id); n.har += t.b * t.h; } n.gjelder = n.har > 0 || vet([](const nabo::Vet& v) { return v.lever && v.tillit <= nabo::UVENN; }) > 0; break;
	}
	n.har = std::min(n.har, n.av); return n;
}

int Neste(const Bygd& b, int fra)
{
	for (int i = 0; i < ANTALL; ++i) { const int nr = (std::max(0, fra) + i) % ANTALL; const Naa n = Se(b, nr); if (n.gjelder && !n.Naadd()) return nr; }
	return ANTALL;
}
}
