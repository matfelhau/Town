#pragma once
#include "Tall.h"
#include <iosfwd>
#include <vector>

namespace gard::skikker
{
constexpr int AAR = 4 * tall::AARSDAGER, MINNETID = 5 * AAR, MAKS = 5;

enum class Hendelse : int { Sultevinter, Dodsfall, Fred };
struct Regel { const char* navn; int etter; bool flereDatoer; };
inline constexpr Regel REGLER[] = { // i samme rekkefølge som Hendelse. Dager fra hendelsen til første markering
	{"A quiet day", 1, false},
	{"Flowers for the dead", 1, true},
	{"Peace day", AAR, false}
};

struct Skikk
{
	Hendelse grunn = Hendelse::Sultevinter;
	int start = 0, sist = 0; // første og siste gang det hendte. Start bestemmer merkedagen for godt
	bool operator==(const Skikk&) const = default;
};
struct Skikker
{
	int dag = 0;
	std::vector<Skikk> liste; // eldst minne først
	bool operator==(const Skikker&) const = default;
};

void Morgen(Skikker& s, int dag); // kall før dagens hendelser, fra dag 1
void Merk(Skikker& s, Hendelse h); // sultevinter meldes siste vinterdag
std::vector<Skikk> Idag(const Skikker& s);
void Skriv(std::ostream& o, const Skikker& s);
bool Les(std::istream& i, Skikker& s);
}
