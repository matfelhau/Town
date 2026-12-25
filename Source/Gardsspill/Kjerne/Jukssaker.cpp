#include "Juks.h"
#include <algorithm>
#include <cstdlib>

// Testpanelets saker: feber, drap og allianser. Reglene for dem er de samme som når det skjer av seg selv
namespace gard
{
bool Juks::Feber(Bygd& g, int id, sykdom::Trinn t, bool immun)
{
	using sykdom::Trinn; Folk* f = g.Finn(id); if (!f) return false;
	const Trinn var = sykdom::Trinnet(f->syk); sykdom::Syk s;
	switch (t)
	{
	case Trinn::Frisk: s.immun = immun ? g.Dag() + sykdom::IMMUN : 0; break;
	case Trinn::Feber: s.tyngde = sykdom::VERRE / 2; break;
	case Trinn::Verre: s.tyngde = sykdom::VERRE + 5; s.dager = 1; break;
	case Trinn::Kritisk: s.tyngde = sykdom::FULL; s.dager = 2; s.ligger = true; break;
	}
	f->syk = s; if (t != var) { sykdom::Nytt n; n.id = id; n.trinn = t; n.bedre = t < var; g.Si(Hendelse::Nytt, sykdom::Tekst(f->navn, n), f, n.bedre ? 0 : t == Trinn::Kritisk ? 2 : 1); }
	return true;
}

// ------------------------------------------------ drap
int Juks::Offer(const Bygd& g, int id)
{
	const auto a = std::find_if(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == id; }); int best = -1, bd = 1 << 30; if (a == g.folk.end() || a->barn) return -1;
	for (const Folk& f : g.folk) if (const int d = std::abs(f.x - a->x) + std::abs(f.y - a->y); f.id != id && !f.barn && !g.Familie(*a, f) && d < bd) { bd = d; best = f.id; }
	return best;
}

bool Juks::Farlig(Bygd& g, int id, int mot)
{
	using person::Trussel; const Folk *a = g.Finn(id), *b = g.Finn(mot); if (!a || !b || id == mot || a->barn || b->barn || !Foler(g, id, mot, Kjensle::Dodsfiende)) return false;
	auto& l = g.uvenner.feider; std::erase_if(l, [&](const feide::Feiden& x) { return x.fra == id && x.mot == mot; });
	const int dag = g.Dag() - feide::FARE_VENT - 1; feide::Feiden x; x.fra = id; x.mot = mot; x.trinn = Trussel::Fare; x.dager = feide::FARE_VENT + 1; for (int t = 1; t < 4; ++t) x.varslet[t] = dag ? dag : -1; // 0 er aldri varslet
	l.push_back(x); g.uvenner.sistMord = std::min(g.uvenner.sistMord, g.Dag() - feide::FRED); return true;
}

bool Juks::Drep(Bygd& g, int id, int mot, Drap d)
{
	using feide::Hendelse; Avslutt(g); int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn;
	if (voksne < feide::MINST_VOKSNE || !g.uvenner.saker.empty() || d < Drap::Kjent || d >= Drap::Antall) return false;
	const std::vector<Folk> foer = g.folk; const feide::Feider feider = g.uvenner; if (!Farlig(g, id, mot)) return false;
	const auto natt = g.Natten(); feide::Natt rolig; rolig.borte = g.Reisende();
	for (int runde = 0; runde < 500; ++runde) // hver runde er en mulig natt, på kopier av folkene
	{
		std::vector<person::Person> hvem; for (const Folk& f : g.folk) hvem.push_back(f.person); feide::Feider f = g.uvenner; auto l = g.Uvennene(natt);
		for (size_t i = 0; i < l.size(); ++i) { feide::En& e = l[i]; e.hvem = &hvem[i]; if (e.id == id) { e.humor = 0; e.naer.push_back(mot); } if (e.id == mot) { e.naer.push_back(id); e.ute = d == Drap::Skjult; } }
		const feide::Morgen m = feide::NyMorgen(f, l, g.Dag(), rolig, g.Kast()); bool rett = false;
		if (d == Drap::Overlever) for (const Hendelse& h : m.hendelser) rett |= h.slag == Hendelse::Angrep && h.a == id && h.b == mot;
		if (d != Drap::Overlever && m.dod == mot) { bool sett = false; for (const Hendelse& h : m.hendelser) sett |= h.slag == Hendelse::Mord && h.a >= 0; rett = d == Drap::Skjult ? m.savnet : !m.savnet && sett == (d == Drap::Kjent); }
		if (!rett) continue;
		for (size_t i = 0; i < hvem.size(); ++i) g.folk[i].person = hvem[i];
		g.uvenner = f; g.EtterFeide(m); return true;
	}
	g.folk = foer; g.uvenner = feider; return false;
}

// ------------------------------------------------ allianser
static bool Fredelig(const Bygd& g, int by) { return by >= 0 && by < int(g.utland.byer.size()) && g.utland.byer[size_t(by)].lever && !allianse::Tror(g.allianser, by); }

bool Juks::Allier(Bygd& g, int by)
{
	if (!Fredelig(g, by)) return false;
	const int tillit = std::max(g.utland.byer[size_t(by)].tillit, allianse::Krever(g.allianser, g.utland, by, g.Dag()));
	if (!allianse::Vennene(g.krigsfolk, by) && !Byvenn(g, by, tillit)) return false;
	nabo::By& b = g.utland.byer[size_t(by)]; b.kjenner = true; b.hat = 0; b.tillit = tillit; nabo::Se(g.utland, by, g.Dag());
	allianse::Inngaa(g.allianser, g.utland, by, g.Dag()); allianse::Nytt n; n.slag = allianse::Nytt::Sagt_ja; n.by = by; n.dag = g.Dag(); g.Fortell(n); return true;
}

bool Juks::Spor(Bygd& g, int by)
{
	if (!Fredelig(g, by) || g.allianser.tilbud >= 0) return false;
	const int tillit = std::max(g.utland.byer[size_t(by)].tillit, allianse::Krever(g.allianser, g.utland, by, g.Dag())); if (!allianse::Vennene(g.krigsfolk, by) && !Byvenn(g, by, tillit)) return false;
	nabo::By& b = g.utland.byer[size_t(by)]; b.kjenner = true; b.hat = 0; b.tillit = tillit; nabo::Se(g.utland, by, g.Dag());
	g.allianser.tilbud = by; g.allianser.frist = g.Dag() + allianse::VENTER; g.allianser.spurt[by] = g.Dag(); allianse::Nytt n; n.by = by; n.dag = g.Dag(); g.Fortell(n); return true;
}

bool Juks::Bryt(Bygd& g, int by)
{
	if (!allianse::Gjelder(g.allianser, by)) return false;
	nabo::By& b = g.utland.byer[size_t(by)]; b.tillit = std::min(b.tillit, allianse::TILLIT - 1); nabo::Se(g.utland, by, g.Dag()); g.allianser.pakter.at(by).lavt = allianse::LAVT; // de har mistrodd oss lenge nok
	for (const allianse::Nytt& n : allianse::NyMorgen(g.allianser, g.utland, g.Dag())) g.Fortell(n);
	return !allianse::Tror(g.allianser, by);
}
}
