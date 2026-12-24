#pragma once
// Hvor lenge maten og veden varer, og om bygda klarer vinteren. Regnes ut av det som er på lager, det folkene trenger, og det de har laget de siste dagene. Husker ingenting.
#include "Statistikk.h"

namespace gard::stat
{
constexpr int PR_SPAADAG = 24; // punkter per dag framover
struct Spaadd
{
	double naa = 0.0, lages = 0.0, trengs = 0.0;    // på lager nå, laget per dag i det siste, og brukt per dag eller per vinternatt
	std::vector<double> linje, uten;                 // hvor mye det blir, med samme arbeid som i det siste og uten noe mer arbeid. Det første punktet er nå
	double tomt = -1.0, tomtUten = -1.0;            // dager til det er slutt, eller -1 når det varer til våren
	double Igjen() const { return linje.empty() ? naa : linje.back(); } // når våren kommer
};
struct Prognose { bool kjent = false; /* er bygda fulgt lenge nok til å vite hvor mye som lages? */ double vinter = 0.0, vaar = 0.0; /* dager til vinteren begynner, 0 når det er vinter, og til den er over */ Spaadd mat, ved; };
Prognose Spaa(const Bygd& b, const Statistikk& s);
}
