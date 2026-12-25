#include "Bygd.h"
#include "Hjelpere.h"

#include <algorithm>

// Bygda og alliansene: hvem herfra som får venner i andre byer, hva de voksne mener om en allianse, og hva som skjer hver morgen. Reglene står i Allianse, og siden på skjermen i Byskjerm.
namespace gard
{
using nabo::Nyhet;
constexpr int GJESTER = 2;                        // så mange der rekker en herfra å bli kjent med på en reise

// Den som kommer hit, og den som reiser ut, blir kjent med noen. De som alt kjenner hverandre, finner hverandre igjen
void Bygd::Moter(int by, const nabo::Folkeflokk& gjester, const std::set<int>& reist)
{
	std::vector<std::pair<hevn::Fremmed, std::string>> l; const auto med = [&](const nabo::Innbygger& q) { if (q.alder >= nabo::VOKSEN) l.push_back({{q.fro, q.nr}, Navnet(q)}); };
	auto alle = Krigerne(); if (!reist.empty()) std::erase_if(alle, [&](const hevn::En& e) { return !reist.count(e.id); });
	if (reist.empty()) for (const auto& q : gjester) med(q);
	else
	{
		const nabo::Folkeflokk& der = utland.byer[size_t(by)].folk; if (der.empty()) return;
		for (const auto& w : krigsfolk.venner) if (w.by == by && reist.count(w.hvem)) for (const auto& q : der) if (q.fro == w.til.fro && q.nr == w.til.nr) med(q);
		for (size_t i = 0; int(l.size()) < GJESTER && i < der.size(); ++i) med(der[(size_t(Dag()) * 7 + i) % der.size()]);
	}
	krigsfolk::Mottok(krigsfolk, alle, hevner, by, l);
}

avgjorelse::Spm Bygd::Om(avgjorelse::Slag sak, int by) const { avgjorelse::Spm s; s.slag = sak; s.gjelder.by = by; s.navn = utland.byer[size_t(by)].navn; s.dag = Dag(); return s; }

// Hva hver voksen mener. Samme dag gir samme svar, så skjermen kan vise det før noen spør. Om krig er det ingen avstemning: der er ja de som er klare til å forsvare bygda, og nei de som nøler
avgjorelse::Utfall Bygd::Stemmer(avgjorelse::Slag sak, int by, bool maten, int maal) const
{
	const avgjorelse::Spm s = Om(sak, by);
	if (sak == avgjorelse::Slag::Krig)
	{
		std::vector<avgjorelse::Svar> l; for (const Folk& f : folk) if (!f.barn && !f.gammel) { avgjorelse::Svar v; v.id = f.id; v.valg = krigsfolk::Nektsjanse(krigsfolk, f.person, f.id, hevner, by, true, Tegnraad(sak, by, f.id)) < krigsfolk::NOLER; l.push_back(v); }
		return avgjorelse::Tell(std::move(l));
	}
	std::vector<avgjorelse::Velger> voksne; for (const Folk& f : folk) if (sak == avgjorelse::Slag::Bistand ? KanHjelpe(f) : !f.barn)
	{
		avgjorelse::Velger v; v.id = f.id; v.hvem = &f.person; v.gammel = f.gammel; for (const Folk& q : folk) v.barn |= q.barn && (q.mor == f.id || q.far == f.id);
		for (const auto& w : krigsfolk.venner) v.venn |= w.hvem == f.id && w.by == by && w.tall >= allianse::VENNSKAP;
		if (const bistand::Bonn* q = bistand::Ventende(bistandsbok); q && sak == avgjorelse::Slag::Bistand) v.sint = hevn::MotBy(hevner, f.id, q->mot); if (sak == avgjorelse::Slag::Angrep || sak == avgjorelse::Slag::Skatt) v.sint = hevn::MotBy(hevner, f.id, by); voksne.push_back(v);
	}
	const nabo::Bygda vi = Vi(); const nabo::Vet& k = utland.vet[size_t(by)]; const int vaare = vi.voksne / 2; avgjorelse::Byen b; b.matdager = maten ? Mat() / std::max(1, MatPerDag()) : 99; b.senger = Sengene() - int(folk.size()) - Ute(); b.styrke = 100 * (vaare - k.krigere) / std::max({1, vaare, k.krigere}); b.skatt = sak == avgjorelse::Slag::Angrep && maal == int(krigstog::Maal::Skatt); if (const auto a = skattbok.l.find(by); a != skattbok.l.end() && sak == avgjorelse::Slag::Skatt) { b.trinn = maal; b.uro = a->second.kjentUro; } b.uvenner = int(allianse::Uvenner(utland, by).size());
	const bool ut = sak == avgjorelse::Slag::Allianse && maal == OPPSIGELSE, spillerens = !ut && (sak == avgjorelse::Slag::Allianse || sak == avgjorelse::Slag::Handel); avgjorelse::Utfall u = tegn::Avgjor(tegnbok, s, voksne, minnebok, b, ut ? tegn::Raad{1, oppsigelse::TROFAST, avgjorelse::Grunn::Loftet} : spillerens ? tegn::Raad{1, allianse::RAAD} : tegn::Raad{}); if (sak != avgjorelse::Slag::Bistand && sak != avgjorelse::Slag::Angrep) u = Avgjort(std::move(u)); // ingen leder sender folk i kamp for andre: der svarer hver for seg selv. Og flertallet avgjør alltid om bygda skal angripe
	if (spillerens && !Folkene(selvstyre::Omraade::Forsvar)) u.valg = 1; // de sier hva de mener, men spilleren bestemmer
	return u;
}

// Det siden på skjermen viser. Bare det bygda vet
byskjerm::Paktside Bygd::Pakten(int by) const
{
	using allianse::Hinder; byskjerm::Paktside p; const nabo::Vet& k = utland.vet[size_t(by)]; const Hinder h = allianse::Hindrer(allianser, utland, krigsfolk, by, Dag());
	p.krever = allianse::Krever(allianser, utland, by, Dag()); p.tilbud = allianser.tilbud == by; p.frist = std::max(0, allianser.frist - Dag()); if (const auto i = allianser.pakter.find(by); i != allianser.pakter.end()) { p.alliert = true; p.siden = i->second.siden; p.bytter = int(i->second.bytter.size()); p.byttegrense = allianse::BYTTER; }
	if (const krigsfolk::Venn* w = allianse::Vennene(krigsfolk, by)) { const auto f = std::find_if(folk.begin(), folk.end(), [&](const Folk& q) { return q.id == w->hvem; }); const Folk* q = f != folk.end() ? &*f : Borte(w->hvem); if (q) { p.vaar = q->navn; p.deres = w->navn; } }
	for (const nabo::Flokk& f : utland.flokker) p.underveis |= f.fra == nabo::VI && f.til == by && f.aerend == nabo::Aerend::Bud && !byhandel::ErSpurt(byhandel, f.id);
	for (const int i : allianse::Uvenner(utland, by)) p.uvenner.push_back(utland.byer[size_t(i)].navn);
	const avgjorelse::Utfall u = p.alliert ? OmOppsigelse(by) : Stemmer(by); p.ja = u.stemmer[1]; p.nei = u.stemmer[0];
	for (const avgjorelse::Svar& s : u.svar) for (const Folk& f : folk) if (f.id == s.id) p.stemmer.push_back({f.navn, s.valg == 1, s.poeng, tegn::Hvorfor(tegnbok, s, OmAllianse(by))});
	std::stable_sort(p.stemmer.begin(), p.stemmer.end(), [](const auto& a, const auto& b) { return a.ja != b.ja ? !a.ja : a.poeng > b.poeng; }); // de som er imot først, for det er dem spilleren må forstå
	if (p.alliert) { p.sluttom = oppsigelser.by == by ? std::max(0, oppsigelser.frist - Dag()) : -1; p.blir = KanSiOpp(by) ? "" : SierNei(); p.styrer = oppsigelse::Styrer(oppsigelse::Styrt(utland.byer[size_t(by)])); } p.kjenner = k.kjenner; p.hvorfor = h != Hinder::Ingen && !(h == Hinder::Tillit && p.tilbud) ? allianse::Tekst(h) : p.underveis ? "Our messenger is on the way" : u.valg != 1 ? SierNei() : ""; return p;
}

std::vector<byskjerm::Byvenn> Bygd::Byvenner(int by) const // den beste først
{
	std::vector<std::pair<int, byskjerm::Byvenn>> l; for (const krigsfolk::Venn& w : krigsfolk.venner) if (w.by == by && w.tall >= allianse::VENNSKAP)
	{
		const auto f = std::find_if(folk.begin(), folk.end(), [&](const Folk& q) { return q.id == w.hvem; }); const Folk* vaar = f != folk.end() ? &*f : Borte(w.hvem); if (!vaar) continue;
		for (const nabo::Innbygger& q : utland.byer[size_t(by)].folk) if (q.fro == w.til.fro && q.nr == w.til.nr) l.push_back({w.tall, {q, vaar->navn}});
	}
	std::stable_sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); std::vector<byskjerm::Byvenn> ut; for (auto& q : l) ut.push_back(std::move(q.second)); return ut;
}

void Bygd::Fortell(const allianse::Nytt& n)
{
	byskjerm::Linje l; l.dag = Dag(); l.hendte = n.dag; l.by = n.by; l.slag = allianse::Slaget(n); l.ord = allianse::Tekst(utland, n); dagbok.Legg(l); bynytt.push_back(l); Husk(n);
}

// Etter at byene har sagt sitt. reiser er ærendet til de flokkene herfra som var ute i går
void Bygd::Alliansemorgen(const std::vector<Nyhet>& nytt, const std::map<int, nabo::Aerend>& reiser, const std::map<int, std::set<int>>& reist)
{
	using nabo::Aerend;
	for (const Nyhet& n : nytt)
	{
		if ((n.slag == Nyhet::Handler || n.slag == Nyhet::Besok) && !n.hvem.empty()) { Moter(n.by, n.hvem, {}); if (allianse::Spurt(allianser, utland, krigsfolk, n.by, Dag())) { allianse::Nytt s; s.by = n.by; s.dag = Dag(); Fortell(s); } }
		const auto r = reiser.find(n.flokk); if (n.slag != Nyhet::Hjem || r == reiser.end()) continue;
		const bool levde = utland.vet[size_t(n.by)].lever; if (const auto q = reist.find(n.flokk); q != reist.end() && levde && !n.ranet && r->second != Aerend::Angrep) Moter(n.by, {}, q->second);
		if (r->second == Aerend::Bud && byhandel::ErSpurt(byhandel, n.flokk)) { if (n.tall > 0) Fortell(byhandel::Svaret(byhandel, utland, n.by, Dag())); }
		else if (r->second == Aerend::Bud && n.tall > 0) Fortell(allianse::Svaret(allianser, utland, n.by, Dag())); else if ((r->second == Aerend::Handel || r->second == Aerend::Hjelp) && levde && !n.ranet) allianse::Handlet(allianser, utland, n.by, Dag());
	}
	for (const allianse::Nytt& n : allianse::NyMorgen(allianser, utland, Dag())) Fortell(n); Oppsigelsesmorgen();
	Bistandsmorgen();
	for (const allianse::Nytt& n : hjelpere::Send(allianser, utland, Vi())) Fortell(n);
	// en venn som er borte, får bygda vite om når noen har vært der
	std::erase_if(krigsfolk.venner, [&](const krigsfolk::Venn& w)
	{
		if (w.by < 0 || w.by >= int(utland.byer.size()) || utland.vet[size_t(w.by)].dag < Dag()) return false; const auto her = [&](const nabo::Folkeflokk& f) { return std::any_of(f.begin(), f.end(), [&](const nabo::Innbygger& q) { return q.fro == w.til.fro && q.nr == w.til.nr; }); };
		if (her(utland.byer[size_t(w.by)].folk)) return false;
		for (const nabo::Flokk& f : utland.flokker) if (her(f.hvem)) return false;
		return true;
	});
}

void Bygd::SkrivAllianser(std::ostream& o) const { allianse::Skriv(o, allianser); }
bool Bygd::LesAllianser(std::istream& i) { if (!allianse::Les(i, allianser, int(utland.byer.size()))) return false; allianse::Merk(allianser, utland); return true; }
}
