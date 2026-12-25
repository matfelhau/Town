#include "Stotte.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::stotte
{
using person::Akse; using styre::Form; using styre::Omraade;

namespace
{
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
	bool Pst(int n) { return Kast(100) < n; }
};
const Borger* Finn(const std::vector<Borger>& v, int id) { for (const Borger& b : v) if (b.id == id) return &b; return nullptr; }
bool Har(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }
int Trekk(const Borger& b, Akse a) { return b.hvem ? b.hvem->trekk[int(a)] : 0; }
int Foler(const Borger& b, int id) { if (!b.hvem) return 0; const auto k = b.hvem->kjente.find(id); return k == b.hvem->kjente.end() ? 0 : k->second.tall; }
bool Slekt(const Borger& a, const Borger& b) { return a.partner == b.id || a.mor == b.id || a.far == b.id || b.mor == a.id || b.far == a.id || (a.mor >= 0 && a.mor == b.mor) || (a.far >= 0 && a.far == b.far); }
bool Alene(const Styret& t) { return t.form == Form::Hovding || t.form == Form::Krone; }

// Setter hen merket sitt? Venner gjør det av vennskap, og andre fordi de er enige
bool Merker(const Borger& p, const Borger& eier, int syn)
{
	const int foler = Foler(p, eier.id); if (foler <= -person::VENN) return false;
	return syn > (foler >= person::VENN || Slekt(p, eier) ? -VENNETJENESTE : 0);
}
void Spor(Tilstand& t, Stokk& s, const Borger& p, const Borger& eier, int syn, Terning& k)
{
	if (Har(s.spurt, p.id)) return;
	s.spurt.push_back(p.id); const Stokk& andre = &s == &t.for_ ? t.mot : t.for_; if (Har(andre.merker, p.id) || !Merker(p, eier, syn)) return; // ingen setter merke på begge
	s.merker.push_back(p.id); if (s.juks < 0 && p.id != eier.id && Foler(p, eier.id) >= person::VENN && k.Pst(JUKSER)) s.juks = p.id;
}
void Slutt(Tilstand& t, int dag) { t.sak = {}; t.for_ = t.mot = {}; t.fra = t.svar = 0; t.slutt = dag; }

// Det en helst vil ha endret, og hvor sterkt
std::pair<Sak, int> Onsket(const Styret& t, const Borger& p, const Byen& b, int dag)
{
	Sak best; int mest = 0; const auto se = [&](const Sak& s) { if (const int n = Syn(s, t, p, b); n > mest) { mest = n; best = s; } };
	for (int f = 0; f < styre::FORMER; ++f) if (styre::KanForesla(t, Form(f), dag)) se({Sak::Form, f, 0});
	if (dag - t.uro >= styre::RO && dag - t.siden >= MELLOM) se({Sak::Leder, 0, 0});
	for (int o = 0; o < styre::OMRAADER; ++o) if (b.folkene[size_t(o)]) if (const auto s = styre::Synes(t, p, b, Omraade(o)); s.valg != t.valg[size_t(o)]) se({Sak::Valg, o, s.valg});
	return {best, mest};
}
void Begynn(Tilstand& t, const Styret& styret, const std::vector<Borger>& v, const std::map<int, int>& hjem, const Byen& b, int dag, Terning& k, Dagen& ut)
{
	if (int(v.size()) < MINST_FOLK || styret.ledere.empty() || dag - t.slutt < MELLOM || styret.forslag.til != Form::Antall) return;
	const Borger* hvem = nullptr; Sak sak; int mest = 0;
	for (const Borger& p : v) if (!p.borte && Trekk(p, Akse::Mot) >= 0 && !styre::Leder(styret, p.id)) if (const auto [s, n] = Onsket(styret, p, b, dag); n >= VILJE) if (const int iver = n + 10 * Trekk(p, Akse::Mot) + 10 * Trekk(p, Akse::Selskap); iver > mest) { mest = iver; hvem = &p; sak = s; }
	if (!hvem || !k.Pst(BEGYNNER)) return;
	t.sak = sak; t.fra = dag; t.for_ = {}; t.mot = {}; t.for_.eier = hvem->id; Besok(t, hvem->id, hvem->id, false, v, hjem, styret, b, uint32_t(k.Kast(1 << 30))); t.for_.idag = 0; ut.hendt.push_back({Hendelse::Begynner, hvem->id, -1, -1, 0, sak});
}
// Den som er mest imot, går samme runde
void Motsi(Tilstand& t, const Styret& styret, const std::vector<Borger>& v, const std::map<int, int>& hjem, const Byen& b, Terning& k, Dagen& ut)
{
	const Borger* hvem = nullptr; int mest = 0; for (const Borger& p : v) if (!p.borte && Trekk(p, Akse::Mot) >= 0 && !styre::Leder(styret, p.id) && !Har(t.for_.merker, p.id)) if (const int n = -Syn(t.sak, styret, p, b); n >= MOTVILJE && n > mest) { mest = n; hvem = &p; }
	if (!hvem || !k.Pst(MOTSTOKK)) return;
	t.mot.eier = hvem->id; Besok(t, hvem->id, hvem->id, false, v, hjem, styret, b, uint32_t(k.Kast(1 << 30))); t.mot.idag = 0; ut.hendt.push_back({Hendelse::Motstokk, hvem->id, t.for_.eier, -1, 0, t.sak});
}
// Lederen har fått stokken, og må svare
void Svar(Tilstand& t, Styret& styret, const std::vector<Borger>& v, const Byen& b, int dag, Dagen& ut)
{
	const int merker = t.for_.Merker(), vekt = std::max(0, merker - t.mot.Merker()) * 100 / std::max(1, int(v.size())); bool ja = false; const Hendelse h{Hendelse::Nei, t.for_.eier, t.mot.eier, -1, merker, t.sak};
	const auto si = [&](Hendelse::Slag s) { Hendelse x = h; x.slag = s; ut.hendt.push_back(x); };
	if (t.mot.eier >= 0 && t.mot.Merker() >= merker) { si(Hendelse::Mot); Slutt(t, dag); return; }
	if (t.sak.slag == Sak::Leder) { styre::Dagen d; ja = styre::Mistillit(styret, v, b, dag, vekt, d); ut.styret = std::move(d.hendt); }
	else if (t.sak.slag == Sak::Valg)
	{
		int enige = 0, antall = 0; for (const int id : styret.ledere) if (const Borger* p = Finn(v, id); p && (!p->borte || styret.ledere.size() == 1)) { ++antall; enige += Syn(t.sak, styret, *p, b) + vekt * TYNGDE / 100 > 0; }
		ja = enige * 2 > antall; if (ja) { t.omraade = t.sak.hva; t.valg = t.sak.valg; t.holder = dag + HOLDER; }
	}
	si(ja ? Hendelse::Ja : Alene(styret) ? Hendelse::Brent : Hendelse::Nei); if (!ja && Alene(styret)) styre::Forkast(styret, t.for_.merker); // sier en konge nei til mange merker, vokser uroen
	Slutt(t, dag);
}
}

int Syn(const Sak& s, const Styret& t, const Borger& p, const Byen& b)
{
	const bool leder = styre::Leder(t, p.id);
	if (s.slag == Sak::Form) { const auto v = styre::Vil(t, p, b, Form(s.hva)); return v.valg ? v.poeng : -v.poeng - 1; }
	if (s.slag == Sak::Leder) { const auto h = t.folk.find(p.id); return leder ? -100 : h == t.folk.end() ? -1 : -h->second.tillit + styre::MISTRO / 2; }
	if (s.slag == Sak::Valg) { const auto v = styre::Synes(t, p, b, Omraade(s.hva)); return v.valg == s.valg ? v.poeng + 1 : v.valg == t.valg[size_t(s.hva)] ? -v.poeng - 1 : -v.poeng / 2 - 1; }
	return 0;
}
Stokk* Samler(Tilstand& t, int id) { return t.sak.slag == Sak::Ingen || t.svar || id < 0 ? nullptr : t.for_.eier == id ? &t.for_ : t.mot.eier == id ? &t.mot : nullptr; }
const Stokk* Samler(const Tilstand& t, int id) { return Samler(const_cast<Tilstand&>(t), id); }

std::vector<int> Igjen(const Tilstand& t, int eier, const std::map<int, int>& hjem)
{
	std::vector<int> ut; const Stokk* s = Samler(t, eier); if (!s || s->idag >= PER_DAG) return ut;
	for (const auto& [id, h] : hjem) if (id != eier && !Har(s->spurt, id)) ut.push_back(id);
	return ut;
}

int Besok(Tilstand& t, int eier, int hos, bool sint, const std::vector<Borger>& voksne, const std::map<int, int>& hjem, const Styret& styret, const Byen& b, uint32_t slump)
{
	Stokk* s = Samler(t, eier); const Borger* e = Finn(voksne, eier); const auto hus = hjem.find(hos); if (!s || !e || hus == hjem.end() || (Har(s->spurt, hos) && hos != eier)) return 0;
	const int foer = s->Merker(); Terning k{slump}; ++s->idag;
	for (const Borger& p : voksne) if (const auto h = hjem.find(p.id); p.id == hos || (h != hjem.end() && h->second == hus->second && !p.borte))
	{
		if (p.id == eier) { if (!Har(s->spurt, eier)) { s->spurt.push_back(eier); s->merker.push_back(eier); } continue; }
		const int syn = Syn(t.sak, styret, p, b) * (s == &t.mot ? -1 : 1); if (sint && p.id == hos) { if (!Har(s->spurt, hos)) s->spurt.push_back(hos); continue; } // en krangel gir ingen merker
		Spor(t, *s, p, *e, styre::Leder(styret, p.id) && s == &t.for_ ? -1000 : syn, k);
	}
	return s->Merker() - foer;
}

Dagen Morgen(Tilstand& t, Styret& styret, const std::vector<styre::Hendelse>& nytt, const std::vector<Borger>& v, const std::map<int, int>& hjem, const Byen& b, int dag, uint32_t slump)
{
	Dagen ut; Terning k{slump};
	// det lederen gikk med på, gjelder til en ny leder tar over eller tiden er ute
	if (t.omraade >= 0 && (dag >= t.holder || styret.ledere.empty() || styret.siden > t.holder - HOLDER)) t.omraade = -1, t.valg = t.holder = 0;
	if (t.omraade >= 0) styret.valg[size_t(t.omraade)] = t.valg;
	if (t.sak.slag == Sak::Ingen) { Begynn(t, styret, v, hjem, b, dag, k, ut); return ut; }
	for (Stokk* s : {&t.for_, &t.mot}) { s->idag = 0; std::erase_if(s->spurt, [&](int id) { return !Finn(v, id); }); std::erase_if(s->merker, [&](int id) { return !Finn(v, id); }); if (s->juks >= 0 && !Finn(v, s->juks)) s->juks = -1; }
	if (t.mot.eier >= 0 && !Finn(v, t.mot.eier)) t.mot = {};
	// et forslag om styreform avgjøres av styret selv. Her ser vi bare hva det ble
	if (t.svar && t.sak.slag == Sak::Form)
	{
		using H = styre::Hendelse; bool ja = false, nei = false; for (const H& h : nytt) { ja |= h.slag == H::Byttet; nei |= h.slag == H::Avvist; }
		if (nei && Alene(styret)) { ut.hendt.push_back({Hendelse::Brent, t.for_.eier, -1, -1, t.for_.Merker(), t.sak}); styre::Forkast(styret, t.for_.merker); }
		if (ja || nei || styret.forslag.til == Form::Antall) Slutt(t, dag);
		return ut;
	}
	const bool ny = std::any_of(nytt.begin(), nytt.end(), [](const styre::Hendelse& h) { return h.slag == styre::Hendelse::NyLeder || h.slag == styre::Hendelse::Byttet; }); // da er saken en annen
	if (!Finn(v, t.for_.eier) || styre::Leder(styret, t.for_.eier) || styret.ledere.empty() || (ny && t.sak.slag != Sak::Valg)) { Slutt(t, dag); return ut; }
	if (t.sak.slag == Sak::Valg && styret.valg[size_t(t.sak.hva)] == t.sak.valg) { Slutt(t, dag); return ut; } // lederen kom på det selv
	if (t.svar) { if (dag >= t.svar) Svar(t, styret, v, b, dag, ut); return ut; }
	if (dag - t.fra >= LEVERES && t.for_.Merker() * styre::DEL >= int(v.size()))
	{
		if (t.for_.juks >= 0 && k.Pst(OPPDAGES)) { ut.hendt.push_back({Hendelse::Juks, t.for_.eier, -1, t.for_.juks, t.for_.Merker(), t.sak}); Slutt(t, dag); return ut; }
		if (t.sak.slag == Sak::Form && !styre::Foresla(styret, Form(t.sak.hva), dag, t.for_.eier)) { Slutt(t, dag); return ut; }
		t.svar = dag + SVARER; ut.hendt.push_back({Hendelse::Nok, t.for_.eier, -1, -1, t.for_.Merker(), t.sak}); return ut;
	}
	if (dag - t.fra >= RUNDE) { ut.hendt.push_back({Hendelse::ForFaa, t.for_.eier, -1, -1, t.for_.Merker(), t.sak}); Slutt(t, dag); return ut; }
	if (t.mot.eier < 0 && dag > t.fra) Motsi(t, styret, v, hjem, b, k, ut);
	return ut;
}

// ------------------------------------------------ tekst
std::string Tekst(const Sak& s)
{
	switch (s.slag)
	{
	case Sak::Form: return std::string("A new way to lead: ") + styre::Navn(Form(s.hva));
	case Sak::Leder: return "A new leader";
	case Sak::Valg: return std::string(styre::Navn(Omraade(s.hva))) + ": " + styre::Valget(Omraade(s.hva), s.valg);
	default: return "";
	}
}
std::string Tekst(const Hendelse& h, const std::string& a_, const std::string& b_)
{
	const std::string a = a_.empty() ? "Someone" : a_, b = b_.empty() ? "someone" : b_, n = std::to_string(h.tall);
	switch (h.slag)
	{
	case Hendelse::Begynner: return a + " goes door to door for marks. " + Tekst(h.sak);
	case Hendelse::Motstokk: return a + " has cut a stick too, against the one " + b + " carries";
	case Hendelse::Nok: return a + " has " + n + " marks on the stick. Now we need an answer";
	case Hendelse::Juks: return "Someone cut two marks on the stick " + a + " carries. No one trusts it";
	case Hendelse::Ja: return n + " marks were enough. " + Tekst(h.sak);
	case Hendelse::Nei: return "The answer to " + a + " and " + n + " marks was no";
	case Hendelse::Brent: return "Our leader threw the stick with " + n + " marks in the fire";
	case Hendelse::Mot: return b + " got as many marks as " + a + ". Nothing changes";
	case Hendelse::ForFaa: return a + " put the stick away with " + n + (h.tall == 1 ? " mark" : " marks") + ". It was not enough";
	default: return "";
	}
}

// ------------------------------------------------ lagring
constexpr int VERSJON = 1;
static void Skriv(std::ostream& o, const Stokk& s) { o << s.eier << ' ' << s.juks << ' ' << s.idag << ' '; for (const auto* l : {&s.merker, &s.spurt}) { o << l->size() << ' '; for (const int id : *l) o << id << ' '; } }
static bool Les(std::istream& i, Stokk& s)
{
	i >> s.eier >> s.juks >> s.idag; for (auto* l : {&s.merker, &s.spurt}) { int n = 0; i >> n; if (!i || n < 0 || n > 100000) return false; while (n--) { int id = -1; i >> id; if (!i || id < 0 || Har(*l, id)) return false; l->push_back(id); } }
	return s.eier >= -1 && s.juks >= -1 && s.idag >= 0 && (s.eier >= 0 || s == Stokk()) && std::all_of(s.merker.begin(), s.merker.end(), [&](int id) { return Har(s.spurt, id); }) && (s.juks < 0 || Har(s.merker, s.juks));
}
void Skriv(std::ostream& o, const Tilstand& t)
{
	o << VERSJON << ' '; for (const int n : {int(t.sak.slag), t.sak.hva, t.sak.valg, t.fra, t.svar, t.slutt, t.omraade, t.valg, t.holder}) o << n << ' ';
	Skriv(o, t.for_); Skriv(o, t.mot);
}
bool Les(std::istream& i, Tilstand& ut)
{
	Tilstand t; int versjon = 0, slag = 0; i >> versjon >> slag >> t.sak.hva >> t.sak.valg >> t.fra >> t.svar >> t.slutt >> t.omraade >> t.valg >> t.holder; if (!i || versjon != VERSJON || slag < 0 || slag >= Sak::Antall) return false;
	t.sak.slag = Sak::Slag(slag); const auto gyldig = [](int o, int v) { return o >= 0 && o < styre::OMRAADER && v >= 0 && v < styre::Valgene(Omraade(o)); };
	if ((slag == Sak::Valg && !gyldig(t.sak.hva, t.sak.valg)) || (slag == Sak::Form && (t.sak.hva < 0 || t.sak.hva >= styre::FORMER)) || (t.omraade != -1 && !gyldig(t.omraade, t.valg))) return false;
	if (!Les(i, t.for_) || !Les(i, t.mot) || (slag == Sak::Ingen) != (t.for_.eier < 0) || (t.mot.eier >= 0 && t.for_.eier < 0) || (t.mot.eier >= 0 && t.mot.eier == t.for_.eier)) return false;
	ut = std::move(t); return true;
}
}
