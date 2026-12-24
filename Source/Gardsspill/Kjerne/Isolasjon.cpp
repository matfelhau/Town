#include "Isolasjon.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::isolasjon
{
Valg Morgen(Hus& hus, bool syk, std::span<const Person> familie, uint32_t slump)
{
	if (!syk || familie.empty()) hus.valg = Valg::Frisk;
	else if (hus.valg == Valg::Frisk)
	{
		// Forsiktige, stille og hjemmekjære vil helst bli inne. Alle teller like mye.
		int64_t sum = 0;
		for (const auto& p : familie)
			sum += std::clamp(p.mot, -1, 1) + std::clamp(p.selskap, -1, 1) + std::clamp(p.ute, -1, 1);
		int sjanse = std::clamp(GRUNN - int(TREKK * sum / int64_t(familie.size())), 0, PROSENT);
		hus.valg = int(slump % PROSENT) < sjanse ? Valg::Stengt : Valg::Aapent;
	}
	return hus.valg;
}

Maaltid Mat(const Hus& hus, int behov, int hjemme, int hosNaboer)
{
	behov = std::max(0, behov);
	int eget = std::clamp(hjemme, 0, behov);
	int levert = hus.valg == Valg::Stengt ? std::clamp(hosNaboer, 0, behov - eget) : 0;
	return {eget, levert, behov - eget - levert};
}

Kur Stell(int plage, bool nyLege, const Skap& skap, uint32_t slump)
{
	if (plage < 0 || plage >= ANTALL) return {};
	if (nyLege && int(slump % PROSENT) < FEIL)
	{
		std::array<int, ANTALL> andre{};
		int antall = 0;
		for (int i = 0; i < ANTALL; ++i) if (i != plage && skap[i] > 0) andre[antall++] = i;
		if (antall) return {andre[slump / PROSENT % antall], 1, LENGRE};
	}
	return skap[plage] > 0 ? Kur{plage, 1, KORTERE} : Kur{};
}

void Skriv(std::ostream& o, const Hus& hus) { o << VERSJON << ' ' << int(hus.valg) << ' '; }
bool Les(std::istream& i, Hus& hus)
{
	int v, valg;
	if (!(i >> v) || v != VERSJON || !(i >> valg)) return false;
	hus.valg = Valg(std::clamp(valg, int(Valg::Frisk), int(Valg::Stengt)));
	return true;
}
}
