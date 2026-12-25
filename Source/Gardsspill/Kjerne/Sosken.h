#pragma once
#include "Familie.h"
#include "Person.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <utility>

namespace gard::sosken
{
constexpr int DAGER = 3, NAG_SJANSE = 10, PROSENT = 100, SAMMEN = 120;
enum class Grunn : int { Mat, Plass, Leke, Antall };
enum class Mote { Bryllup, Grav };
enum class Pass { Nei, MedVoksen, Alene };
struct Strid
{
	Grunn grunn = Grunn::Mat;
	int igjen = 0; // null er et gammelt nag
	bool blirNag = false;
	bool operator==(const Strid&) const = default;
};
struct Bok
{
	int dag = 0;
	std::map<std::pair<int,int>, Strid> uenige; // laveste id først, bare uoppgjorte saker
	bool operator==(const Bok&) const = default;
};
struct Arbeid { int verksted = -1; person::Fag fag = person::Fag::Ingen; };

bool Sosken(const familie::Person& a, const familie::Person& b);
Pass Passe(const Bok& bok, const familie::Person& eldre, const familie::Person& liten, bool voksenTilStede);
int Fart(const Bok& bok, const familie::Person& a, Arbeid x, const familie::Person& b, Arbeid y); // prosent
bool Krangle(Bok& bok, const familie::Person& a, const familie::Person& b, Grunn grunn, uint32_t slump);
void Morgen(Bok& bok, int dag);
bool Forson(Bok& bok, int a, int b, Mote hvor); // når begge ønsker å bli venner igjen
void Skriv(std::ostream& o, const Bok& bok);
bool Les(std::istream& i, Bok& bok);
}
