#include "Byhandel.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::byhandel
{
using nabo::Aerend; using nabo::Bygda; using nabo::Flokk; using nabo::GODS; using nabo::VI;

static bool Finnes(const Verden& v, int by) { return by >= 0 && by < int(v.byer.size()); }
static const Flokk* Flokken(const Verden& v, int id) { for (const Flokk& f : v.flokker) if (f.id == id) return &f; return nullptr; }
static Nytt Lag(Nytt::Slag s, int by, int dag, const Vilkaar& v) { Nytt n; n.slag = s; n.by = by; n.dag = dag; n.v = v; return n; }

// ------------------------------------------------ hva de mangler
Mangel Vet(const Byhandel& b, int by, int dag) { const auto i = b.mangler.find(by); return i == b.mangler.end() || dag - i->second.dag > GAMMELT ? Mangel{} : i->second; }
static Mangel Bildet(const nabo::By& b, int dag, int vinter)
{
	Mangel m; m.dag = dag; int hoy = KNAPT - 1, lav = RIKELIG + 1; for (int g = 0; g < GODS; ++g) { const int p = nabo::Verdi(b, Gods(g), vinter) * 100 / nabo::Vanlig(Gods(g)); if (p > hoy) { hoy = p; m.mangler = g; } if (p < lav) { lav = p; m.mye = g; } } return m;
}
int Pris(const Byhandel& b, const Verden& v, int by, Gods gir, int antall, Gods faar, int dag)
{
	const Mangel m = Vet(b, by, dag); const auto verdi = [&](Gods g) { return 1LL * nabo::Vanlig(g) * (m.mangler == g ? KNAPT : m.mye == g ? RIKELIG : 100); };
	return int(std::clamp<long long>(antall * verdi(gir) * (v.vet[size_t(by)].alliert ? GIR_ALLIERT : GIR) / 100 / verdi(faar), 1, 4 * nabo::BAERER));
}

// ------------------------------------------------ avtalen
Hinder Hindrer(const Byhandel& b, const Verden& v, const Bygda& vi, int by)
{
	if (!Finnes(v, by) || !v.vet[size_t(by)].lever || !v.vet[size_t(by)].kjenner) return Hinder::Ukjent;
	if (b.avtaler.count(by)) return Hinder::Avtale; if (b.spurt.count(by)) return Hinder::Underveis; if (nabo::Reise(v, VI, by, vi) > LANGT) return Hinder::Langt;
	if (const auto i = b.mistenksom.find(by); i != b.mistenksom.end() && i->second > vi.dag) return Hinder::Mistenksom;
	if (v.byer[size_t(by)].Angrepnylig(vi.dag)) return Hinder::Angrep;
	return v.vet[size_t(by)].tillit < TILLIT ? Hinder::Tillit : Hinder::Ingen;
}
bool KanGi(const Bygda& vi, const Vilkaar& v) { return vi.lager[v.gir] - (v.gir == nabo::Mat ? vi.folk * nabo::MAT_VOKSEN : 0) >= v.girAntall; }
void Spoer(Byhandel& b, int by, int flokk, const Vilkaar& v) { b.spurt[by] = {v, flokk}; }
bool ErSpurt(const Byhandel& b, int flokk) { return std::any_of(b.spurt.begin(), b.spurt.end(), [&](const auto& s) { return s.second.flokk == flokk; }); }
bool Slutt(Byhandel& b, int by, bool slutt) { const auto i = b.avtaler.find(by); if (i == b.avtaler.end() || i->second.slutt == slutt) return false; i->second.slutt = slutt; return true; }

Nytt Svaret(Byhandel& b, Verden& v, int by, int dag)
{
	const auto i = b.spurt.find(by); Nytt n; n.slag = Nytt::Nei; n.by = by; n.dag = dag; if (i == b.spurt.end()) return n;
	n.v = i->second.v; b.spurt.erase(i); const nabo::By& q = v.byer[size_t(by)]; const Vilkaar& k = n.v; const auto m = b.mistenksom.find(by);
	n.hvorfor = !q.lever ? Avslag::Borte : q.tillit < TILLIT || q.Angrepnylig(dag) || (m != b.mistenksom.end() && m->second > dag) ? Avslag::Tillit
		: q.lager[k.faar] - (k.faar == nabo::Mat ? q.MatPerDag() * 3 : 0) < k.faarAntall ? Avslag::Lager
		: 100LL * nabo::Verdi(q, k.gir) * k.girAntall < 1LL * GODTAR * nabo::Verdi(q, k.faar) * k.faarAntall ? Avslag::Pris : Avslag::Ingen;
	if (n.hvorfor == Avslag::Ingen) { n.slag = Nytt::Ja; Avtale a; a.v = k; a.siden = dag; a.neste = dag + HVER; b.avtaler[by] = a; } return n;
}

std::vector<Nytt> Bytt(Byhandel& b, Verden& v, const Bygda& vi)
{
	std::vector<Nytt> ut; Bygda na = vi;
	for (auto i = b.avtaler.begin(); i != b.avtaler.end();)
	{
		Avtale& a = i->second; const int by = i->first; if (a.venter < 0 || !KanGi(na, a.v) || !nabo::Lever(v, na, a.flokk, a.v.gir, a.v.girAntall)) { ++i; continue; }
		na.lager[a.v.gir] -= a.v.girAntall; a.flokk = a.venter = -1; a.uteblitt = 0; ++a.handler; while (a.neste <= vi.dag) a.neste += HVER; ut.push_back(Lag(Nytt::Byttet, by, vi.dag, a.v));
		if (a.slutt) { ut.push_back(Lag(Nytt::Ferdig, by, vi.dag, a.v)); i = b.avtaler.erase(i); } else ++i;
	}
	return ut;
}

// Bygda holdt ikke det den lovet. Vennene deres får også høre det
static void Svik(Byhandel& b, Verden& v, int by, int dag)
{
	nabo::Mistet(v, by, SVIKET); int& til = b.mistenksom[by]; til = std::max(til, dag + MISTENKSOM);
	for (const int i : v.byer[size_t(by)].naboer) if (v.byer[size_t(i)].lever && v.byer[size_t(i)].kjenner && v.Venn(by, i) > 0) { nabo::Mistet(v, i, NABOENE); int& n = b.mistenksom[i]; n = std::max(n, dag + NABOER_MISTENKSOMME); }
}
std::vector<Nytt> Frist(Byhandel& b, Verden& v, const Bygda& vi)
{
	std::vector<Nytt> ut = Bytt(b, v, vi);
	for (auto i = b.avtaler.begin(); i != b.avtaler.end();) if (i->second.venter >= 0 && i->second.venter < vi.dag) { Svik(b, v, i->first, vi.dag); ut.push_back(Lag(Nytt::Sviktet, i->first, vi.dag, i->second.v)); i = b.avtaler.erase(i); } else ++i;
	return ut;
}

std::vector<Nytt> NyMorgen(Byhandel& b, Verden& v, const Bygda& vi)
{
	std::vector<Nytt> ut; const int dag = vi.dag; std::erase_if(b.mistenksom, [&](const auto& m) { return m.second <= dag; }); std::erase_if(b.spurt, [&](const auto& s) { return !Flokken(v, s.second.flokk); });
	for (auto i = b.avtaler.begin(); i != b.avtaler.end();)
	{
		const int by = i->first; Avtale& a = i->second; bool vi_angrep = false, de_angriper = false;
		for (const Flokk& f : v.flokker) if (f.aerend == Aerend::Angrep) { vi_angrep |= f.fra == VI && f.til == by && (f.hjem || f.slaass); de_angriper |= f.fra == by && f.til == VI && f.sett; }
		if (vi_angrep) { Svik(b, v, by, dag); ut.push_back(Lag(Nytt::Krig, by, dag, a.v)); i = b.avtaler.erase(i); continue; }
		const Flokk* f = a.flokk >= 0 ? Flokken(v, a.flokk) : nullptr; if (!f || f->hjem) { a.flokk = a.venter = -1; f = nullptr; }
		if (f && f->vist && a.venter < 0) a.venter = dag;
		bool over = (de_angriper || v.byer[size_t(by)].Angrepnylig(dag)) && !f; if (!f && dag >= a.neste) { while (a.neste <= dag) a.neste += HVER; ut.push_back(Lag(Nytt::Uteble, by, dag, a.v)); over |= ++a.uteblitt >= UTEBLIR; }
		if (over) { ut.push_back(Lag(Nytt::Over, by, dag, a.v)); i = b.avtaler.erase(i); continue; }
		if (!f && dag + nabo::Reise(v, by, VI, vi) == a.neste) a.flokk = nabo::SendAvtalt(v, vi, by, a.v.faar, a.v.faarAntall);
		++i;
	}
	// de som har vært der, eller kommer derfra, sier hva de mangler. Bare én slik beskjed om dagen, om den nærmeste
	Nytt nytt; int naermest = LANGT + 1; for (int i = 0; i < int(v.byer.size()); ++i)
	{
		const nabo::Vet& k = v.vet[size_t(i)]; const auto g = b.mangler.find(i); if (k.dag < 0 || (g != b.mangler.end() && g->second.dag >= k.dag)) continue; if (!k.lever) { if (g != b.mangler.end()) b.mangler.erase(g); continue; }
		const Mangel foer = Vet(b, i, dag), m = Bildet(v.byer[size_t(i)], k.dag, vi.vinter); b.mangler[i] = m; const int reise = nabo::Reise(v, VI, i, vi);
		if (m.mangler >= 0 && m.mangler != foer.mangler && k.kjenner && reise < naermest) { naermest = reise; nytt = Lag(Nytt::Mangler, i, k.dag, {}); nytt.v.gir = Gods(m.mangler); }
	}
	if (nytt.by >= 0) ut.push_back(nytt); return ut;
}

// ------------------------------------------------ lagring
static void Skriv(std::ostream& o, const Vilkaar& v) { o << int(v.gir) << ' ' << v.girAntall << ' ' << int(v.faar) << ' ' << v.faarAntall << ' '; }
static bool Les(std::istream& i, Vilkaar& v) { int g = 0, f = 0; i >> g >> v.girAntall >> f >> v.faarAntall; if (!i || g < 0 || g >= GODS || f < 0 || f >= GODS || g == f || v.girAntall < 1 || v.faarAntall < 1) return false; v.gir = Gods(g); v.faar = Gods(f); return true; }
void Skriv(std::ostream& o, const Byhandel& b)
{
	o << b.avtaler.size() << ' '; for (const auto& [by, a] : b.avtaler) { o << by << ' '; Skriv(o, a.v); o << a.siden << ' ' << a.neste << ' ' << a.flokk << ' ' << a.venter << ' ' << a.uteblitt << ' ' << a.handler << ' ' << a.slutt << ' '; }
	o << b.spurt.size() << ' '; for (const auto& [by, s] : b.spurt) { o << by << ' '; Skriv(o, s.v); o << s.flokk << ' '; }
	o << b.mistenksom.size() << ' '; for (const auto& [by, dag] : b.mistenksom) o << by << ' ' << dag << ' ';
	o << b.mangler.size() << ' '; for (const auto& [by, m] : b.mangler) o << by << ' ' << m.dag << ' ' << m.mangler << ' ' << m.mye << ' ';
}
bool Les(std::istream& i, Byhandel& ut, int byer)
{
	Byhandel b; int n = 0, by = 0; const auto antall = [&] { i >> n; return i && n >= 0 && n <= byer; }; const auto neste = [&] { i >> by; return i && by >= 0 && by < byer; }; const auto vare = [](int g) { return g >= -1 && g < GODS; };
	if (!antall()) return false; for (int k = n; k > 0; --k) { Avtale a; if (!neste() || !Les(i, a.v)) return false; i >> a.siden >> a.neste >> a.flokk >> a.venter >> a.uteblitt >> a.handler >> a.slutt; if (!i || a.uteblitt < 0 || a.handler < 0 || !b.avtaler.emplace(by, a).second) return false; }
	if (!antall()) return false; for (int k = n; k > 0; --k) { Spurt s; if (!neste() || !Les(i, s.v)) return false; i >> s.flokk; if (!i || !b.spurt.emplace(by, s).second) return false; }
	if (!antall()) return false; for (int k = n; k > 0; --k) { int dag = 0; if (!neste()) return false; i >> dag; if (!i || !b.mistenksom.emplace(by, dag).second) return false; }
	if (!antall()) return false; for (int k = n; k > 0; --k) { Mangel m; if (!neste()) return false; i >> m.dag >> m.mangler >> m.mye; if (!i || !vare(m.mangler) || !vare(m.mye) || !b.mangler.emplace(by, m).second) return false; }
	ut = std::move(b); return true;
}

// ------------------------------------------------ tekst
static std::string Varer(int n, Gods g) { return std::to_string(n) + " " + nabo::Tekst(g); }
std::string Tekst(const Verden& v, const Nytt& n)
{
	const std::string by = v.byer[size_t(n.by)].navn, gir = Varer(n.v.girAntall, n.v.gir), faar = Varer(n.v.faarAntall, n.v.faar);
	switch (n.slag)
	{
	case Nytt::Ja: return by + " said yes. Every season they bring " + faar + ", and we give them " + gir;
	case Nytt::Nei:
		switch (n.hvorfor) { case Avslag::Borte: return "No one lives in " + by + " any more, so there was no one to make a deal with"; case Avslag::Tillit: return by + " said no. They don't trust us enough to make a deal"; case Avslag::Lager: return by + " said no. They don't have " + faar + " to spare"; default: return by + " said no. They want more than " + gir + " for " + faar; }
	case Nytt::Byttet: return "The trade with " + by + " went as agreed. We got " + faar + " for " + gir;
	case Nytt::Venter: return by + " came with " + faar + ", but we can't give them the " + gir + " we promised. They wait until tomorrow morning";
	case Nytt::Sviktet: return "We broke the deal with " + by + ". They went home without the " + gir + " we promised, and their friends will hear of it";
	case Nytt::Krig: return "The trade deal with " + by + " ended when we attacked them";
	case Nytt::Uteble: return "No one came from " + by + " with the " + faar + " they promised. We don't know why";
	case Nytt::Over: return "The trade deal with " + by + " is over. They have stopped coming";
	case Nytt::Ferdig: return "That was the last trade with " + by + ". We parted as friends";
	default: return by + " is short of " + nabo::Tekst(n.v.gir) + ", and will pay well for it";
	}
}
const char* Tekst(Hinder h)
{
	switch (h) { case Hinder::Ukjent: return "They must know us first"; case Hinder::Langt: return "They live too far away to come every season"; case Hinder::Tillit: return "They must trust us more"; case Hinder::Angrep: return "They attacked us not long ago. Make peace first"; case Hinder::Mistenksom: return "They have heard that we broke a deal"; case Hinder::Underveis: return "Our messenger is on the way"; case Hinder::Avtale: return "We have a deal already"; default: return ""; }
}
nabo::Nyhet::Slag Slaget(const Nytt& n)
{
	using nabo::Nyhet; switch (n.slag) { case Nytt::Ja: case Nytt::Byttet: case Nytt::Ferdig: return Nyhet::Avtalt; case Nytt::Sviktet: case Nytt::Krig: case Nytt::Venter: return Nyhet::Brutt_avtale; case Nytt::Mangler: return Nyhet::Mangler; default: return Nyhet::Uteble; }
}
}
