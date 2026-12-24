#pragma once
// Hva byen er mest kjent som blant de andre byene: størst, tryggest, rikest eller mest fryktet. Ingen velger det. Det følger av det som har skjedd, og skifter høyst én gang i året.
// Et mål er i prosent, der 100 er som en vanlig by. Kjenner ikke Bygd, og påvirker ingenting ennå.
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::kallenavn
{
enum class Ry : int { Ingen, Storst, Tryggest, Rikest, Fryktet, Antall };
struct By { int folk = 0; long long varer = 0; };       // varer er verdien av det som ligger på lager
struct Dagen
{
	int dag = 0; By vi; std::vector<By> andre;           // de andre byene som finnes, også de som ikke har hørt om oss
	bool kjent = false;                                  // om noen av dem vet at vi finnes
	long long vold = 0, seire = 0, fiender = 0;          // tall som bare vokser: drepte og tapte angrep, angrep vi slo tilbake, og fiender som falt
	int hat = 0;                                         // det sterkeste hatet mot oss, 0 til 100
};
struct Tilstand
{
	Ry kjent = Ry::Ingen, kandidat = Ry::Ingen; int siden = 0, dager = 0; // siden er dagen navnet kom, og dager er morgener på rad med samme kandidat
	int dag = 0, trygg = 0, skrekk = 0;                  // siste dag telt, siste dag med vold, og hvor redde de andre er etter det vi har gjort
	long long vold = 0, seire = 0, fiender = 0;          // det som var talt sist
	bool operator==(const Tilstand&) const = default;
};

int Maal(const Tilstand& t, const Dagen& d, Ry s);     // etter Morgen. 100 er som en vanlig by
bool Morgen(Tilstand& t, const Dagen& d);                // true når navnet endret seg
std::string Navn(const std::string& by, Ry s);         // "Oakrest the Safe", eller bare navnet når den ikke er kjent for noe
const char* Linje(Ry s);                               // en setning til oversikten, tom for Ingen

void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
