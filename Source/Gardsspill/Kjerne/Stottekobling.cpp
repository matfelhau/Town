// Stokken som går fra dør til dør, koblet til bygda: hvem som bor hvor, når den som samler, går runden sin, og hva som skjer med svaret. Reglene står i Stotte
#include "Bygd.h"
#include <algorithm>
#include <istream>

namespace gard
{
namespace { constexpr int FRA_KLOKKA = 45, GANG = 500, PROVER = 3; } // de går runden etter midten av dagen, høyst så langt, og prøver de nærmeste

// Huset til hver voksen, også dem på reise. Den som ikke har noe hus, er en familie for seg selv
std::map<int, int> Bygd::Dorene() const
{
	std::map<int, int> ut; const auto& hjem = Hjemmene(); const auto en = [&](const Folk& f) { if (!f.barn) { const auto h = hjem.find(f.id); ut[f.id] = h == hjem.end() ? -2 - f.id : h->second; } };
	for (const Folk& f : folk) en(f);
	for (const Ferd& q : ferder) for (const Folk& f : q.folk) en(f);
	return ut;
}

bool Bygd::VelgRunde(Folk& f)
{
	if (!stotte::Samler(stotten, f.id) || f.barn || f.antall || strid.flokk || Klokke() < FRA_KLOKKA || Natt() || Haster(f)) return false;
	std::vector<int> l = stotte::Igjen(stotten, f.id, Dorene()); if (l.empty()) return false;
	std::vector<std::pair<int, int>> naer; for (const Folk& m : folk) if (std::find(l.begin(), l.end(), m.id) != l.end() && m.plan.gjor != Gjor::Sov && !f.unna.count(m.id)) naer.push_back({std::max(std::abs(m.x - f.x), std::abs(m.y - f.y)), m.id});
	std::sort(naer.begin(), naer.end()); for (size_t i = 0; i < naer.size() && i < size_t(PROVER); ++i) if (VelgPrat(f, naer[i].second, GANG)) return true;
	return false;
}

void Bygd::Merket(const Folk& f, const Folk& hos, bool sint) { if (stotte::Samler(stotten, f.id)) stotte::Besok(stotten, f.id, hos.id, sint, Borgerne(), Dorene(), styret, Styrebyen(), landfro ^ uint32_t(tikk) * 2654435761u); }

void Bygd::Stottemorgen(const std::vector<styre::Hendelse>& nytt, uint32_t slump)
{
	if (stotten.sak.slag == stotte::Sak::Ingen && !Folkene(selvstyre::Omraade::Venner)) return; // da går ingen rundt av seg selv
	const auto voksne = Borgerne(); const stotte::Dagen d = stotte::Morgen(stotten, styret, nytt, voksne, Dorene(), Styrebyen(), Dag(), slump); using H = stotte::Hendelse;
	const auto navn = [&](int id) { const Folk* f = Finn(id); if (!f) f = Borte(id); return f ? f->navn : std::string(); };
	for (const H& h : d.hendt)
	{
		Si(Hendelse::Nytt, stotte::Tekst(h, navn(h.a), navn(h.b)), Finn(h.a), h.slag == H::Ja || h.slag == H::Begynner || h.slag == H::ForFaa ? 0 : 1);
		if (h.slag == H::Juks) if (Folk *a = Finn(h.a), *c = Finn(h.c); a && c) person::Endre(a->person, c->id, c->navn, -20, person::Aarsak::Svik, Dag()); // det var ment som hjelp, men ødela alt
	}
	for (const styre::Hendelse& h : d.styret) Si(Hendelse::Nytt, styre::Tekst(h, navn(h.hvem)), Finn(h.hvem), h.slag == styre::Hendelse::Avsatt ? 2 : 0);
}

bool Bygd::LesStotte(std::istream& i)
{
	if (!stotte::Les(i, stotten)) return false;
	const int d = Dag(); return stotten.fra <= d && stotten.slutt <= d && stotten.svar <= d + stotte::SVARER && stotten.holder <= d + stotte::HOLDER; // en dag langt fram ville låst saken for alltid
}
}
