#include "Lov.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::lov
{
using avgjorelse::Spm; using avgjorelse::Svar; using avgjorelse::Utfall; using minner::Minnebok;
namespace
{
struct Rad { const char* navn; Regel regel; avgjorelse::Slag slag; bool dommer; };
constexpr Rad T[] =
{
	{"Food", Regel::Porsjon, avgjorelse::Slag::Lovmat, false},
	{"War", Regel::Krig, avgjorelse::Slag::Lovkrig, false},
	{"Marriage", Regel::Ekteskap, avgjorelse::Slag::Lovekteskap, false},
	{"Murder", Regel::Drap, avgjorelse::Slag::Lovdrap, true},
};
static_assert(std::size(T) == size_t(Lov::Antall));

Spm Om(const Vedtakene& v, Lov l, int dag, int forslag = -1) { Spm s; s.forslag = forslag; s.slag = T[int(l)].slag; s.dag = dag; s.naa = Gjelder(v, l); return s; }
avgjorelse::Velger Velgeren(const Lovbok& b, const Borger& f) { avgjorelse::Velger v = f.v; const auto i = b.syn.find(v.id); v.syn = i == b.syn.end() ? nullptr : &i->second; return v; }

// Alle svarer hver for seg først. Så ser den som er usikker, til partneren eller den beste vennen som har bestemt seg
std::vector<Svar> Svarene(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, Lov l, int dag, int forslag = -1, const Sak* sak = nullptr)
{
	const Spm q = Om(v, l, dag, forslag); std::vector<Svar> foerst; std::map<int, const Svar*> sikre; for (const Borger& f : voksne) foerst.push_back(avgjorelse::Mener(q, Velgeren(b, f), m, s.byen));
	for (const Svar& a : foerst) if (!Usikker(a)) sikre[a.id] = &a;
	std::vector<Svar> ut = foerst; const auto endret = [&](size_t i, avgjorelse::Raad r) { ut[i] = avgjorelse::Mener(q, Velgeren(b, voksne[i]), m, s.byen, r); if (ut[i].valg != foerst[i].valg) { ut[i].grunn = r.grunn; ut[i].minne = 0; } }; // var det rådet som avgjorde, er det grunnen
	for (size_t i = 0; i < voksne.size(); ++i)
	{
		const Borger& f = voksne[i]; if (sak && sak->hvisket == f.v.id) { endret(i, {sak->til, HVISKE, Grunn::Raad}); continue; }
		if (!Usikker(foerst[i])) continue;
		const Svar* venn = nullptr; if (const auto p = sikre.find(f.partner); p != sikre.end()) venn = p->second;
		else if (f.v.hvem) { int best = 0; for (const auto& [id, k] : f.v.hvem->kjente) if (k.nivaa >= person::Forhold::Venn && k.tall > best) if (const auto a = sikre.find(id); a != sikre.end()) { best = k.tall; venn = a->second; } }
		if (venn) endret(i, {venn->valg, VENN, Grunn::En_venn});
	}
	return ut;
}

const Svar* Sikrest(const Utfall& u, int valg) { const Svar* best = nullptr; for (const Svar& s : u.svar) if (s.valg == valg && (!best || s.poeng > best->poeng)) best = &s; return best; }

// Nye voksne får et syn, nye minner flytter det, og en gang i året blekner det litt
void Synene(Lovbok& b, const std::vector<Borger>& voksne, const Minnebok& m, int dag)
{
	std::vector<std::pair<int, Syn>> nye; const auto syn = [&](int id) { const auto i = b.syn.find(id); return i == b.syn.end() ? nullptr : &i->second; };
	for (const Borger& f : voksne)
	{
		Syn* s = syn(f.v.id); Syn ny; const bool forste = !s; if (forste) { if (f.v.hvem) ny = holdning::Start(*f.v.hvem, f.v.id, syn(f.mor), syn(f.far)); s = &ny; }
		else if (dag % person::AAR == f.v.id % person::AAR) holdning::Aaret(*s);
		// en ny voksen tar med seg alt fra barndommen. De andre har alt tenkt på det som er eldre enn sist
		if (const auto l = m.folk.find(f.v.id); l != m.folk.end()) for (const minner::Minne& q : l->second) if (q.dag < dag && (forste || q.dag > b.sist)) if (const auto h = m.hendt.find(q.nr); h != m.hendt.end()) holdning::Merk(*s, h->second, q, f.alder, f.v.gammel);
		if (forste) nye.push_back({f.v.id, ny});
	}
	for (const auto& [id, s] : nye) b.syn[id] = s;
	b.sist = std::max(b.sist, dag - 1);
}
}

void Tenk(Lovbok& b, const std::vector<Borger>& voksne, const Minnebok& m, int dag) { Synene(b, voksne, m, dag); }
int Gjelder(const Vedtakene& v, Lov l) { const int n = avgjorelse::Gjelder(v, T[int(l)].regel); return n < avgjorelse::Valgene(T[int(l)].slag) ? n : 0; }
bool Aapen(Lov l, const Sted& s) { return !s.spilleren[int(l)] && (!T[int(l)].dommer || s.dommer); }

Utfall Stemning(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, Lov l, int dag) { return avgjorelse::Tell(Svarene(b, v, voksne, m, s, l, dag), avgjorelse::Bestemmer::Alle, Gjelder(v, l)); }

Utfall Stem(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, const Styret& styret, int dag)
{
	if (b.saker.empty()) return {};
	const Sak& sak = b.saker[0]; const int naa = Gjelder(v, sak.lov); auto alle = Svarene(b, v, voksne, m, s, sak.lov, dag, sak.valg, &sak), l = std::vector<Svar>();
	for (const Svar& a : alle) if (std::find(styret.hvem.begin(), styret.hvem.end(), a.id) != styret.hvem.end()) l.push_back(a);
	return avgjorelse::Tell(std::move(l), styret.hvordan, naa);
}

bool KanForeslaa(const Lovbok& b, const Vedtakene& v, Lov l, int valg, const Sted& s, int dag)
{
	return b.saker.empty() && Aapen(l, s) && valg >= 0 && valg < avgjorelse::Valgene(T[int(l)].slag) && valg != Gjelder(v, l) && (!b.stemt[int(l)] || dag - b.stemt[int(l)] >= FRED);
}
bool Foreslaa(Lovbok& b, const Vedtakene& v, Lov l, int valg, const Sted& s, int dag)
{
	if (!KanForeslaa(b, v, l, valg, s, dag)) return false;
	Sak q; q.lov = l; q.valg = valg; q.dag = dag + FRIST; b.saker.push_back(q); return true;
}

bool Hvisk(Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, const Styret& styret, int id, int valg, int dag)
{
	if (b.saker.empty() || b.saker[0].hvisket >= 0 || (valg != b.saker[0].valg && valg != Gjelder(v, b.saker[0].lov))) return false;
	const Utfall u = Stem(b, v, voksne, m, s, styret, dag); const auto a = std::find_if(u.svar.begin(), u.svar.end(), [&](const Svar& q) { return q.id == id; }); if (a == u.svar.end() || !Usikker(*a)) return false;
	b.saker[0].hvisket = id; b.saker[0].til = valg; return true;
}

std::vector<Hendelse> NyMorgen(Lovbok& b, Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, const Styret& styret, int dag)
{
	Synene(b, voksne, m, dag); std::vector<Hendelse> ut; const auto borger = [&](int id) { return std::find_if(voksne.begin(), voksne.end(), [&](const Borger& f) { return f.v.id == id; }); };
	const auto meld = [&](Hendelse::Slag slag, Lov l, int valg, const Svar* a) { Hendelse h; h.slag = slag; h.lov = l; h.valg = valg; if (a) { h.av = a->id; h.grunn = a->grunn; h.minne = a->minne; } ut.push_back(h); };
	if (!b.saker.empty() && !Aapen(b.saker[0].lov, s)) b.saker.clear(); // spilleren har tatt over området
	if (!b.saker.empty())
	{
		if (dag < b.saker[0].dag) return ut;
		const Sak sak = b.saker[0]; const int k = int(sak.lov); Utfall u = Stem(b, v, voksne, m, s, styret, dag); b.saker.clear(); b.uenig[k] = 0;
		if (!u.svar.empty()) b.stemt[k] = dag; // er det ingen til å avgjøre det, tas det opp igjen siden
		const bool ja = !u.svar.empty() && u.valg == sak.valg; if (ja) avgjorelse::Vedta(v, T[k].regel, sak.valg, dag, &u);
		meld(ja ? Hendelse::Vedtatt : Hendelse::Avslaatt, sak.lov, sak.valg, nullptr); ut.back().av = sak.av; ut.back().utfall = std::move(u); return ut;
	}
	for (int k = 0; k < LOVER; ++k)
	{
		const Lov l = Lov(k); if (!Aapen(l, s) || (b.stemt[k] && dag - b.stemt[k] < FRED)) continue;
		if (!styret.folket)
		{
			// én bestemmer alene. Er det flere, eller ingen, skjer det ingenting før noen foreslår det
			const auto leder = styret.hvem.size() == 1 ? borger(styret.hvem[0]) : voksne.end(); if (leder == voksne.end()) { b.uenig[k] = 0; continue; }
			const Svar a = avgjorelse::Mener(Om(v, l, dag), Velgeren(b, *leder), m, s.byen); if (a.valg == Gjelder(v, l) || a.poeng < LEDER) { b.uenig[k] = 0; continue; }
			if (++b.uenig[k] < VENT || !ut.empty()) continue;
			b.uenig[k] = 0; b.stemt[k] = dag; avgjorelse::Vedta(v, T[k].regel, a.valg, dag); meld(Hendelse::Bestemt, l, a.valg, &a); continue;
		}
		// det forslaget flest liker bedre enn loven, og det må være over halvparten
		const int naa = Gjelder(v, l); Utfall best; int valg = -1; for (int i = 0; i < avgjorelse::Valgene(T[k].slag); ++i) if (i != naa) if (Utfall u = avgjorelse::Tell(Svarene(b, v, voksne, m, s, l, dag, i), avgjorelse::Bestemmer::Alle, naa); 2 * u.stemmer[i] > int(u.svar.size()) && (valg < 0 || u.stemmer[i] > best.stemmer[valg])) { best = std::move(u); valg = i; }
		if (valg < 0) { b.uenig[k] = 0; continue; }
		if (++b.uenig[k] < VENT || !b.saker.empty()) continue;
		const Svar* a = Sikrest(best, valg); Sak q; q.lov = l; q.valg = valg; q.dag = dag + FRIST; q.av = a->id; b.saker.push_back(q); meld(Hendelse::Tatt_opp, l, valg, a);
	}
	return ut;
}

void Borte(Lovbok& b, int id) { b.syn.erase(id); if (!b.saker.empty() && b.saker[0].hvisket == id) b.saker[0].hvisket = -1; }

std::vector<Misnoye> Misfornoyde(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const Minnebok& m, const Sted& s, int dag)
{
	std::vector<Misnoye> ut; std::vector<int> verst(voksne.size()); for (const Borger& f : voksne) { Misnoye q; q.id = f.v.id; ut.push_back(q); }
	for (int k = 0; k < LOVER; ++k) if (Aapen(Lov(k), s))
	{
		const Spm q = Om(v, Lov(k), dag); for (size_t i = 0; i < voksne.size(); ++i)
		{
			const Svar a = avgjorelse::Mener(q, Velgeren(b, voksne[i]), m, s.byen); if (a.valg == q.naa || Usikker(a)) continue;
			ut[i].tall = std::min(100, ut[i].tall + a.poeng); if (a.poeng > verst[i]) { verst[i] = a.poeng; ut[i].lov = Lov(k); ut[i].grunn = a.grunn; ut[i].minne = a.minne; }
		}
	}
	return ut;
}

// ------------------------------------------------ følgene
rasjon::Porsjon Porsjonen(const Vedtakene& v) { return rasjon::Porsjon(Gjelder(v, Lov::Mat)); }
static_assert(int(rasjon::Porsjon::Full) == MAT_SOM_FOER && int(rasjon::Porsjon::Halv) == MAT_HALV && int(rasjon::Porsjon::BarnaForst) == MAT_BARNA);

std::vector<int> Innkalt(const Vedtakene& v, const std::vector<Mann>& voksne)
{
	const int lov = Gjelder(v, Lov::Krig); std::map<int, const Mann*> hjem; // den sterkeste i hvert hjem der ingen melder seg selv
	if (lov == KRIG_HJEM) for (const Mann& f : voksne) if (f.hjem >= 0 && !f.gammel) { const Mann*& best = hjem[f.hjem]; if (!best || f.vil > best->vil || (f.vil == best->vil && f.styrke > best->styrke)) best = &f; }
	std::vector<int> ut; for (const Mann& f : voksne) if (f.vil || (!f.gammel && (lov == KRIG_ALLE || (lov == KRIG_HJEM && (f.hjem < 0 || hjem[f.hjem] == &f))))) ut.push_back(f.id);
	return ut;
}

bool KanGifte(const Vedtakene& v, bool kvinne, bool annenKvinne) { return kvinne != annenKvinne || Gjelder(v, Lov::Ekteskap) == GIFTE_ALLE; }
int Drapsfare(const Vedtakene& v) { static constexpr int F[] = {100, 90, 75}; return F[Gjelder(v, Lov::Drap)]; }

// ------------------------------------------------ tekst og lagring
const char* Navn(Lov l) { return T[int(l)].navn; }
std::string Tekst(const Vedtakene& v, Lov l) { return avgjorelse::Valget(T[int(l)].slag, Gjelder(v, l)); }
std::string Tekst(const Hendelse& h, const std::string& navn)
{
	const std::string valg = avgjorelse::Valget(T[int(h.lov)].slag, h.valg), hvem = navn.empty() ? "Someone" : navn; int for_ = h.utfall.stemmer[h.valg], alle = int(h.utfall.svar.size());
	switch (h.slag)
	{
	case Hendelse::Tatt_opp: return hvem + " wants a new law on " + std::string(1, char(Navn(h.lov)[0] + 32)) + (Navn(h.lov) + 1) + ": " + valg;
	case Hendelse::Bestemt: return hvem + " decided on a new law: " + valg;
	case Hendelse::Vedtatt: return "New law, " + std::to_string(for_) + " to " + std::to_string(alle - for_) + ": " + valg;
	default: return "The law stays as it is, " + std::to_string(alle - for_) + " to " + std::to_string(for_);
	}
}

constexpr int VERSJON = 1;
void Skriv(std::ostream& o, const Lovbok& b)
{
	o << VERSJON << ' ' << LOVER << ' ' << b.sist << ' '; for (int k = 0; k < LOVER; ++k) o << b.uenig[k] << ' ' << b.stemt[k] << ' ';
	o << b.saker.size() << ' '; for (const Sak& s : b.saker) o << int(s.lov) << ' ' << s.valg << ' ' << s.dag << ' ' << s.av << ' ' << s.hvisket << ' ' << s.til << ' ';
	o << b.syn.size() << ' '; for (const auto& [id, s] : b.syn) { o << id << ' '; holdning::Skriv(o, s); }
}
bool Les(std::istream& i, Lovbok& ut)
{
	Lovbok b; int versjon = 0, lover = 0; size_t n = 0; i >> versjon >> lover >> b.sist; if (!i || versjon != VERSJON || lover < 1 || lover > LOVER || b.sist < 0) return false;
	for (int k = 0; k < lover; ++k) { i >> b.uenig[k] >> b.stemt[k]; if (!i || b.uenig[k] < 0 || b.stemt[k] < 0) return false; }
	i >> n; if (!i || n > 1) return false;
	while (n--) { Sak s; int l = 0; i >> l >> s.valg >> s.dag >> s.av >> s.hvisket >> s.til; if (!i || l < 0 || l >= lover) return false; s.lov = Lov(l); const int valg = avgjorelse::Valgene(T[l].slag); if (s.valg < 0 || s.valg >= valg || s.til < 0 || s.til >= valg) return false; b.saker.push_back(s); }
	i >> n; if (!i || n > 100000) return false;
	while (n--) { int id = 0; Syn s; i >> id; if (!i || !holdning::Les(i, s) || !b.syn.emplace(id, s).second) return false; }
	ut = std::move(b); return true;
}
}
