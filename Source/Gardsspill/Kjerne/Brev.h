#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::brev
{
enum class Nytt { Savn, IBehold, Tap };
enum class Valg { Underveis, LesHoyt, Behold, Gjem, SiFra, Brenn, Svar };
struct Brev
{
	int fra = -1, til = -1, sendt = 0, framme = 0, lestAv = -1;
	Nytt nytt = Nytt::Savn;
	bool hemmelig = false;
	Valg valg = Valg::Underveis;
	bool operator==(const Brev&) const = default;
};
struct Reise
{
	bool ute, savner, trygg, mistetNoen, fortrolig;
};
struct Leser
{
	int id;
	bool selskapelig, skaanerAndre, vennAvAvsender, vennAvMottaker;
};
struct Hendelse
{
	Valg valg = Valg::Underveis;
	int til = -1; // hvem leseren sier fra til eller svarer
	bool operator==(const Hendelse&) const = default;
};

// Ett brev per nyhet. Den som er ute, skriver når det er noe å fortelle.
bool Send(Brev& b, int fra, int til, int dag, Reise r, uint32_t slump);
// Når noen får tak i brevet. Bare LesHoyt gjør innholdet kjent for alle.
Hendelse Aapne(Brev& b, int dag, Leser leser);
void Skriv(std::ostream& o, const Brev& b);
bool Les(std::istream& i, Brev& b);
}
