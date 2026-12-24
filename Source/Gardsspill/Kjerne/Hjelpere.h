#pragma once
// Allierte som kommer og slåss sammen med bygda når den blir angrepet. Andre trinn av alliansene, se Allianse.h.
// De går hjemmefra som en vanlig flokk (Aerend::Vern), står i bygda til angrepet er over, og går hjem igjen. Den som faller, er borte for byen sin.
// Reglene for hvem som sender, kjenner ikke Bygd. Koblingen til slaget står nederst i Hjelpere.cpp.
#include "Allianse.h"
#include "Herjing.h"

namespace gard::hjelpere
{
// Tallene er ikke godkjent av Mathias ennå
constexpr int MEST = 6;                         // så mange sender en by på det meste. Aldri flere enn halvparten av de voksne
constexpr int MINST = 8;                        // en by med færre voksne enn dette trenger dem selv
constexpr int STYRKE = 100, MOT = 80;            // de som kommer, er valgt ut, som de som angriper

// Nummeret i slaget. Egne folk har små numre, så de blandes aldri sammen
constexpr int PER = 32; static_assert(MEST < PER);
constexpr int Nummer(int flokk, int i) { return herjing::GJEST + flokk * PER + i; }
const nabo::Innbygger* Hvem(const nabo::Verden& v, int nummer, int* by = nullptr); // nullptr når det ikke er en av dem

std::vector<allianse::Nytt> Send(const allianse::Allianser& a, nabo::Verden& v, const nabo::Bygda& vi); // hver morgen, etter allianse::NyMorgen
}
