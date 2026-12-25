#pragma once
// Hva som skal høres fra styret i byen: ny leder, ny styreform, valg og avstemninger, protest og opprør. Sammenligner bare styret før og etter en morgen, og endrer ingenting. Ingen stemmer.
// Kailyd spiller det i den samme køen som de andre morgennyhetene. Reglene står i Styre.*, og hva som sies om det, i Styringen.cpp.

#include "Klang.h"
#include "Lov.h"
#include "Styre.h"

#include <vector>

namespace klang
{
/** Det som skal høres etter morgenen, i rekkefølge. Tomt når det er samme dag. */
std::vector<Lytter::Hendelse> Styrelyd(const gard::styre::Tilstand& foer, const gard::styre::Tilstand& naa);
/** Om det er stemt over en lov siden sist, uansett svar. Da høres Stemt. */
bool Lovstemt(const gard::lov::Lovbok& foer, const gard::lov::Lovbok& naa);
/** Hendelsene over har sin egen lyd, så skjermen skal ikke spille feillyden til dem i tillegg. */
bool HarLyd(gard::styre::Hendelse::Slag s);
}
