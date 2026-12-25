#include "Raadsside.h"
#include "Bygd.h"
#include <algorithm>
#include <iterator>

namespace gard::raadsside
{
using avgjorelse::Bestemmer; using avgjorelse::Svar; using avgjorelse::Utfall; using styre::Form;

namespace
{
constexpr int MERKES = 4;            // så langt må snittet ha flyttet seg før siden sier noe om det
struct Formord { const char* hvem; const char* linje; };
constexpr Formord FORM[] =           // hvem som avgjør en sak, og styreformen med noen få ord
{
	{"The Elders are deciding", "The oldest lead, and must all agree on laws"},
	{"The Chief is deciding", "The strongest leads, and decides alone"},
	{"The town is voting", "Elected by the town, and everyone votes on laws"},
	{"The Council is voting", "One from each trade, and most of them must agree"},
	{"The Crown is deciding", "One family rules for life, and decides alone"},
};
static_assert(std::size(FORM) == size_t(styre::FORMER));
struct Retning { const char* ned; const char* opp; };
constexpr Retning FLYTTET[] = {{"More forgiving", "Stricter"}, {"More open", "More wary"}, {"Share more", "Share less"}, {"Want new ways", "Want old ways"}}; // hva som er blitt annerledes, i samme rekkefølge som holdningene
static_assert(std::size(FLYTTET) == size_t(holdning::SLAG));
constexpr const char* FAG[] = {"", "Woodcutter", "Miner", "Fisher", "Farmer", "Builder", "Courier", "Gatherer", "Forester", "Explorer", "Smith", "Cook", "Hunter", "Guard", "Herder"};
static_assert(std::size(FAG) == size_t(person::FAG));

std::string Antall(int n, const char* en, const char* flere) { return std::to_string(n) + " " + (n == 1 ? en : flere); }
std::string Om(int dager) { return dager <= 0 ? "Today" : dager == 1 ? "Tomorrow morning" : "In " + std::to_string(dager) + " days"; }
std::string Navnet(const Grunnlag& g, int id) { const auto i = g.navn.find(id); return i == g.navn.end() ? "Someone" : i->second; }

// Det som skal til for at noen sier ja, med ord
std::string Regelen(const Grunnlag& g, Bestemmer hvordan, const std::vector<int>& hvem)
{
	const int n = int(hvem.size()); if (!n) return "No one can decide until we have a leader"; if (n == 1) return Navnet(g, hvem[0]) + " decides alone";
	return hvordan == Bestemmer::Enige ? (n == 2 ? "Both must agree" : "All " + std::to_string(n) + " must agree") : hvordan == Bestemmer::Flertall ? "More than half of the " + std::to_string(n) + " must say yes" : hvordan == Bestemmer::Alene ? Navnet(g, hvem[0]) + " decides alone" : "Most votes win";
}
void Stemmene(Sak& s, const Utfall& u, int ja)
{
	std::vector<std::pair<int, Stemme>> l; for (const Svar& a : u.svar)
	{
		Stemme q; q.id = a.id; q.syn = lov::Usikker(a) ? Syn::Usikker : a.valg == ja ? Syn::For : Syn::Imot; q.hvorfor = avgjorelse::Hvorfor(a.grunn); q.hvisket = a.id == s.hvisket; ++s.antall[int(q.syn)]; l.push_back({a.poeng, q});
	}
	std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.second.syn != b.second.syn ? a.second.syn < b.second.syn : a.first > b.first; }); for (auto& q : l) s.stemmer.push_back(std::move(q.second));
	s.ja = !u.svar.empty() && u.valg == ja;
}

Sak Lovsaken(const Regler& r, const Grunnlag& g, const lov::Styret& styret)
{
	const lov::Sak& q = r.bok.saker[0]; const lov::Lov l = q.lov; const auto slag = avgjorelse::Slag(int(avgjorelse::Slag::Lovmat) + int(l)); avgjorelse::Spm spm; spm.slag = slag;
	Sak s; s.kort = lov::Navn(l); s.hvem = r.styre.ledere.empty() ? "Waiting for a leader" : FORM[int(r.styre.form)].hvem; s.frist = Om(q.dag - g.dag); s.haster = q.dag - g.dag <= 1; s.sporsmaal = avgjorelse::Sporsmaal(spm); s.forslag = avgjorelse::Valget(slag, q.valg); s.naa = lov::Tekst(r.vedtatt, l);
	s.regel = Regelen(g, styret.hvordan, styret.hvem); s.hvisket = q.hvisket; s.hviskja = q.hvisket >= 0 && q.til == q.valg; Stemmene(s, lov::Stem(r.bok, r.vedtatt, g.velgere, *g.minner, g.sted, styret, g.dag), q.valg);
	if (q.av < 0) s.av = "You suggested it"; else
	{
		s.av = Navnet(g, q.av) + " asked for it"; const Utfall u = lov::Stem(r.bok, r.vedtatt, g.velgere, *g.minner, g.sted, {Bestemmer::Alle, {q.av}, true}, g.dag); // grunnen til den som tok det opp, hvis hen fortsatt mener det samme
		if (!u.svar.empty() && u.svar[0].valg == q.valg && !lov::Usikker(u.svar[0])) s.av += ": " + std::string(avgjorelse::Hvorfor(u.svar[0].grunn));
	}
	return s;
}
bool Alene(Form f) { return f == Form::Hovding || f == Form::Krone; } // de som selv svarer på om de skal byttes ut, se styre::OmBytte
Sak Styresaken(const Regler& r, const Grunnlag& g)
{
	const styre::Forslag& f = r.styre.forslag; Sak s; s.styreform = true; s.kort = "Way to rule"; s.hvem = Alene(r.styre.form) ? FORM[int(r.styre.form)].hvem : "The town is voting"; s.frist = Om(f.dag - g.dag); s.haster = f.dag - g.dag <= 1;
	s.sporsmaal = "How should we be led?"; s.forslag = styre::Navn(f.til); s.naa = styre::Navn(r.styre.form); s.av = f.av < 0 ? "You suggested it" : Navnet(g, f.av) + " asked for it";
	const Utfall u = styre::OmBytte(r.styre, g.borgere, g.byen, f.til); std::vector<int> hvem; for (const Svar& a : u.svar) hvem.push_back(a.id); s.regel = Regelen(g, Bestemmer::Flertall, hvem); Stemmene(s, u, 1); return s;
}

Lovkort Lovkortet(const Regler& r, const Grunnlag& g, lov::Lov l)
{
	const auto slag = avgjorelse::Slag(int(avgjorelse::Slag::Lovmat) + int(l)); avgjorelse::Spm spm; spm.slag = slag; Lovkort k; k.lov = l; k.navn = lov::Navn(l); k.sporsmaal = avgjorelse::Sporsmaal(spm);
	const Utfall u = lov::Stemning(r.bok, r.vedtatt, g.velgere, *g.minner, g.sted, l, g.dag); bool kan = false;
	for (int i = 0; i < avgjorelse::Valgene(slag); ++i) { Lovvalg v; v.navn = avgjorelse::Valget(slag, i); v.liker = u.stemmer[i]; v.gjelder = i == lov::Gjelder(r.vedtatt, l); v.kan = lov::KanForeslaa(r.bok, r.vedtatt, l, i, g.sted, g.dag); kan |= v.kan; k.valg.push_back(v); }
	if (!kan) k.hvorfor = g.sted.spilleren[int(l)] ? "You decide this yourself" : !lov::Aapen(l, g.sted) ? "Needs a judge first" : !r.bok.saker.empty() ? r.bok.saker[0].lov == l ? "Being decided now" : "One question at a time" : "Can be raised in " + Antall(lov::FRED - (g.dag - r.bok.stemt[int(l)]), "day", "days");
	return k;
}
Formkort Formkortet(const Regler& r, const Grunnlag& g, Form f)
{
	const styre::Tilstand& t = r.styre; Formkort k; k.form = f; k.navn = styre::Navn(f); k.linje = FORM[int(f)].linje; k.gjelder = f == t.form; k.aapen = styre::Aapen(t, f); k.kan = styre::KanForesla(t, f, g.dag); if (k.gjelder) return k;
	if (!k.aapen) { k.hvorfor = "Opens with " + std::to_string(styre::AAPNER[int(f)]) + " people"; return k; }
	const Utfall u = styre::OmBytte(t, g.borgere, g.byen, f); if (Alene(t.form)) k.folket = u.svar.empty() ? "" : Navnet(g, u.svar[0].id) + (u.valg == 1 ? " would agree" : " would say no"); else k.folket = std::to_string(u.stemmer[1]) + " of " + std::to_string(u.svar.size()) + " want this";
	if (!k.kan) { const int vent = std::max(styre::PERIODE - (g.dag - t.byttet), styre::RO - (g.dag - t.avvist)); k.hvorfor = t.forslag.til == f ? "Being decided now" : t.forslag.til != Form::Antall ? "One question at a time" : t.ledere.empty() ? "We need a leader first" : "Can be raised in " + Antall(vent, "day", "days"); }
	return k;
}

Leder Lederen(const Regler& r, const Grunnlag& g)
{
	const styre::Tilstand& t = r.styre; Leder l; l.hvem = t.ledere; for (const auto& [id, h] : t.folk) l.protest += h.trinn >= styre::Motstand::Protest; // den som klager i det stille, røpes ikke
	if (t.ledere.empty()) { l.navn = "No leader"; l.tittel = std::string("Waiting for the ") + styre::Navn(t.form); l.linje = "Work is slower until someone leads"; return l; }
	const bool raad = t.ledere.size() > 1; l.navn = raad ? "The Council" : Navnet(g, t.ledere[0]); l.tittel = raad ? Antall(int(t.ledere.size()), "member", "members") : t.form == Form::Eldste ? "Eldest of the Elders" : styre::Tittel(t.form); l.siden = (raad ? "Chosen in year " : "Leads since year ") + std::to_string((std::max(1, t.siden) - 1) / person::AAR + 1);
	for (const auto& [id, h] : t.folk) if (!styre::Leder(t, id)) { ++l.av; l.stoler += h.tillit >= 0; } // under null har man mistet tilliten, som i Styre.cpp
	if (t.lofte != styre::Lofte::Ingen) l.linje = std::string(t.brutt ? "Broken promise: " : "Promise: ") + styre::Tekst(t.lofte); else if (t.form == Form::Krone && t.arving >= 0) l.linje = Navnet(g, t.arving) + " is next in line"; else if (t.valgdag > g.dag && (t.form == Form::Raad || t.form == Form::Ordforer)) l.linje = "Next election in " + Antall(t.valgdag - g.dag, "day", "days");
	return l;
}
std::vector<Paavirker> Andre(const Regler& r, const Grunnlag& g)
{
	std::vector<Paavirker> ut; for (const styre::Borger& b : g.borgere) if (!styre::Leder(r.styre, b.id))
	{
		Paavirker p; p.id = b.id; p.tall = styre::Anseelse(g.borgere, b.id); if (p.tall <= 0) continue; int venner = 0; for (const styre::Borger& q : g.borgere) if (q.id != b.id && q.hvem) { const auto k = q.hvem->kjente.find(b.id); venner += k != q.hvem->kjente.end() && k->second.nivaa >= person::Forhold::Venn; }
		p.linje = FAG[int(b.fag)]; if (venner) p.linje += (p.linje.empty() ? "" : ", ") + Antall(venner, "friend", "friends"); if (p.linje.empty()) p.linje = b.gammel ? "Old and respected" : "Well liked"; ut.push_back(p);
	}
	std::stable_sort(ut.begin(), ut.end(), [](const Paavirker& a, const Paavirker& b) { return a.tall > b.tall; }); if (int(ut.size()) > ANDRE) ut.resize(ANDRE); return ut;
}

// Det som har flyttet en holdning mest: hva hvert minne gjør med en som ikke mener noe fra før, lagt sammen for alle
void Akser(Side& s, const Regler& r, const Grunnlag& g)
{
	int flyttet[holdning::SLAG] = {}, med = 0; std::map<int, holdning::Syn> virket;
	for (const lov::Borger& b : g.velgere) if (const auto i = r.bok.syn.find(b.v.id); i != r.bok.syn.end())
	{
		++med; for (int k = 0; k < holdning::SLAG; ++k) { const int n = i->second.naa[k]; s.akser[k].felt[std::clamp((n + holdning::GRENSE) * FELT / (2 * holdning::GRENSE + 1), 0, FELT - 1)].push_back(b.v.id); flyttet[k] += n - i->second.utgang[k]; }
		if (const auto m = g.minner->folk.find(b.v.id); m != g.minner->folk.end()) for (const minner::Minne& q : m->second) if (const auto h = g.minner->hendt.find(q.nr); h != g.minner->hendt.end() && !h->second.skjult) { holdning::Syn tom; holdning::Merk(tom, h->second, q, b.alder, b.v.gammel); for (int k = 0; k < holdning::SLAG; ++k) virket[q.nr].naa[k] += tom.naa[k]; }
	}
	for (int k = 0; k < holdning::SLAG; ++k)
	{
		Akse& a = s.akser[k]; a.venstre = holdning::Navn(holdning::Slag(k), -holdning::GRENSE); a.hoyre = holdning::Navn(holdning::Slag(k), holdning::GRENSE); const int snitt = med ? flyttet[k] / med : 0; if (std::abs(snitt) < MERKES) { a.hvorfor = "Much as it has always been"; continue; }
		const int vei = snitt > 0 ? 1 : -1; const minner::Hendelse* h = nullptr; int mest = 0; for (const auto& [nr, v] : virket) if (v.naa[k] * vei > mest) { mest = v.naa[k] * vei; h = &g.minner->hendt.at(nr); }
		a.hvorfor = snitt > 0 ? FLYTTET[k].opp : FLYTTET[k].ned; if (h) a.hvorfor += h->slag == minner::Slag::Drap && !h->motNavn.empty() ? " since " + h->motNavn + " was killed" : std::string(" since ") + minner::Navn(h->slag); else a.hvorfor += " than before";
	}
}
}

lov::Styret Styret(const Regler& r, const Grunnlag& g) { const styre::Myndighet m = styre::Hvem(r.styre, g.borgere, styre::Emne::Lov); return {m.hvordan, m.hvem, m.folket}; }

Grunnlag Les(const Bygd& b)
{
	Grunnlag g; g.dag = b.Dag(); g.minner = &b.minnebok; std::vector<std::pair<const Folk*, bool>> alle; for (const Folk& f : b.folk) alle.push_back({&f, false}); for (const int id : b.Reisende()) if (const Folk* f = b.Borte(id)) alle.push_back({f, true});
	const auto finn = [&](int id) -> const Folk* { for (const auto& [f, borte] : alle) if (f->id == id) return f; return nullptr; };
	const auto samme = [](const Folk& f) { const auto l = Bygd::Legningen(f); return familie::Passer(f.kvinne, l, f.kvinne, l); };
	for (const auto& [f, borte] : alle)
	{
		g.navn[f->id] = f->navn; if (f->barn) continue; styre::Borger s; s.id = f->id; s.hvem = &f->person; s.alder = f->alder; s.gammel = f->gammel; s.borte = borte; s.fag = Bygd::Faget(f->jobb); s.mor = f->mor; s.far = f->far; s.partner = f->partner; if (const auto m = b.meninger.find(f->id); m != b.meninger.end()) s.mening = m->second.mening; g.borgere.push_back(s);
		lov::Borger l; l.v.id = f->id; l.v.hvem = &f->person; l.v.gammel = f->gammel; l.alder = f->alder; l.mor = f->mor; l.far = f->far; l.partner = f->partner; l.v.samme = samme(*f); for (const auto& [q, ute] : alle) l.v.barn |= q->barn && (q->mor == f->id || q->far == f->id);
		for (const auto& [id, k] : f->person.kjente) if (k.nivaa >= person::Forhold::NaerVenn) if (const Folk* q = finn(id)) l.v.naerSamme |= !q->barn && samme(*q); g.velgere.push_back(l);
	}
	styre::Byen& y = g.byen; y.folk = int(alle.size()); y.senger = b.Sengene(); y.matdager = b.Mat() / std::max(1, b.MatPerDag()); y.veddager = b.Antall(VED) / std::max(1, b.VedPerNatt()); y.vinterOm = b.DagerTilVinter(); int fullest = 0; for (const Vare v : {FISK, KAAL, BAER, VED, STEIN, JERN}) fullest = std::max(fullest, b.Antall(v)); y.lager = std::min(100, 100 * fullest / std::max(1, b.Lagerplass()));
	for (const Folk& f : b.folk) y.vakter += f.jobb == Jobb::Vakt; for (const nabo::Vet& v : b.utland.vet) y.uvenner += v.dag >= 0 && v.lever && v.tillit <= nabo::UVENN; g.sted.byen.matdager = y.matdager; g.sted.byen.senger = y.senger - y.folk; g.sted.byen.uvenner = y.uvenner; return g;
}

Side Lag(const Regler& r, const Grunnlag& g)
{
	Side s; s.voksne = int(g.borgere.size()); if (!g.minner) return s; const lov::Styret styret = Styret(r, g);
	if (!r.bok.saker.empty()) s.saker.push_back(Lovsaken(r, g, styret)); if (r.styre.forslag.til != Form::Antall) s.saker.push_back(Styresaken(r, g));
	for (int l = 0; l < lov::LOVER; ++l) s.lover.push_back(Lovkortet(r, g, lov::Lov(l))); for (int f = 0; f < styre::FORMER; ++f) s.former.push_back(Formkortet(r, g, Form(f)));
	s.leder = Lederen(r, g); s.andre = Andre(r, g); Akser(s, r, g); return s;
}

Vekst Innflytelsen(const Bygd& b) // det samme som Bygd::Aandsmorgen regner med
{
	Vekst v; for (const Folk& f : b.folk) { v.sultne += f.doegn.sulten > 0; if (!f.barn) { ++v.voksne; v.fornoyde += b.Humor(f) >= aand::FORNOYD; } } v.dode = b.aand.graver >= 0 ? std::max(0, int(b.graver.size()) - b.aand.graver) : 0;
	innflytelse::Konto k = b.aand.konto; innflytelse::Dag d; d.voksne = v.voksne; d.fornoyde = v.fornoyde; d.sultne = v.sultne; d.dode = v.dode; d.dag = k.dag + 1; v.inn = innflytelse::Morgen(k, d); return v;
}
}
