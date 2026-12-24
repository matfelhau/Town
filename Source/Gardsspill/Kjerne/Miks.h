#pragma once
// Miksen: hvilke av lydene som slipper til, på hvilken stemme og hvor sterkt. Uten Unreal, så prøvene kan høre en full bygd slik den låter i spillet.
#include "Klang.h"

namespace klang
{
/** Varsler skal alltid høres. Små lyder kommer ofte, og viker for alt annet. */
enum class Vekt : int { Smaa, Vanlig, Varsel };
Vekt Vekten(Effekt e);
/** Sekunder det minst går mellom to like lyder. */
double Avstand(Effekt e);
/** Hvor mye lyden skrus opp eller ned, i desibel, så den ligger der den skal i forhold til de andre. Målt i Tester/miks_test.cpp. */
float Nivaa(Effekt e);

class Miks
{
public:
	static constexpr int STEMMER = 12, SMAA = 7, VANLIGE = 10; // små og vanlige lyder får ikke bruke de siste stemmene
	struct Valg { int stemme = -1, utgave = 0; float styrke = 0.0f; }; // stemme -1: lyden spilles ikke
	/** Sekundene i hver utgave av hver lyd. */
	explicit Miks(std::vector<std::vector<float>> sekunder = {});
	/** naa er sekunder på en klokke som aldri går bakover. */
	Valg Spill(Effekt e, float styrke, double naa);
	/** En replikk. Prater det mange lenge, blir de til et lavt sorl. */
	Valg Prat(float sekunder, float styrke, double naa);
	/** Hvor sterk naturen og musikken skal være nå, fra 0 til 1. Den viker for varsler. */
	float Bakgrunn(double naa) const { return naa < varsel ? 0.45f : 1.0f; }

private:
	int Ledig(int antall, double naa, int& opptatt) const;
	std::vector<std::vector<float>> lengder; std::vector<double> sist; std::vector<int> utgaver; double ledig[STEMMER] = {};
	Tilfeldig r{2027}; double klokke = 0.0, varsel = 0.0; float travelt = 0.0f, prat = 0.0f; // omtrent hvor mange små lyder og replikker som har vært i det siste
};
}
