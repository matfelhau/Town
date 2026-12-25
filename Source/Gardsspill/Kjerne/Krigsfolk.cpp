#include "Krigsfolk.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::krigsfolk
{
using person::Aarsak; using person::Akse; using person::Forhold; using person::Saer; using H = Hendelse;
static_assert(TRIVES > 30 && ROMMER < 30 && FANGEHELSE > FORVERRES, "en ny fange verken blir eller rømmer med en gang, og det er tid til å hente en lege");

static int Slump(uint32_t& s, int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(std::max(1, n))); }
static bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
static En* Finn(std::vector<En>& alle, int id) { for (En& e : alle) if (e.id == id) return &e; return nullptr; }
static int Trekk(const En& e, Akse a) { return e.hvem->trekk[int(a)]; }
static bool Slekt(const En& e, int id) { return e.partner == id || Har(e.foreldre, id) || Har(e.barn, id) || Har(e.familie, id); }
static bool Glad(const En& e, int id) { return Slekt(e, id) || person::Til(*e.hvem, id) >= Forhold::Venn; }
static Fange* Finn(Krigsfolk& k, Fremmed f) { for (Fange& x : k.fanger) if (x.hvem == f) return &x; return nullptr; }

// ------------------------------------------------ før de går
int Nektsjanse(const Krigsfolk& k, const Person& p, int id, const Hevner& h, int by, bool hjemme, int raad)
{
	const int sint = hevn::MotBy(h, id, by), mot = p.trekk[int(Akse::Mot)]; if (sint >= hevn::HEVN) return 0;
	const int n = std::max(0, (mot < 0 ? 35 : mot > 0 ? 0 : 8) + Tyngde(k, id) / 2 - sint / 3), med = n - n * std::clamp(raad, -RAAD, RAAD) / (2 * RAAD); return hjemme ? med / 4 : med;
}
std::vector<H> Kalt(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, const std::vector<int>& hvem, int by, bool hjemme, int dag, std::vector<int>& nekter, const std::function<int(int)>& raad)
{
	std::vector<H> ut; nekter.clear();
	for (const int id : hvem)
	{
		const En* e = Finn(alle, id); if (!e) continue;
		if (!e->voksen) { nekter.push_back(id); continue; } // barn er aldri med
		if (hevn::MotBy(h, id, by) >= hevn::HEVN) continue;
		if (Slump(k.rng, 100) >= Nektsjanse(k, *e->hvem, id, h, by, hjemme, raad ? raad(id) : 0)) continue;
		nekter.push_back(id); ut.push_back({H::Nekter, id, -1, by, 0, ""});
	}
	for (const int id : nekter)
	{
		En* e = Finn(alle, id); if (!e->voksen) continue;
		En* venn = nullptr; for (En& v : alle) if (v.id != id && v.voksen && !Har(nekter, v.id) && Glad(v, id) && (!venn || person::Til(*v.hvem, id) > person::Til(*venn->hvem, id))) venn = &v;
		if (venn) { person::Endre(*e->hvem, venn->id, venn->navn, SKJULER, Aarsak::Hjelp, dag); ut.push_back({H::Skjuler, venn->id, id, by, 0, ""}); }
		for (En& v : alle) if (v.voksen && v.id != id && !Har(nekter, v.id) && !Glad(v, id) && (Trekk(v, Akse::Mot) > 0 || hevn::MotBy(h, v.id, by) >= hevn::HEVN)) person::Endre(*v.hvem, id, e->navn, -FEIG, Aarsak::Krig, dag);
	}
	return ut;
}

// ------------------------------------------------ mens de er ute
void Dro(Krigsfolk& k, int flokk, int by, const std::vector<int>& hvem, int dag, int reise) { Ute u; u.flokk = flokk; u.by = by; u.gikk = dag; u.framme = dag + std::max(1, reise); u.hvem = hvem; k.ute.push_back(u); }
void Falt(Krigsfolk& k, int flokk, int id, const std::string& navn, int by, int dag)
{
	k.falne.push_back({navn, by, dag}); for (Ute& u : k.ute) if (u.flokk == flokk && Har(u.hvem, id)) { std::erase(u.hvem, id); u.falt.push_back(id); u.meldt = false; }
}
bool Kjent(const Krigsfolk& k, int falt)
{
	for (const Gjemt& g : k.gjemt) if (g.falt == falt) return false;
	return std::none_of(k.ute.begin(), k.ute.end(), [&](const Ute& u) { return Har(u.falt, falt); });
}
static void Fant(std::vector<En>& alle, const Gjemt& g, int dag, std::vector<H>& ut) // de som sto den døde nær, liker dårlig at noen holdt det skjult
{
	const En* s = Finn(alle, g.hvem); if (!s) return;
	const En* verst = nullptr; for (En& e : alle) if (e.id != g.hvem && Slekt(e, g.falt)) { person::Endre(*e.hvem, g.hvem, s->navn, e.partner == g.falt ? -20 : -10, Aarsak::Svik, dag); if (!verst || e.partner == g.falt) verst = &e; }
	if (verst) ut.push_back({H::Funnet, g.hvem, verst->id, -1, 0, ""});
}
std::vector<H> KomHjem(Krigsfolk& k, std::vector<En>& alle, int flokk, int dag)
{
	std::vector<H> ut; const auto u = std::find_if(k.ute.begin(), k.ute.end(), [&](const Ute& x) { return x.flokk == flokk; }); if (u == k.ute.end()) return ut;
	const std::vector<int> falt = u->falt; k.ute.erase(u); std::erase_if(k.post, [&](const Post& p) { return p.flokk == flokk; });
	for (const Gjemt& g : k.gjemt) if (Har(falt, g.falt)) Fant(alle, g, dag, ut);
	std::erase_if(k.gjemt, [&](const Gjemt& g) { return Har(falt, g.falt); }); return ut;
}
static void Lest(Krigsfolk& k, std::vector<En>& alle, const Post& p, int dag, std::vector<H>& ut)
{
	En* e = Finn(alle, p.til); if (!e) { for (En& x : alle) if (x.voksen && std::none_of(k.ute.begin(), k.ute.end(), [&](const Ute& u) { return Har(u.hvem, x.id); })) { e = &x; break; } if (!e) return; }
	const int by = [&] { for (const Ute& u : k.ute) if (u.flokk == p.flokk) return u.by; return -1; }();
	if (p.falt.empty())
	{
		const bool alene = Trekk(*e, Akse::Selskap) < 0; for (const En& x : alle) if (x.id == e->id || Slekt(x, p.fra) || !alene) k.glad[x.id] = dag + GLEDE; // den stille leser det bare for familien
		if (!alene) ut.push_back({H::BrevLest, e->id, p.fra, by, 0, ""}); return;
	}
	const auto kjent = [&](int id) { for (Ute& u : k.ute) if (u.flokk == p.flokk) std::erase(u.falt, id); };
	for (const int id : p.falt)
	{
		bool andre = false; for (const En& x : alle) andre |= x.id != e->id && Slekt(x, id);
		const bool gjemmer = andre && (Trekk(*e, Akse::Mot) < 0 || (Trekk(*e, Akse::Selskap) < 0 && Slump(k.rng, 2) == 0)); // den som gruer seg for å si det
		if (gjemmer) { k.gjemt.push_back({e->id, id}); ut.push_back({H::BrevGjemt, e->id, id, by, 0, ""}); } else { kjent(id); ut.push_back({H::BrevLest, e->id, id, by, 1, ""}); }
	}
}
bool Overtar(int hjemme, int ute) { return ute > 0 && ute * 2 >= hjemme; }
int Hjelp(const Krigsfolk& k, bool barn, int alder) { return !k.overtar ? 0 : !barn ? GAMMELHAND : alder * 2 < person::AAR ? 0 : BARNEHAND; }

// ------------------------------------------------ etter et slag
std::vector<H> EtterSlag(Krigsfolk& k, std::vector<En>& alle, const std::vector<Opplevd>& opplevd, const std::vector<int>& falt, int by, int dag)
{
	std::vector<H> ut; Slaass(k, by, dag); std::vector<const Opplevd*> helter;
	for (const Opplevd& o : opplevd)
	{
		En* e = Finn(alle, o.hvem); if (!e || Har(falt, o.hvem)) continue;
		int n = std::min(2, o.drepte) * DREPTE + std::min(2, o.uskyldige) * USKYLDIG + (o.saaret ? SAARET : 0) + (o.gjemte ? GJEMTE : 0); for (const int f : falt) if (Glad(*e, f)) { n += VENN_FALT; break; }
		n = Trekk(*e, Akse::Mot) > 0 ? n * 3 / 4 : Trekk(*e, Akse::Mot) < 0 ? n * 5 / 4 : n; if (n > 0) { Minne& m = k.minner[o.hvem]; m.tyngde = std::min(100, m.tyngde + n); m.verst = std::max(m.verst, m.tyngde); }
		if (o.reddet >= HELT) helter.push_back(&o);
	}
	for (const Opplevd* o : helter)
	{
		En& e = *Finn(alle, o->hvem); const bool stille = e.hvem->saertrekk == Saer::StilleHelt || Trekk(e, Akse::Selskap) < 0;
		person::Takk(*e.hvem, dag); k.ros[e.id] = {dag + HELT_DAGER, stille}; for (En& v : alle) if (v.id != e.id) person::Endre(*v.hvem, e.id, e.navn, 8, Aarsak::Hjelp, dag);
		ut.push_back({stille ? H::StilleHelt : H::Helt, e.id, -1, by, o->reddet, ""});
	}
	return ut;
}
int Tyngde(const Krigsfolk& k, int id) { const auto m = k.minner.find(id); return m == k.minner.end() ? 0 : m->second.tyngde; }
bool Vaakner(Krigsfolk& k, int id) { const int n = Tyngde(k, id); return n >= PLAGET && Slump(k.rng, 150) < n; }
bool Skvetter(const Krigsfolk& k, int id) { return Tyngde(k, id) >= PLAGET; }

// ------------------------------------------------ fanger og leger
void NyFange(Krigsfolk& k, Fremmed hvem, const std::string& navn, int by, bool saaret, int dag) { if (hvem.nr && !Finn(k, hvem)) k.fanger.push_back({hvem, by, navn, dag, saaret ? FANGEHELSE : 100, 30, -1, false}); }
std::vector<H> Lege(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, Fremmed fange, int lege, int dag)
{
	Fange* f = Finn(k, fange); En* e = Finn(alle, lege); if (!f || !e || !e->voksen || f->helse >= 100 || f->hjulpet) return {};
	const int sint = std::max(hevn::MotBy(h, lege, f->by), hevn::MotFiende(h, lege, fange)); const bool god = e->hvem->saertrekk == Saer::Gavmild, ja = sint < (god ? 90 : LEGE_NEI);
	if (ja) { f->lege = lege; f->hjulpet = true; f->trives = std::min(100, f->trives + 20); }
	for (En& v : alle) if (v.voksen && v.id != lege)
	{
		const int s = hevn::MotBy(h, v.id, f->by); const bool snill = v.hvem->saertrekk == Saer::Gavmild || Trekk(v, Akse::Selskap) > 0;
		if (ja && s >= hevn::HUSKER) person::Endre(*v.hvem, lege, e->navn, Glad(v, lege) ? -4 : -8, Aarsak::Krig, dag); else if (s < hevn::HUSKER && snill) person::Endre(*v.hvem, lege, e->navn, ja ? 4 : -4, ja ? Aarsak::Hjelp : Aarsak::Krig, dag);
	}
	return {{ja ? H::Hjelper : H::VilIkke, lege, -1, f->by, 0, f->navn}};
}
bool Behandle(Krigsfolk& k, Fremmed fange, bool mat, bool varme) { Fange* f = Finn(k, fange); if (!f) return false; f->trives = std::clamp(f->trives + (mat ? 2 : -6) + (varme ? 1 : -2), 0, 100); return true; }

// ------------------------------------------------ folk på flukt, og venner i andre byer
Stemmer Flukt(const std::vector<En>& alle, const Hevner& h, int by, int antall, int barn, int dagermat)
{
	Stemmer s; if (antall <= 0) return s;
	for (const En& e : alle) if (e.voksen)
	{
		const int n = 10 + 20 * barn / antall + (e.hvem->saertrekk == Saer::Gavmild ? 40 : 0) + Trekk(e, Akse::Selskap) * 10 + (e.barn.empty() ? 0 : 5) + std::min(20, dagermat * 2 - 20) - hevn::MotBy(h, e.id, by) / 2 - 20 * antall / int(alle.size() + 1);
		++(n > 0 ? s.ja : s.nei);
	}
	return s;
}
void Mottok(Krigsfolk& k, const std::vector<En>& alle, const Hevner& h, int by, const std::vector<std::pair<Fremmed, std::string>>& gjester)
{
	std::vector<const En*> kan; for (const En& e : alle) if (e.voksen && hevn::MotBy(h, e.id, by) < hevn::HUSKER) kan.push_back(&e);
	if (kan.empty()) return;
	for (const auto& [hvem, navn] : gjester)
	{
		if (!hvem.nr) continue;
		// den de kjenner fra før, ellers noen som liker å prate
		const En* e = nullptr; for (const Venn& v : k.venner) if (v.til == hvem) for (const En* x : kan) if (x->id == v.hvem) e = x;
		if (!e) { e = kan[size_t(Slump(k.rng, int(kan.size())))]; if (Trekk(*e, Akse::Selskap) < 0) continue; }
		auto v = std::find_if(k.venner.begin(), k.venner.end(), [&](const Venn& x) { return x.hvem == e->id && x.til == hvem; }); if (v == k.venner.end()) { k.venner.push_back({e->id, hvem, by, navn, 0}); v = k.venner.end() - 1; }
		v->tall = std::min(100, v->tall + 10 + 5 * Trekk(*e, Akse::Selskap) + Slump(k.rng, 6));
	}
}
bool Krig(const Krigsfolk& k, int by, int dag) { const auto i = k.krig.find(by); return i != k.krig.end() && dag - i->second < KRIG; }
void Slaass(Krigsfolk& k, int by, int dag) { k.krig[by] = dag; }
static void Reist(Krigsfolk& k, std::vector<H>& ut)
{
	if (!k.krig.empty() || k.falne.empty() || !k.ute.empty()) return;
	const int n = int(k.falne.size()), by = k.falne.back().by; k.stein.insert(k.stein.end(), k.falne.begin(), k.falne.end()); k.falne.clear(); ut.push_back({H::Stein, -1, -1, by, n, ""});
}
std::vector<H> Fred(Krigsfolk& k, std::vector<En>&, int by, int)
{
	std::vector<H> ut; if (!k.krig.erase(by)) return ut;
	ut.push_back({H::Fred, -1, -1, by, 0, ""}); for (const Fange& f : k.fanger) if (f.by == by) ut.push_back({f.trives >= TRIVES ? H::Blir : H::Hjem, f.lege, -1, by, f.hvem.nr, f.navn});
	std::erase_if(k.fanger, [&](const Fange& f) { return f.by == by; }); Reist(k, ut); return ut;
}

// ------------------------------------------------ hver dag
void Ov(Krigsfolk& k) { k.ovelse = std::min(100, k.ovelse + OVE); }
std::vector<H> NyMorgen(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, int dag)
{
	std::vector<H> ut; k.ovelse = std::max(0, k.ovelse - 1);
	// brevene. En løper går dobbelt så fort som flokken, så nytt om de falne kommer før de andre
	for (Ute& u : k.ute)
	{
		if (u.hvem.empty()) continue;
		const bool daarlig = !u.falt.empty() && !u.meldt; if (!daarlig && (dag <= u.gikk || (dag - u.gikk) % BREV || dag > u.framme)) continue;
		const int vei = std::min(dag, u.framme) - u.gikk, fra = u.hvem[size_t(Slump(k.rng, int(u.hvem.size())))]; const int om = daarlig ? u.falt.front() : fra; int til = -1; // til den som står nærmest og er hjemme
		int best = -1; for (const En& e : alle) if (e.voksen && !Har(u.hvem, e.id)) if (const int n = e.partner == om ? 4 : Har(e.barn, om) || Har(e.foreldre, om) ? 3 : Slekt(e, om) ? 2 : Glad(e, om) ? 1 : 0; n > best) { best = n; til = e.id; }
		if (til < 0) continue;
		k.post.push_back({u.flokk, fra, til, dag + std::max(1, (vei + 1) / 2), daarlig ? u.falt : std::vector<int>{}}); if (daarlig) u.meldt = true;
	}
	for (const Post& p : std::vector<Post>(k.post)) if (p.dag <= dag) Lest(k, alle, p, dag, ut);
	std::erase_if(k.post, [&](const Post& p) { return p.dag <= dag; }); std::erase_if(k.glad, [&](const auto& x) { return x.second <= dag; }); std::erase_if(k.ros, [&](const auto& x) { return x.second.til <= dag; });
	// minnene slipper litt etter litt, og fortere for den som har noen å snakke med
	for (auto& [id, m] : k.minner) { const En* e = Finn(alle, id); m.tyngde -= 1 + (e && (e->partner >= 0 || person::Venner(*e->hvem) > 0) ? dag % 2 : 0); if (m.tyngde <= 0 && m.verst >= PLAGET && e) ut.push_back({H::Bedre, id, -1, -1, 0, ""}); }
	std::erase_if(k.minner, [](const auto& x) { return x.second.tyngde <= 0; });
	// hvem som gjør arbeidet
	int ute = 0, voksne = 0; for (const Ute& u : k.ute) ute += int(u.hvem.size()); for (const En& e : alle) voksne += e.voksen;
	const bool over = Overtar(std::max(0, voksne - ute), ute); if (over && !k.overtar) ut.push_back({H::Overtar, -1, -1, -1, ute, ""}); k.overtar = over;
	// fangene
	for (Fange& f : k.fanger)
	{
		if (f.hjulpet) f.helse = std::min(100, f.helse + 10); else if (f.helse < 100) f.helse -= FORVERRES;
		if (f.helse <= 0) ut.push_back({H::Dode, -1, -1, f.by, f.hvem.nr, f.navn}); else if (f.trives <= ROMMER && f.helse >= 50 && Slump(k.rng, 3) == 0) { f.helse = 0; ut.push_back({H::Rommer, -1, -1, f.by, f.hvem.nr, f.navn}); }
	}
	std::erase_if(k.fanger, [](const Fange& f) { return f.helse <= 0; });
	// to venner på hver sin side. Den som er sint, sier ikke unnskyld, og ingen går når bygda er rasende
	std::vector<int> slutt; for (const auto& [by, sist] : k.krig)
	{
		if (dag - sist >= KRIG) { slutt.push_back(by); continue; }
		if (dag - sist < 2 || hevn::Stemning(h, alle, by) >= hevn::HEVN) continue;
		Venn* best = nullptr; for (Venn& v : k.venner) if (v.by == by && v.tall >= VENN_UTE && hevn::MotBy(h, v.hvem, by) < hevn::HUSKER && Finn(alle, v.hvem) && std::none_of(k.ute.begin(), k.ute.end(), [&](const Ute& u) { return Har(u.hvem, v.hvem); }) && (!best || v.tall > best->tall)) best = &v;
		if (best && Slump(k.rng, 300) < best->tall + 20 * Trekk(*Finn(alle, best->hvem), Akse::Mot)) { ut.push_back({H::Unnskyld, best->hvem, -1, by, best->til.nr, best->navn}); best->tall -= 10; }
	}
	for (const int by : slutt) for (const H& x : Fred(k, alle, by, dag)) ut.push_back(x);
	Reist(k, ut); return ut;
}
void Borte(Krigsfolk& k, int id)
{
	k.minner.erase(id); k.ros.erase(id); k.glad.erase(id); std::erase_if(k.venner, [&](const Venn& v) { return v.hvem == id; }); std::erase_if(k.gjemt, [&](const Gjemt& g) { return g.hvem == id; });
	for (Fange& f : k.fanger) if (f.lege == id) f.lege = -1; for (Ute& u : k.ute) std::erase(u.hvem, id);
}

person::Grunn Humor(const Krigsfolk& k, int id, int dag)
{
	person::Grunn g{0, ""}; const auto med = [&](int n, const char* t) { if (std::abs(n) > std::abs(g.poeng)) g = {n, t}; };
	if (const int n = Tyngde(k, id); n >= PLAGET) med(-4 - n / 15, "Haunted by the fighting");
	if (const auto r = k.ros.find(id); r != k.ros.end() && dag < r->second.til) med(r->second.stille ? -3 : 7, r->second.stille ? "Wants no praise" : "Hailed as a hero");
	if (const auto b = k.glad.find(id); b != k.glad.end() && dag < b->second) med(4, "A letter came");
	for (const Gjemt& x : k.gjemt) if (x.hvem == id) med(-6, "Is hiding bad news");
	return g;
}

// ------------------------------------------------ lagring. Et tomt navn skrives som en strek, og mellomrom som understrek
void Skriv(std::ostream& o, const Krigsfolk& k)
{
	const auto ord = [](std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? std::string("-") : s; }; const auto tall = [&](const std::vector<int>& v) { o << v.size() << ' '; for (const int x : v) o << x << ' '; };
	o << "KRIGSFOLK 1 " << k.rng << ' ' << k.ovelse << ' ' << k.overtar << ' ' << k.krig.size() << ' '; for (const auto& [by, d] : k.krig) o << by << ' ' << d << ' ';
	o << k.ute.size() << ' '; for (const Ute& u : k.ute) { o << u.flokk << ' ' << u.by << ' ' << u.gikk << ' ' << u.framme << ' ' << u.meldt << ' '; tall(u.hvem); tall(u.falt); }
	o << k.post.size() << ' '; for (const Post& p : k.post) { o << p.flokk << ' ' << p.fra << ' ' << p.til << ' ' << p.dag << ' '; tall(p.falt); }
	o << k.gjemt.size() << ' '; for (const Gjemt& g : k.gjemt) o << g.hvem << ' ' << g.falt << ' ';
	o << k.glad.size() << ' '; for (const auto& [id, d] : k.glad) o << id << ' ' << d << ' ';
	o << k.minner.size() << ' '; for (const auto& [id, m] : k.minner) o << id << ' ' << m.tyngde << ' ' << m.verst << ' ';
	o << k.ros.size() << ' '; for (const auto& [id, r] : k.ros) o << id << ' ' << r.til << ' ' << r.stille << ' ';
	o << k.fanger.size() << ' '; for (const Fange& f : k.fanger) o << f.hvem.fro << ' ' << f.hvem.nr << ' ' << f.by << ' ' << ord(f.navn) << ' ' << f.siden << ' ' << f.helse << ' ' << f.trives << ' ' << f.lege << ' ' << f.hjulpet << ' ';
	o << k.venner.size() << ' '; for (const Venn& v : k.venner) o << v.hvem << ' ' << v.til.fro << ' ' << v.til.nr << ' ' << v.by << ' ' << ord(v.navn) << ' ' << v.tall << ' ';
	for (const auto* l : {&k.falne, &k.stein}) { o << l->size() << ' '; for (const Navn& n : *l) o << ord(n.navn) << ' ' << n.by << ' ' << n.dag << ' '; }
}
bool Les(std::istream& i, Krigsfolk& ut)
{
	Krigsfolk k; std::string t; int u = 0, n = 0; i >> t >> u >> k.rng >> k.ovelse >> k.overtar; if (!i || t != "KRIGSFOLK" || u != 1 || k.ovelse < 0 || k.ovelse > 100) return false;
	const auto antall = [&] { n = -1; i >> n; return i && n >= 0 && n <= 100000; }; const auto ord = [&](std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); };
	const auto tall = [&](std::vector<int>& v) { int m = -1; i >> m; if (!i || m < 0 || m > 100000) return false; while (m-- && i) { int x = 0; i >> x; v.push_back(x); } return bool(i); };
	if (!antall()) return false; while (n-- && i) { int by = 0, d = 0; i >> by >> d; k.krig[by] = d; }
	if (!antall()) return false; while (n-- && i) { Ute x; i >> x.flokk >> x.by >> x.gikk >> x.framme >> x.meldt; if (!tall(x.hvem) || !tall(x.falt)) return false; k.ute.push_back(x); }
	if (!antall()) return false; while (n-- && i) { Post x; i >> x.flokk >> x.fra >> x.til >> x.dag; if (!tall(x.falt)) return false; k.post.push_back(x); }
	if (!antall()) return false; while (n-- && i) { Gjemt x; i >> x.hvem >> x.falt; k.gjemt.push_back(x); }
	if (!antall()) return false; while (n-- && i) { int id = 0, d = 0; i >> id >> d; k.glad[id] = d; }
	if (!antall()) return false; while (n-- && i) { int id = 0; Minne x; i >> id >> x.tyngde >> x.verst; if (x.tyngde < 0 || x.tyngde > 100) return false; k.minner[id] = x; }
	if (!antall()) return false; while (n-- && i) { int id = 0; Ros x; i >> id >> x.til >> x.stille; k.ros[id] = x; }
	if (!antall()) return false; while (n-- && i) { Fange x; i >> x.hvem.fro >> x.hvem.nr >> x.by; ord(x.navn); i >> x.siden >> x.helse >> x.trives >> x.lege >> x.hjulpet; if (x.helse < 0 || x.helse > 100 || x.trives < 0 || x.trives > 100) return false; k.fanger.push_back(x); }
	if (!antall()) return false; while (n-- && i) { Venn x; i >> x.hvem >> x.til.fro >> x.til.nr >> x.by; ord(x.navn); i >> x.tall; k.venner.push_back(x); }
	for (auto* l : {&k.falne, &k.stein}) { if (!antall()) return false; while (n-- && i) { Navn x; ord(x.navn); i >> x.by >> x.dag; l->push_back(x); } }
	if (!i) return false; ut = std::move(k); return true;
}

// ------------------------------------------------ tekst
std::string Tekst(const H& h, const std::string& a, const std::string& b, const std::string& by)
{
	const std::string fange = h.fremmed.empty() ? "a prisoner" : h.fremmed, n = std::to_string(h.tall);
	switch (h.slag)
	{
	case H::Nekter: return a + " refuses to fight " + by;
	case H::Skjuler: return a + " covers for " + b + ", who will not fight";
	case H::BrevLest: return h.tall ? a + " reads a letter out loud. " + b + " is not coming home" : a + " reads a letter from " + b + " out loud";
	case H::Funnet: return b + " found the letter " + a + " had been hiding";
	case H::Hjelper: return a + " tends to " + fange + " of " + by + ". Not everyone likes it";
	case H::VilIkke: return a + " will not help " + fange + " of " + by;
	case H::Dode: return fange + " of " + by + " died of their wounds";
	case H::Rommer: return fange + " of " + by + " has run away";
	case H::Blir: return fange + " of " + by + " wants to stay with us";
	case H::Hjem: return fange + " went home to " + by;
	case H::Helt: return a + " saved " + n + " people. Everyone wants to thank them";
	case H::StilleHelt: return a + " saved " + n + " people, and would rather not talk about it";
	case H::Bedre: return a + " sleeps well again";
	case H::Overtar: return "With so many away, children and elders do the work";
	case H::Unnskyld: return a + " went to see " + h.fremmed + " in " + by + " to say sorry";
	case H::Fred: return "The fighting with " + by + " is over";
	case H::Stein: return h.tall == 1 ? "One name was carved in the stone" : n + " names were carved in the stone";
	default: return "";
	}
}
}
