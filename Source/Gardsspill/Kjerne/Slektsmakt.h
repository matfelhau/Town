#pragma once
#include <array>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::slektsmakt
{
constexpr int SUM = 10000, TAK = SUM / 2; // hundredeler av én prosent
struct Slekt
{
	int folk = 0, hus = 0, arbeid = 0, gode = 0, urett = 0; // levende slektninger, hus, utførte jobber, gode og urette gjerninger
	bool operator==(const Slekt&) const = default;
};
using Slekter = std::map<int, Slekt>; // fast slektsnummer
struct Grunn { const char* tekst = ""; int poeng = 0; };
struct Plass { int id = 0, andel = 0; std::array<Grunn, 2> grunner{}; };
std::vector<Plass> Regn(const Slekter& slekter); // størst andel først, deretter poeng og laveste nummer
void Skriv(std::ostream& ut, const Slekter& slekter);
bool Les(std::istream& inn, Slekter& slekter);
}
