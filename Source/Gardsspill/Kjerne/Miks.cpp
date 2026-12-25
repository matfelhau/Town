#include "Miks.h"

#include <algorithm>
#include <cmath>

namespace klang
{
Vekt Vekten(Effekt e)
{
	switch (e)
	{
	case Effekt::Feil: case Effekt::Horn: case Effekt::Gjennom: case Effekt::Trygt: case Effekt::Tent: case Effekt::Farvel: case Effekt::Sorgklokke: case Effekt::Ulvehyl: case Effekt::Varsko: case Effekt::Lynnedslag: case Effekt::Murbrudd: case Effekt::Brutt: return Vekt::Varsel;
	case Effekt::Hogg: case Effekt::Hakke: case Effekt::Hamre: case Effekt::Plask: case Effekt::Grav: case Effekt::Kurv: case Effekt::Planting: case Effekt::Gruvehakke: case Effekt::Ambolt: case Effekt::Blasebelg:
	case Effekt::Klinge: case Effekt::Stoet: case Effekt::Falt: case Effekt::Ramme: case Effekt::Boette: case Effekt::Hov: case Effekt::Fottrinn: case Effekt::Spis: case Effekt::Slipp: case Effekt::Plukk:
	case Effekt::And: case Effekt::Frosk: case Effekt::Kvitter: case Effekt::Vinger: case Effekt::Rev:
	case Effekt::Hone: case Effekt::Sau: case Effekt::Lam: case Effekt::Geit: case Effekt::Rotte: case Effekt::Snork: case Effekt::Gjesp: case Effekt::Skje: case Effekt::Vask: case Effekt::Doer: case Effekt::Vinsj: case Effekt::Spedbarn: case Effekt::Handel: case Effekt::Vogn: case Effekt::Morter:
	case Effekt::Skaal: case Effekt::Krus: case Effekt::Benk: case Effekt::SkrittStein: case Effekt::SkrittPlanke: case Effekt::Brostein: case Effekt::Gnag: case Effekt::Skvulp: return Vekt::Smaa;
	default: return Vekt::Vanlig;
	}
}

double Avstand(Effekt e)
{
	switch (e)
	{
	case Effekt::Slipp: case Effekt::Plukk: return 0.055;
	case Effekt::Hov: return 0.05;
	case Effekt::Fottrinn: case Effekt::SkrittStein: case Effekt::SkrittPlanke: return 0.34; // et skritt her og der. Tettere blir det en jevn tromming som dekker arbeidet
	case Effekt::Spis: return 0.12;
	case Effekt::Hogg: case Effekt::Hakke: case Effekt::Hamre: case Effekt::Grav: case Effekt::Gruvehakke: case Effekt::Ambolt: case Effekt::Brostein: case Effekt::Krus: return 0.24; // mange som arbeider sammen, skal høres som slag og ikke som en maskin
	case Effekt::Stoet: case Effekt::Falt: return 0.14;
	case Effekt::Klinge: return 0.16;
	case Effekt::Ramme: case Effekt::Boette: case Effekt::Doer: case Effekt::Skje: case Effekt::Vask: return 0.30;
	case Effekt::Knak: case Effekt::Trefall: return 1.5; // lange og tunge. I rask fart faller det flere trær i sekundet
	case Effekt::Feil: case Effekt::Hone: case Effekt::Sau: case Effekt::Lam: case Effekt::Geit: case Effekt::Rotte: case Effekt::And: case Effekt::Frosk: case Effekt::Kvitter: case Effekt::Vinger: case Effekt::Rev: return 0.25;
	case Effekt::Velkommen: case Effekt::Maal: case Effekt::Ferdig: case Effekt::Tent: case Effekt::Raser: case Effekt::Uhell: case Effekt::Venner: case Effekt::Uvenner: case Effekt::PortOpp: case Effekt::PortIgjen: case Effekt::Murbrudd: case Effekt::Smidd: case Effekt::Brakk: case Effekt::Klynk: return 0.60;
	case Effekt::Snork: case Effekt::Gjesp: case Effekt::Vinsj: case Effekt::Blasebelg: case Effekt::Vogn: case Effekt::Handel: case Effekt::Morter: case Effekt::Skaal: case Effekt::Benk: case Effekt::Gnag: case Effekt::Skvulp: return 0.80;
	case Effekt::Jubel: case Effekt::Klokker: case Effekt::Spedbarn: case Effekt::Knurr: case Effekt::Varsko: case Effekt::Reisende: case Effekt::TegnFugl: case Effekt::TegnDrom: case Effekt::TegnIld: case Effekt::Tolket: case Effekt::Allianse: case Effekt::Brutt: case Effekt::Sendebud: case Effekt::Frisk: case Effekt::Hjelpere: case Effekt::Avmarsj: case Effekt::Baatklokke: case Effekt::Fortoyd: case Effekt::Seil: case Effekt::Avslag: case Effekt::Stillehjem: case Effekt::Leder: case Effekt::Styreform: case Effekt::Stemt: case Effekt::Protest: case Effekt::Oppror: case Effekt::Krigstale: case Effekt::Fjernkamp: return 2.00;
	default: return Vekten(e) == Vekt::Smaa ? 0.10 : 0.03;
	}
}

// Rekkefølgen fra svakest til sterkest: det folk gjør, dyrene, knappene, gode nyheter, og øverst alarmen
float Nivaa(Effekt e)
{
	switch (e)
	{
	case Effekt::Klikk: return 2.0f;
	case Effekt::Kort: return -4.5f;                                                   // et trykk som de andre
	case Effekt::Ferdig: case Effekt::Velkommen: case Effekt::Sorgklokke: return -4.0f; // skal glede eller røre, ikke skremme som alarmen
	case Effekt::Knak: return -4.0f;                                                   // treet knaker før det faller, og fallet er det tunge
	case Effekt::Vask: return -5.0f; case Effekt::Gjesp: return -4.0f;                 // hverdagen er stillere enn arbeidet
	case Effekt::Hone: case Effekt::Hane: case Effekt::Sau: case Effekt::Lam: case Effekt::Geit: case Effekt::Ku: case Effekt::Hest: case Effekt::Hund: case Effekt::Katt: case Effekt::Rotte: case Effekt::Gaas: return -4.0f; // de sier noe hele dagen
	case Effekt::Hov: return 3.0f; case Effekt::SkrittStein: return 2.0f;
	case Effekt::Gnag: return 5.0f; case Effekt::Hjelpere: case Effekt::Avmarsj: return -3.5f;               // så vidt over nattelydene, og godt under hornet
	default: return 0.0f;
	}
}

Miks::Miks(std::vector<std::vector<float>> sekunder) : lengder(std::move(sekunder)), sist(lengder.size(), -100.0), utgaver(lengder.size(), 0) {}

int Miks::Ledig(int antall, double naa, int& opptatt) const
{
	int valgt = -1; opptatt = 0;
	for (int s = 0; s < antall; ++s) { if (ledig[s] > naa) ++opptatt; else if (valgt < 0) valgt = s; }
	return valgt;
}

Miks::Valg Miks::Spill(Effekt e, float styrke, double naa)
{
	constexpr double PLUKKPAUSE = 0.9; // sekunder uten plukk før tonen begynner nederst igjen
	const size_t nr = size_t(e); if (nr >= lengder.size() || lengder[nr].empty() || !(styrke > 0.0f)) return {};
	const float gikk = float(std::max(0.0, naa - klokke)); klokke = naa; travelt *= std::exp(-gikk / 2.0f); prat *= std::exp(-gikk / 8.0f);
	// Det spilleren selv gjør, spilles med full styrke, også når lyden ellers er en liten lyd fra bygda
	const Vekt vekt = (e == Effekt::Slipp || e == Effekt::Plukk) && styrke > 0.9f ? Vekt::Vanlig : Vekten(e); const bool smaa = vekt == Vekt::Smaa;
	const double siden = naa - sist[nr], minst = Avstand(e) * (smaa ? 1.0 + 0.22 * double(travelt) : 1.0); if (siden < minst) return {};
	if (smaa)
	{
		if (styrke < 0.012f * travelt) return {}; // det som er langt borte, drukner i det som er nær
		if (siden < minst * 3.0 && e != Effekt::Plukk) styrke *= 0.7f; // en jevn strøm dempes
		if (e != Effekt::Plukk) styrke *= r.Mellom(0.72f, 1.18f); // ingen slår like hardt hver gang
		styrke /= 1.0f + 0.045f * travelt; if (naa < varsel) styrke *= 0.5f;
	}
	if (e == Effekt::Feil) styrke = std::max(styrke, 0.85f); // kort, og må høres gjennom alt annet
	int opptatt = 0; const int valgt = Ledig(vekt == Vekt::Varsel ? STEMMER : smaa ? SMAA : VANLIGE, naa, opptatt); if (valgt < 0) return {};
	const int antall = int(lengder[nr].size()); int utgave = 0;
	if (e == Effekt::Plukk) utgave = siden > PLUKKPAUSE ? 0 : std::min(utgaver[nr] + 1, antall - 1);
	else if (antall > 1) utgave = (utgaver[nr] + 1 + int(r.Null1() * float(antall - 1) * 0.9999f)) % antall; // aldri den samme to ganger på rad
	const float sekunder = lengder[nr][size_t(utgave)]; ledig[valgt] = naa + double(sekunder) + 0.05; sist[nr] = naa; utgaver[nr] = utgave;
	if (smaa) travelt += e == Effekt::Fottrinn ? 0.3f : 1.0f; // skrittene skal ikke fortrenge arbeidet
	if (vekt == Vekt::Varsel) varsel = std::max(varsel, naa + std::min(1.8, double(sekunder)));
	return {valgt, utgave, styrke * std::pow(10.0f, Nivaa(e) / 20.0f)};
}

Miks::Valg Miks::Prat(float sekunder, float styrke, double naa)
{
	const float gikk = float(std::max(0.0, naa - klokke)); klokke = naa; travelt *= std::exp(-gikk / 2.0f); prat *= std::exp(-gikk / 8.0f);
	int opptatt = 0; const int valgt = Ledig(VANLIGE, naa, opptatt); if (valgt < 0 || !(styrke > 0.0f)) return {};
	styrke *= std::max(0.40f, 1.0f / (1.0f + 0.14f * prat)); if (naa < varsel) styrke *= 0.5f;
	prat += 1.0f; ledig[valgt] = naa + double(sekunder) + 0.05; return {valgt, 0, styrke};
}
}
