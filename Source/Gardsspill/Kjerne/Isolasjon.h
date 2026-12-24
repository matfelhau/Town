#pragma once
// Familien velger selv. Naboene setter maten utenfor og går ikke inn.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <span>

namespace gard::isolasjon
{
constexpr int VERSJON = 1, PROSENT = 100, GRUNN = 60, TREKK = 15, FEIL = 25;
constexpr int KORTERE = -1, LENGRE = 1; // endring i antall netter med plager
enum class Valg { Frisk, Aapent, Stengt };
struct Hus { Valg valg = Valg::Frisk; };
struct Person { int mot = 0, selskap = 0, ute = 0; }; // fra person::Akse, -1 til 1
// Etter sykdom om morgenen. Samme valg til siste syke er frisk.
Valg Morgen(Hus& hus, bool syk, std::span<const Person> familie, uint32_t slump);

struct Maaltid
{
	int hjemme = 0, paaTrappen = 0, mangler = 0; // spist fra hvert lager og udekket behov
	bool operator==(const Maaltid&) const = default;
};
// For åpent hus henter familien selv resten på vanlig måte.
Maaltid Mat(const Hus& hus, int behov, int hjemme, int hosNaboer);

struct Urt { const char* navn; const char* mot; };
inline constexpr Urt URTER[] = {
	{"Dewleaf", "Fever"},
	{"Bellroot", "Cough"},
	{"Duskmint", "Stomach ache"},
};
constexpr int ANTALL = int(sizeof URTER / sizeof *URTER);
using Skap = std::array<int, ANTALL>;
struct Kur
{
	int urt = -1, brukt = 0, netter = 0; // indeks i URTER, antall å føre, endring i nattens forløp
	bool operator==(const Kur&) const = default;
};
// Ved kveldsbesøket. Plage er radnummeret i URTER. Legen tar bare av det som finnes.
Kur Stell(int plage, bool nyLege, const Skap& skap, uint32_t slump);
void Skriv(std::ostream& o, const Hus& hus);
bool Les(std::istream& i, Hus& hus);
}
