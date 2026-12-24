#pragma once
#include <iosfwd>

namespace gard::rettssak
{
constexpr int UTGAVE = 1, MAKS = 100;
enum class Side { Klager, Anklaget, Vitne };
enum class Utfall { Venter, Fri, Unnskyldning, Dom };
struct Lov
{
	int krav, litenSkade, tapVedFavorisering;
};
struct Sak
{
	int skade = 0, bevis = 0; // bevis med fortegn, positivt taler for skyld
	int klager = -1, anklaget = -1, vitne = 0; // dommerens tillit til hver forklaring
	bool hortVitne = false, angrer = false;
	bool operator==(const Sak&) const = default;
};
struct Svar
{
	Utfall utfall = Utfall::Venter;
	int tap = 0; // bygdas tap av tillit til reglene
	bool operator==(const Svar&) const = default;
};
// Vitnets fortegn angir hvem det støtter. Bare den anklagede kan be om unnskyldning.
bool Hor(Sak& s, Side side, int tillit, bool angrer = false);
Svar Vurder(const Sak& s, Lov lov, bool skaanerVenn);
void Skriv(std::ostream& o, const Sak& s);
bool Les(std::istream& i, Sak& s);
}
