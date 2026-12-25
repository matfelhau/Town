#include "Kailyd.h"

#include "Bygd.h"
#include "Styrelyd.h"

#include <algorithm>
#include <cmath>

namespace klang
{
static constexpr double REKKER = 16.0;                        // ruter fra midten av kameraet til brygga ikke høres lenger
static constexpr float SKVULP_MIN = 2.6f, SKVULP_MAKS = 6.0f; // sekunder mellom hver gang vannet slår mot stolpene
static constexpr float VINTER = 0.45f;                        // vannet er roligere om vinteren
static constexpr double BORTE = 1.0;                          // sekunder en fisker må være borte før det er en ny tur ut. Mellom to kast står de der fortsatt
static constexpr int GANG = 3; static constexpr double TAKTEN = 0.36; // skritt ut på plankene, og sekunder mellom dem
static constexpr double LEGGERTIL = 6.0;                      // sekunder fra båten kommer til den ligger ved brygga, litt før den står stille i Bryggeflate.cpp
static constexpr double ETTER = 2.2, MELLOM = 4.6;            // sekunder etter at det hendte, så morgenen høres først, og mellom hver nyhet
static constexpr double KLOKKE = 7.0, GAMMELT = 26.0;         // så lenge venter nyhetene når noen er død, og så gamle blir de før de ikke er verdt å høre

void Kailyd::Folg(const gard::Bygd& b, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser)
{
	if (begynt && b.tikk < sist) *this = Kailyd(); // en annen bygd
	tid += dt; const bool ny = !begynt;
	const auto si = [&](Effekt e, float styrke) { if (styrke > 0.03f) hendelser.push_back({e, styrke}); };
	const auto nyhet = [&](Effekt e, float styrke) { if (!ny && std::none_of(ko.begin(), ko.end(), [&](const Nytt& n) { return n.lyd == e; })) ko.push_back({e, styrke, tid}); };
	float naer = 0.0f; const auto& brygger = b.Alle(gard::Slag::Brygge); for (const int id : brygger) { const auto& t = b.ting.at(id); naer = std::max(naer, std::clamp(float(1.0 - std::hypot(t.x + 1.5 - kx, t.y + 1.5 - ky) / REKKER), 0.0f, 1.0f)); }

	// vannet mot stolpene
	if (tid >= skvulp) { if (!ny) si(Effekt::Skvulp, naer * (b.Tid() == gard::Aarstid::Vinter ? VINTER : 1.0f)); skvulp = tid + double(r.Mellom(SKVULP_MIN, SKVULP_MAKS)); }

	// de som skal fiske, går ut på plankene. Plasket når de fisker, spilles av skjermen
	if (!brygger.empty()) for (const gard::Folk& f : b.folk) if (f.plan.gjor == gard::Gjor::Arbeid && f.plan.jobb == gard::Jobb::Fiske && f.plan.begynt && !f.steg && std::find(brygger.begin(), brygger.end(), f.plan.maal) != brygger.end())
	{
		const auto [i, kom] = fiskere.try_emplace(f.id, tid); i->second = tid; if (kom && !ny) igjen = GANG;
	}
	std::erase_if(fiskere, [&](const auto& q) { return tid - q.second > BORTE; });
	if (igjen && tid >= skritt) { si(Effekt::SkrittPlanke, 0.7f * naer); --igjen; skritt = tid + TAKTEN; }

	// løperen fra en alliert, og svaret. En by som vil bli alliert, venter også på svar
	std::set<int> na; for (const auto& [by, p] : b.allianser.pakter) na.insert(by);
	const bool nye = std::any_of(na.begin(), na.end(), [&](int by) { return !pakter.count(by); }), slutt = std::any_of(pakter.begin(), pakter.end(), [&](int by) { return !na.count(by); });
	const gard::bistand::Bonn* q = gard::bistand::Ventende(b.bistandsbok); const std::pair<int, int> venter = q ? std::pair(q->by, q->dag) : std::pair(-1, 0); bool ja = nye, nei = false;
	if (spurt.first >= 0 && venter != spurt) for (const auto& s : b.bistandsbok.l) if (s.by == spurt.first && s.dag == spurt.second) { ja |= s.svar == gard::bistand::Svaret::Ja; nei = s.svar == gard::bistand::Svaret::Nei || s.svar == gard::bistand::Svaret::Truet; }
	if (slutt) nyhet(Effekt::Brutt, 0.7f); else if (nei) nyhet(Effekt::Avslag, 0.7f); // var det siste gangen, er det bruddet som høres
	if (ja) nyhet(Effekt::Allianse, 0.6f);
	if ((q && venter != spurt) || (b.allianser.tilbud >= 0 && b.allianser.tilbud != tilbud)) nyhet(Effekt::Sendebud, 0.8f);
	pakter = std::move(na); spurt = venter; tilbud = b.allianser.tilbud;

	// den som styrer byen
	if (ny || b.styret.dag != styret.dag) { for (const auto& h : Styrelyd(styret, b.styret)) nyhet(h.lyd, h.styrke); styret = b.styret; }

	// krigen mot en annen by
	for (const Krigsnytt n : krig.Folg(b)) if (n == Krigsnytt::Forslag) nyhet(Effekt::Krigstale, 0.75f); else if (n == Krigsnytt::Gikk) nyhet(Effekt::Avmarsj, 0.7f); else if (n == Krigsnytt::Framme) nyhet(Effekt::Fjernkamp, 0.6f); else if (krig.Stille(b)) nyhet(Effekt::Stillehjem, 0.6f); else nyhet(Effekt::Jubel, 0.35f);

	// handelsbåten: skipsklokka når den kommer, treverket mot brygga når den legger til, og seilet når den drar
	const bool her = b.baat.dager > 0 && !brygger.empty();
	if (her != inne) { nyhet(her ? Effekt::Baatklokke : Effekt::Seil, 0.35f + 0.45f * naer); stoet = her && !ny ? tid + LEGGERTIL : -1.0; }
	if (stoet >= 0.0 && tid >= stoet) { si(Effekt::Fortoyd, 0.8f * naer); stoet = -1.0; }
	inne = her;

	// alt dette hender om morgenen. Én nyhet om gangen, etter klokken hvis noen er død, og ingen når det er kamp hjemme
	if (!ny && b.graver.size() > graver) neste = std::max(neste, tid + KLOKKE);
	graver = b.graver.size(); if (b.strid.flokk) ko.clear();
	std::erase_if(ko, [&](const Nytt& n) { return tid - n.inn > GAMMELT; });
	if (!ko.empty() && tid >= neste && tid >= ko.front().inn + ETTER) { si(ko.front().lyd, ko.front().styrke); ko.erase(ko.begin()); neste = tid + MELLOM; }
	sist = b.tikk; begynt = true;
}
}
