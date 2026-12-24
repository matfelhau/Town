#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::spion
{
enum class Rolle { Gjest, Speider, Avslort, Dobbel };
struct Besok
{
	int person = -1, hjem = -1, by = -1, sist = 0;
	Rolle rolle = Rolle::Gjest;
	bool operator==(const Besok&) const = default;
};
struct Liv
{
	int hjemme, her; // antall nære venner hjemme og i byen
	bool modig, nysgjerrig;
};
struct Nytt
{
	int vakter, lager;
	bool operator==(const Nytt&) const = default;
};
struct Kveld
{
	bool spor = false, avslort = false, sendt = false;
	Nytt svar{};
	bool operator==(const Kveld&) const = default;
};

// Ett besøk per person. Ved ankomst om morgenen, med et eventuelt tilbud om jobb.
bool Ankom(Besok& b, int person, int hjem, int by, int dag, bool jobb, Liv liv);
// Hver kveld i byen. Bare spørsmålene er synlige for gjestene. Hjemstedet får bare svaret ved sendt.
Kveld Meld(Besok& b, int dag, Liv liv, Nytt sant, uint32_t slump);
void Skriv(std::ostream& o, const Besok& b);
bool Les(std::istream& i, Besok& b);
}
