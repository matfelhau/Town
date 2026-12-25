// Sier fra mens det ennå er tid når skogen rundt bygda er i ferd med å ta slutt. Trær som hogges, vokser bare opp igjen hvis en skogvokter planter.
// Målt på små kart, hard: uten hytter er skogen borte etter fem til sju år, og da fryser rundt tre i hjel hver vinter. Den som bygger en hytte hver gang varselet kommer, mister ingen
#include "Bygd.h"
#include <cstdlib>

namespace gard
{
constexpr int NAER = 25;             // så mange ruter fra bålet er skogen nær nok til å regnes med
constexpr int VINTRE = 4;            // skogen bør holde til veden i så mange vintre. Et plantet tre bruker rundt ett år på å bli stort
constexpr int VED_PER_HYTTE = 200;   // så mye av veden for én vinter regnes en skogvokterhytte å dekke
constexpr const char* FORSTE = "The forest is running out. Build a forester's hut", *FLERE = "The forest is running out. Build one more forester's hut";

std::string Bygd::Skogvarsel() const
{
	const std::vector<int> baal = Alle(Slag::Baal); if (baal.empty() || folk.empty()) return "";
	int hytter = int(Alle(Slag::Skogvokterhytte).size()); for (int id : Alle(Slag::Tomt)) hytter += ting.at(id).blir == Slag::Skogvokterhytte;
	const int vinter = Vinterdager() * VedPerNatt(); if (hytter * VED_PER_HYTTE >= vinter) return "";
	const Ting& b = ting.at(baal[0]); const int trengs = VINTRE * vinter; int ved = 0;
	for (int y = b.y - NAER; y <= b.y + NAER; ++y) for (int x = b.x - NAER; x <= b.x + NAER; ++x) if (const Ting* t = Paa(x, y); t && (t->slag == Slag::Tre || t->slag == Slag::Plante) && (ved += tall::GIR_VED) >= trengs) return "";
	return hytter ? FLERE : FORSTE;
}

// Hyttetomter og småplanter teller i langtidsrådet, men de varmer ikke husene.
// Siste veksttikk er rett før årstiden skifter. Ved på lager teller bare én gang.
std::string Vedvarsel(const Bygd& g)
{
	const auto& baal = g.Alle(Slag::Baal); if (baal.empty() || g.folk.empty()) return "";
	int mangler = g.Vinterdager() * g.VedPerNatt() - g.Antall(VED); if (mangler <= 0) return "";
	const Ting& b = g.ting.at(baal.front());
	const int vekst = g.DagerTilVinter() * DOGN - g.tikk % DOGN - 1;
	for (int y = b.y - NAER; y <= b.y + NAER; ++y) for (int x = b.x - NAER; x <= b.x + NAER; ++x)
		if (const Ting* t = g.Paa(x, y); t && (t->slag == Slag::Tre || (t->slag == Slag::Plante && t->mengde >= tall::TRE_VOKSER - vekst)))
			if ((mangler -= tall::GIR_VED) <= 0) return "";
	for (int id : g.Alle(Slag::Tomt)) if (g.ting.at(id).blir == Slag::Skogvokterhytte)
		return "Not enough firewood for winter. Check the hut site and gather wood farther away";
	return "Not enough firewood nearby for winter. Gather wood farther away";
}
}
