#pragma once
// Lager det store kartet: biomer, elver, innsjøer, trær, berg og startstedet. Uten noe fra Unreal og uten Bygd.h.
// Samme tall og størrelse gir alltid nøyaktig samme kart, også på en annen maskin: alt regnes med heltall.
#include <cstdint>
#include <vector>

namespace gard
{
enum class Biom : int { Skog, Eng, Fjell, Myr };
constexpr int BIOMER = 4, KARTB = 144, KARTH = 102; // størrelsen på det første store kartet

struct Kart
{
	struct Punkt { int x = 0, y = 0; };
	int B = 0, H = 0; uint32_t fro = 0;
	std::vector<uint8_t> biom;       // Biom per rute, også under vann
	std::vector<uint8_t> vann;       // 1 der ingen kan gå. Passer rett inn i Bygd::vann
	std::vector<uint8_t> vad;        // 1 på vadesteder: grunt vann man går over, så vann er 0 her
	std::vector<uint8_t> sti;        // 1 på dyretråkk fra start til hvert biom og til vannet. Aldri trær eller berg
	std::vector<Punkt> traer, berg;  // én rute hver, aldri i vann, på vadested eller på hverandre
	int sx = 0, sy = 0;              // midten av lysningen, der bålet skal stå. Ellipsen i Lysning er alltid tom, unntatt de tre bergene øst for bålet

	Biom Paa(int x, int y) const { return Biom(biom[size_t(y) * B + x]); }
	bool Lysning(int x, int y) const { const int a = x - sx, b = y - sy; return a * a + 2 * b * b < 118; } // samme lysning som i NyDal
};

// Minste størrelse er 120 x 85. Mindre tall rundes opp dit
Kart LagKart(uint32_t fro, int b = KARTB, int h = KARTH);
}
