#pragma once
#include "Vare.h"
#include <array>
#include <cstdint>
#include <iosfwd>

namespace gard::tyveri
{
enum class Grunn : int { Ingen, Sult, Gjeld, Urett, Antall };
struct Liv { bool sult = false, gjeld = false, urett = false; };
struct Regel { Grunn grunn; bool Liv::*plage; int dager; std::array<Vare, VARER> valg; };
// Første mulige grunn og vare. Den som sulter tar bare mat.
inline constexpr Regel REGLER[] = {
	{Grunn::Sult, &Liv::sult, 3, {FISK, KAAL, BAER, VARER}},
	{Grunn::Gjeld, &Liv::gjeld, 4, {KRYSTALL, JERN, STEIN, KULL, VED, FISK, KAAL, BAER}},
	{Grunn::Urett, &Liv::urett, 5, {VED, STEIN, FISK, KAAL, BAER, JERN, KULL, KRYSTALL}}
};
constexpr int MENGDE = 1, PROSENT = 100, VERSJON = 1;
struct Lager { int id = -1; std::array<int, VARER> varer{}; }; // unik id også for personens egen beholdning
struct Handling
{
	Grunn grunn = Grunn::Ingen;
	int fra = -1, til = -1;
	Vare vare = VARER;
	int antall = 0;
	bool sett = false;
	bool operator==(const Handling&) const = default;
};
struct Tilstand
{
	int dag = 0;
	std::array<int, int(Grunn::Antall) - 1> dager{};
	Handling tatt; // kvittering til i natt, ingen ekstra varer
	bool operator==(const Tilstand&) const = default;
};

// Én tilstand per person. Begge kall flytter varene selv. Ikke før dem som laget eller brukt.
// Sett gjelder bare denne handlingen. Vitner kan også se den som leverer tilbake.
Handling Morgen(Tilstand& t, int dag, Liv liv, Lager& eier, Lager& egen, bool sett);
Handling Natt(Tilstand& t, int dag, int samvittighet, uint32_t slump, Lager& eier, Lager& egen, bool sett);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
