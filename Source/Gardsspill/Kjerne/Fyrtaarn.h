#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::fyrtaarn
{
constexpr int VED_PER_NATT = 1, PROSENT = 100, LYSFAKTOR = 4;
struct Sikt { int grunn, vente, rekkevidde; }; // prosent på grunn, prosent som må vente, lysrekkevidde i ruter
constexpr Sikt KLART{0, 0, 0}, DAGTAAKE{6, 16, 0}, MORKT{8, 20, 120}, NATTAAKE{20, 36, 60};
struct Fyr
{
	int dag = 0, vokter = -1; // id til den som faktisk står vakt
	bool fyrt = false; // nattens ved er lagt på, også om vokteren går
	bool operator==(const Fyr&) const = default;
};
enum class Utfall { Hjemme, Vent, Grunn };

// Ved skumring og vaktskifte. Ingen frivillig på plass gir vokter = -1. Svaret er brukt ved.
int Vakt(Fyr& f, int dag, int vokter, int ved);
bool Lyser(const Fyr& f, int dag, bool natt);
// Én innseiling ved kysten. Avstanden måles fra fyret. Vent betyr å bli liggende til neste forsøk.
Utfall Innseiling(const Fyr& f, int dag, bool natt, bool taake, int avstand, uint32_t slump);
void Skriv(std::ostream& o, const Fyr& f);
bool Les(std::istream& i, Fyr& f);
}
