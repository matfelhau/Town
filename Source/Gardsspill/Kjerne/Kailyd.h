#pragma once
// Lyden av brygga, handelsbåten, bud og svar mellom oss og de allierte, og køen for alt som hender om morgenen, også i styret (Styrelyd.*). Leser bygda og bestemmer selv takten. Ingen stemmer.
// Reglene står i Brygge.*, Handelsbaat.*, Bistand.* og Allianse.*. Tallene som kan tenkes endret, står øverst i Kailyd.cpp.

#include "Klang.h"
#include "Styre.h"

#include <map>
#include <set>
#include <utility>
#include <vector>

namespace klang
{
class Kailyd
{
public:
	/** Kalles hvert bilde når spillet går. kx og ky er midten av kameraet i ruter. Det som alt er i gang første gang, meldes ikke. */
	void Folg(const gard::Bygd& b, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser);

private:
	struct Nytt { Effekt lyd; float styrke; double inn; };
	bool begynt = false, inne = false; int sist = 0; size_t graver = 0; Tilfeldig r{2311}; double tid = 0.0, skvulp = 0.0, neste = 0.0, stoet = -1.0, skritt = 0.0; int igjen = 0; // igjen: skritt på plankene som ikke er hørt ennå
	Krigslyd krig; gard::styre::Tilstand styret; // slik det var forrige morgen
	std::vector<Nytt> ko; std::map<int, double> fiskere; /* når de sist sto på brygga */ std::set<int> pakter; int tilbud = -1; std::pair<int, int> spurt{-1, 0}; // spurt: byen som venter på hjelp, og dagen den spurte
};
}
