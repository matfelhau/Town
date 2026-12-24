#pragma once
#include <iosfwd>
#include <set>

namespace gard::loefter
{
constexpr int UTGAVE = 1, MAKS_VELGERE = 10000, HOLDT = 4, BROT = -6;
enum class Sak { Mat, Senger, Vakttaarn, Antall };
enum class Utfall { Tom, Valgkamp, Venter, Tapte, Holdt, Brot, Antall };
struct Lofte
{
	int kandidat = -1, maal = 0, frist = 0; // minst så mange ved utgangen av fristdagen
	Sak sak = Sak::Mat;
	Utfall utfall = Utfall::Tom;
	std::set<int> horte;
	bool operator==(const Lofte&) const = default;
};
// Ett løfte per post. Behold avsluttede poster når neste valg starter.
bool Lov(Lofte& l, int kandidat, Sak sak, int maal, int frist);
bool Hor(Lofte& l, int velger);
bool Valg(Lofte& l, int valgt, int dag);
struct Opptelling
{
	int mat, senger, vakttaarn;
};
bool Kveld(Lofte& l, int dag, Opptelling b);
int Husker(const Lofte& l, int velger, int kandidat);
void Skriv(std::ostream& o, const Lofte& l);
bool Les(std::istream& i, Lofte& l);
}
