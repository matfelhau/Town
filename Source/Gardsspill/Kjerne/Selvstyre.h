#pragma once
// Hvem som bestemmer hva: spilleren eller folkene, for hvert område. Reglene spør alltid om området (Bygd::Folkene) og aldri om nivået, for nivåene er bare ferdige oppsett.
// Normal er slik spillet alltid har vært. Kjenner ikke Bygd. Hva bygda gjør når et område står på folkene, er i Bystyre.cpp.
#include <array>
#include <iosfwd>

namespace gard::selvstyre
{
// Lagres. Et nytt område er én linje her (sist), én i tabellen i Selvstyre.cpp og ett sted der reglene spør om det
enum class Omraade : int { Behov, Venner, Jobber, Bygging, Mat, Handel, Forsvar, Utforsking, Antall };
constexpr int OMRAADER = int(Omraade::Antall);
enum class Nivaa : int { Av, Lite, Vanlig, Mye, Film, Eget, Antall }; // lagres ikke. Eget er alt som ikke er et av de andre

using Valg = std::array<bool, OMRAADER>;        // sann der folkene bestemmer
Valg Oppsett(Nivaa n);                          // Eget gir Vanlig
Nivaa Nivaaet(const Valg& v);
inline Valg Vanlig() { return Oppsett(Nivaa::Vanlig); }

constexpr int MANGE = 12;                       // så mange folk er det slitsomt å passe på alle behovene til
const char* Raad(const Valg& v, int folk);      // engelsk, eller nullptr. Det foreslås bare, ingenting endres av seg selv

const char* Navn(Omraade o); const char* Hva(Omraade o); const char* Navn(Nivaa n); const char* Hva(Nivaa n); // engelsk
void Skriv(std::ostream& o, const Valg& v); bool Les(std::istream& i, Valg& v); // tåler færre områder enn nå, og da er de nye som i Vanlig
}
