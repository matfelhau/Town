#pragma once
// Fangene i bygda, slik de ses: hvor de sitter eller ligger, og det som står når man peker på en av dem.
// Hvordan de har det, bestemmes i Krigsfolk, og hva som skjer med dem, i Slagene.cpp. Her endres ingenting, og ingenting lagres.
#include "Byplan.h"
#include "Krigsfolk.h"

namespace gard::fangeleir
{
constexpr int RAD = 3, LIGGER = 60;              // så mange ved siden av hverandre, og med dårligere helse enn dette klarer de ikke å sitte
constexpr double BREDT = 2.3, DYPT = 1.5;        // ruter mellom dem

// En figur for hver av fangene som er med i begge listene. x og y er midten av den bakerste raden, i ruter. Natt: alle ligger
std::vector<byplan::Figur> Folk(const nabo::Folkeflokk& hvem, const krigsfolk::Krigsfolk& k, double x, double y, bool natt);
const krigsfolk::Fange* Finn(const krigsfolk::Krigsfolk& k, const nabo::Innbygger& q);

// Det som står i boksen. fare er rødt, og ellers er alt som vanlig
struct Boks { std::string tittel, helse, trives, siden; bool fare = false; };
Boks Om(const krigsfolk::Fange& f, const std::string& by, const std::string& lege, int dag);
}
