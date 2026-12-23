#pragma once
// Leser versjonshistorikken i Content/Bilder/whatsnew.txt. Hvordan filen skrives, står øverst i den
#include <string>
#include <vector>

namespace gard::nyheter
{
struct Linje { bool rettet; std::string tekst; };
struct Utgave { std::string nummer, dato; int aar = 0, maaned = 0, dag = 0; std::vector<Linje> linjer; };

std::vector<Utgave> Les(const std::string& tekst, std::string& feil); // nyeste først. feil er tom når alt var riktig, ellers er det første som var galt. Resten leses likevel
bool Nyere(const std::string& a, const std::string& b);               // 0.10 er nyere enn 0.9
}
