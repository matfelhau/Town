#include "Sykdom.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::sykdom
{
constexpr int START = 25, HVILE = -20, SLIT = 15, KALD = 12, SULTEN = 12, SVAKELIG = 35, LEGE = -25, URT = -25, STIGER = 25; // det som flytter tyngden på ett døgn. STIGER er bare den første dagen
constexpr int I_HUS = 22, PAA_PLASS = 14, HOS_LEGEN = 6; // prosent smitte fra hver syk
constexpr int HELSE[] = {100, 65, 45, 14};       // helsen er aldri bedre enn dette i trinnene, som i Livslop.h
static_assert(HVILE + KALD + SULTEN + SVAKELIG + LEGE + URT < 0, "lege og urt skal alltid hjelpe den som hviler");
static_assert(HVILE + SVAKELIG > 0 && HVILE + SVAKELIG + LEGE < 0 && HVILE + SVAKELIG + URT < 0, "for de svake avgjør lege eller urt");
static_assert(START + STIGER + HVILE < VERRE, "en frisk voksen som hviler, blir aldri alvorlig syk");

struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};

Trinn Trinnet(const Syk& s) { return s.tyngde <= 0 ? Trinn::Frisk : s.tyngde < VERRE ? Trinn::Feber : s.tyngde < KRITISK ? Trinn::Verre : Trinn::Kritisk; }
bool Arbeider(const Syk& s, Valg v) { const Trinn t = Trinnet(s); return t == Trinn::Frisk || (v == Valg::Arbeid && !s.ligger && t != Trinn::Kritisk); }
int Fart(const Syk& s) { const Trinn t = Trinnet(s); return t == Trinn::Frisk ? 100 : t == Trinn::Feber ? 70 : t == Trinn::Verre ? 40 : 0; }

bool Svak(const Dogn& d, const person::Person& p) { return !d.barn && person::Fase(p, d.alder) == person::Livsfase::Skropelig; }
int Endring(const Syk& s, const Dogn& d, const person::Person& p)
{
	return (d.plass >= 0 ? SLIT : HVILE) + (d.kald ? KALD : 0) + (d.sulten ? SULTEN : 0) + (Svak(d, p) ? SVAKELIG : 0) + (d.lege ? LEGE : 0) + (d.urt ? URT : 0) + (s.dager == 0 && !d.lege && !d.urt ? STIGER : 0);
}

// Smitten fra én syk til én frisk. Den som ligger hos legen, smitter ikke hjemme, men den første natten rakk familien å bli utsatt
static int Fra(const En& syk, const En& frisk, const Bygda& b)
{
	if (Trinnet(*syk.syk) == Trinn::Frisk || syk.id == frisk.id) return 0;
	if (syk.dogn.lege && frisk.id == b.lege) return HOS_LEGEN;
	if (syk.dogn.lege && syk.syk->dager > 0) return 0;
	return (syk.dogn.hus >= 0 && syk.dogn.hus == frisk.dogn.hus ? I_HUS : 0) + ((syk.dogn.plass >= 0 && syk.dogn.plass == frisk.dogn.plass) || std::find(syk.dogn.naer.begin(), syk.dogn.naer.end(), frisk.id) != syk.dogn.naer.end() ? PAA_PLASS : 0);
}

int Smittefare(const En& e, const std::vector<En>& alle, const Bygda& b)
{
	if (e.syk->tyngde > 0 || e.syk->immun >= b.dag) return 0;
	long long n = 0; for (const En& x : alle) n += Fra(x, e, b);
	n = n * e.dogn.fare / 100; if (e.dogn.kald) n = n * 3 / 2; if (e.dogn.sulten) n = n * 3 / 2; if (b.vinter) n = n * 5 / 4;
	return int(std::clamp(n, 0LL, 75LL));
}

std::vector<int> Pasienter(const std::vector<En>& alle, int leger)
{
	std::vector<const En*> l; for (const En& e : alle) if (e.syk->tyngde > 0) l.push_back(&e);
	std::sort(l.begin(), l.end(), [](const En* a, const En* b)
	{
		const auto n = [](const En& e) { return int(Trinnet(*e.syk)) * 4 + (e.dogn.barn ? 2 : 0) + Svak(e.dogn, *e.hvem); };
		return n(*a) != n(*b) ? n(*a) > n(*b) : a->syk->tyngde != b->syk->tyngde ? a->syk->tyngde > b->syk->tyngde : a->id < b->id;
	});
	std::vector<int> ut; for (const En* e : l) if (int(ut.size()) < leger * PASIENTER) ut.push_back(e->id);
	return ut;
}

bool Stikk(Syk& s, int dag) { if (s.tyngde > 0 || s.immun >= dag) return false; s = {START, 0, 0, 0, false}; return true; }

Morgen NyMorgen(std::vector<En>& alle, const Bygda& b, uint32_t slump)
{
	Morgen m; Terning t{slump}; int voksne = 0; bool noen = false; for (const En& e : alle) { voksne += !e.dogn.barn; noen |= e.syk->tyngde > 0; }
	// smitten regnes ut fra hvem som var syke i går, så rekkefølgen i listen ikke betyr noe
	struct Ny { En* e; int fra; }; std::vector<Ny> nye;
	for (En& e : alle)
	{
		const int fare = Smittefare(e, alle, b); if (!fare || t.Kast(100) >= fare) continue;
		int sum = 0; for (const En& x : alle) sum += Fra(x, e, b);
		int k = t.Kast(sum), fra = -1; for (const En& x : alle) { const int n = Fra(x, e, b); if (n && k < n) { fra = x.id; break; } k -= n; }
		nye.push_back({&e, fra});
	}
	if (!noen && b.host && b.dag > FRED && voksne > tall::MINST_FOLK && t.Kast(100) < UTBRUDD)
	{
		std::vector<En*> l; for (En& e : alle) if (e.syk->immun < b.dag) for (int n = 1 + e.dogn.kald + e.dogn.sulten; n--;) l.push_back(&e); // de kalde og sultne er mest utsatt
		if (!l.empty()) { nye.push_back({l[size_t(t.Kast(int(l.size())))], -1}); m.utbrudd = true; }
	}
	for (En& e : alle)
	{
		Syk& s = *e.syk; if (s.tyngde <= 0) continue;
		const Trinn var = Trinnet(s); const int d = Endring(s, e.dogn, *e.hvem); ++s.dager;
		const int tak = var == Trinn::Feber ? KRITISK - 1 : FULL; // ingen hopper over et trinn
		s.tyngde = std::clamp(s.tyngde + d, 0, tak); s.full = s.tyngde >= FULL && d > 0 ? s.full + 1 : 0;
		s.ligger |= Trinnet(s) == Trinn::Kritisk; if (!s.tyngde) s = {0, 0, 0, b.dag + IMMUN, false};
		if (Trinnet(s) != var) m.nytt.push_back({e.id, Trinnet(s), Trinnet(s) < var, -1});
	}
	for (const Ny& n : nye) { *n.e->syk = {START, 0, 0, 0, false}; m.nytt.push_back({n.e->id, Trinn::Feber, false, n.fra}); }
	// den som har hatt full tyngde lengst. Barn holder ut en dag til, og dør aldri så lenge en voksen har det like ille
	const En* v = nullptr; bool voksenFull = false; for (const En& e : alle) voksenFull |= !e.dogn.barn && e.syk->full > 0;
	if (!b.dodAlt && voksne > tall::MINST_FOLK) for (const En& e : alle)
	{
		const int n = e.syk->full - e.dogn.barn; if (n <= 1 || (e.dogn.barn && voksenFull)) continue;
		if (!v || n > v->syk->full - v->dogn.barn || (n == v->syk->full - v->dogn.barn && e.id < v->id)) v = &e;
	}
	if (v) { m.dod = v->id; std::erase_if(m.nytt, [&](const Nytt& x) { return x.id == m.dod; }); }
	for (En& e : alle) e.hvem->helse = std::min(e.hvem->helse, HELSE[int(Trinnet(*e.syk))]);
	return m;
}

person::Grunn Humor(const Syk& s, const std::string& naer)
{
	const Trinn t = Trinnet(s); if (t != Trinn::Frisk) return {t == Trinn::Feber ? -6 : t == Trinn::Verre ? -12 : -18, "Has a fever"};
	return naer.empty() ? person::Grunn{0, ""} : person::Grunn{-6, "Worried about " + naer};
}

void Skriv(std::ostream& o, const Syk& s) { o << s.tyngde << ' ' << s.dager << ' ' << s.full << ' ' << s.immun << ' ' << s.ligger << ' '; }
bool Les(std::istream& i, Syk& ut) { Syk s; i >> s.tyngde >> s.dager >> s.full >> s.immun >> s.ligger; if (!i || s.tyngde < 0 || s.tyngde > FULL || s.dager < 0 || s.full < 0 || s.immun < 0) return false; ut = s; return true; }

const char* Navn(Trinn t) { static const char* const N[] = {"Healthy", "Fever", "Very ill", "Dying"}; return N[int(t)]; }
const char* Navn(Valg v) { return v == Valg::Hjemme ? "The sick rest" : "The sick work"; }
const char* Hjelp(Valg v) { return v == Valg::Hjemme ? "The sick rest until they are well. They can still infect the people they live with" : "The sick work slowly, get worse and can infect the people they work with"; }

std::string Tekst(const std::string& navn, const Nytt& n, const std::string& fra)
{
	if (n.trinn == Trinn::Frisk) return navn + " is well again";
	if (n.bedre) return navn + " is getting better";
	if (n.trinn == Trinn::Feber) return fra.empty() ? navn + " has a fever" : navn + " caught the fever from " + fra;
	return navn + (n.trinn == Trinn::Verre ? " is very ill" : " is dying of fever. A healer, warmth and food can still help");
}

std::string Raad(const Syk& s, const Dogn& d, const person::Person& p)
{
	if (Trinnet(s) == Trinn::Frisk) return "";
	if (d.plass >= 0) return "Needs rest";
	if (d.kald) return "Needs a warm bed";
	if (d.sulten) return "Needs food";
	if (!d.lege && !d.urt && Svak(d, p)) return "Too frail to recover without a healer";
	return Endring(s, d, p) < 0 ? "Recovering" : "Rest will help";
}
}
