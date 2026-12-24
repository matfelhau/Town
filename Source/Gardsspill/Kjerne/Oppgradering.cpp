// Lageret og hyttene i større utgaver. De virker som vanlig mens det bygges, for varene inne i dem og materialene til arbeidet er to forskjellige ting:
// det som er kommet til arbeidet, telles i Trinn og er ført som brukt, og føres tilbake hvis spilleren ombestemmer seg
#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard
{
static const Nivaa LAGER[] = {
	{"Storage", tall::ROM, 0, {}},
	{"Storehouse", 350, 0, {12, 6, 120000}},
	{"Warehouse", 700, 0, {20, 16, 300000}},
};
// Gruven, smia, vakttårnet og legehytta kan ikke oppgraderes, og har tallene sine i Arbeidsplass.cpp. Hytta rekker like langt på alle nivåene, for skogen rundt blir ikke større av at hytta gjør det
static const Nivaa HYTTE[] = {
	{"", tall::HYTTE_ROM, tall::HYTTE_FOLK, {}},
	{"", 70, 3, {14, 8, 120000}},
	{"", 110, 4, {24, 18, 300000}},
};
static_assert(std::size(LAGER) == size_t(Bygd::NIVAAER) && std::size(HYTTE) == size_t(Bygd::NIVAAER), "alle bygningene har like mange nivåer");

const Nivaa* Bygd::Tallene(Slag s, int nivaa) { return nivaa < 1 || nivaa > NIVAAER ? nullptr : s == Slag::Lager ? &LAGER[nivaa - 1] : s == Slag::Sankerhytte || s == Slag::Skogvokterhytte ? &HYTTE[nivaa - 1] : nullptr; }
const Trinn& Bygd::Trinnet(int id) const { static const Trinn nytt; const auto i = trinn.find(id); return i == trinn.end() ? nytt : i->second; }
int Bygd::Rommer(const Ting& t) const { const Nivaa* n = Tallene(t.slag, Trinnet(t.id).nivaa); const Arbeidsplass* a = n ? nullptr : Plassen(t.slag); return n ? n->rom : a ? a->rom : 0; }
int Bygd::Folkeplass(int id) const { const auto i = ting.find(id); const Nivaa* n = i == ting.end() ? nullptr : Tallene(i->second.slag, Trinnet(id).nivaa); const Arbeidsplass* a = n || i == ting.end() ? nullptr : Plassen(i->second.slag); return n ? n->folk : a ? a->folk : 0; }
int Bygd::Lagerplass() const { int n = 0; for (int id : Alle(Slag::Lager)) n += Rommer(ting.at(id)); return n; }
int Bygd::Kommet(const Ting& t, int v) const { if (!Tallene(t.slag, 1)) return t.varer[v]; const Trinn& s = Trinnet(t.id); return v == VED ? s.ved : v == STEIN ? s.stein : 0; }

Oppfeil Bygd::HindringOpp(int id) const
{
	const auto i = ting.find(id); if (i == ting.end() || !Tallene(i->second.slag, 1)) return Oppfeil::Finnes;
	const Trinn& s = Trinnet(id); return s.bygger ? Oppfeil::Opptatt : s.nivaa >= NIVAAER ? Oppfeil::Hoyest : Oppfeil::Ingen;
}

bool Bygd::Oppgrader(int id)
{
	if (HindringOpp(id) != Oppfeil::Ingen) return false;
	Trinn& s = trinn[id]; s.bygger = true; s.igjen = Tallene(ting.at(id).slag, s.nivaa + 1)->kost.arbeid; return true;
}

bool Bygd::StansOpp(int id)
{
	const auto j = trinn.find(id); if (j == trinn.end() || !j->second.bygger) return false;
	Trinn& s = j->second; const int varer[] = {s.ved, s.stein}; s.bygger = false; s.ved = s.stein = s.igjen = 0; if (s.nivaa == 1) trinn.erase(j);
	Slepp(id); byggved -= varer[0]; Ting& t = ting.at(id); const int x = t.x, y = t.y;
	for (int k = 0; k < 2; ++k)
	{
		const int v = k ? STEIN : VED, inn = t.slag == Slag::Lager ? std::clamp(Rommer(t) - t.varer[v], 0, varer[k]) : 0; // helst rett inn på lageret
		brukt[v] -= varer[k]; t.varer[v] += inn; Dropp(x, y, v, varer[k] - inn);
	}
	return true;
}

// Materialene settes inn med en gang de kommer. Gir hvor mye det var bruk for
int Bygd::TilOppgradering(int id, int v, int n)
{
	const auto j = trinn.find(id); if (j == trinn.end() || !j->second.bygger) return 0;
	const auto k = Trengs(ting.at(id)); int& her = v == VED ? j->second.ved : j->second.stein; n = v != VED && v != STEIN ? 0 : std::clamp((v == VED ? k.ved : k.stein) - her, 0, n);
	if (n) { her += n; brukt[v] += n; if (v == VED) byggved += n; } return n;
}

void Bygd::ByggOpp(int id, int poeng)
{
	Trinn& s = trinn.at(id); if ((s.igjen -= poeng) > 0) return;
	++s.nivaa; s.bygger = false; s.ved = s.stein = s.igjen = 0; MeldHus(Hendelse::Utbygd, ting.at(id)); Slepp(id);
}

const char* Bygd::Navnet(const Ting& t) const { const Arbeidsplass* a = Plassen(t.slag); const Nivaa* n = Tallene(t.slag, Trinnet(t.id).nivaa); return a ? a->navn : n ? n->navn : ""; }
const char* Bygd::Tekst(Oppfeil f) { static const char* T[] = {"", "This can't be upgraded", "Already being upgraded", "Fully upgraded"}; return T[int(f)]; }

void Bygd::SkrivTrinn(std::ostream& o) const
{
	o << trinn.size() << ' '; for (const auto& [id, s] : trinn) o << id << ' ' << s.nivaa << ' ' << int(s.bygger) << ' ' << s.ved << ' ' << s.stein << ' ' << s.igjen << ' ';
}

// Delen NIVAA i Deler.cpp. Den er bare med når noe er oppgradert eller holder på, ellers er alt på nivå 1
bool Bygd::LesTrinn(std::istream& i)
{
	size_t k = 0; i >> k; if (!i || k > ting.size()) return false;
	while (k--)
	{
		int id = 0, bygger = 0; Trinn s; i >> id >> s.nivaa >> bygger >> s.ved >> s.stein >> s.igjen; const auto t = ting.find(id);
		if (!i || t == ting.end() || !Tallene(t->second.slag, s.nivaa) || bygger < 0 || bygger > 1 || trinn.count(id)) return false;
		s.bygger = bygger != 0; const Nivaa* n = Tallene(t->second.slag, s.nivaa + 1);
		if (s.bygger ? !n || s.igjen < 1 || s.igjen > n->kost.arbeid || s.ved < 0 || s.ved > n->kost.ved || s.stein < 0 || s.stein > n->kost.stein : s.nivaa == 1 || s.ved || s.stein || s.igjen) return false;
		trinn[id] = s;
	}
	return true;
}
}
