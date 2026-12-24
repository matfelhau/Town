#pragma once
// Lyden av vinterfarene og av allierte som kommer. Leser bygda og bestemmer selv takten. Ingen stemmer.
// Reglene står i Vinterfare.* og Hjelpere.*. Tallene som kan tenkes endret, står øverst i Farelyd.cpp.

#include "Klang.h"

#include <set>
#include <vector>

namespace klang
{
class Farelyd
{
public:
	/** Kalles hvert bilde når spillet går. kx og ky er midten av kameraet i ruter. Det som alt er i gang første gang, meldes ikke. */
	void Folg(const gard::Bygd& b, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser);
	float Storm() const { return storm; } // vinterstormen, 0 til 1. Legges sammen med sandstormen i Omgivelser

private:
	bool begynt = false; int sist = 0, hvor = -1, slukker = 0; // tikken sist, lageret som brenner, og hvor mange som slukker
	std::set<int> framme; Tilfeldig r{1889}; double tid = 0.0, gnag = 0.0, boette = 0.0; float storm = 0.0f;
};
}
