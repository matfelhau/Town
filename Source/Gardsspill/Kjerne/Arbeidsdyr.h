#pragma once
#include "Husdyr.h"

namespace gard::arbeidsdyr
{
enum class Art { Hest, Hund, Antall };
enum class Underlag { Vei, Skog };
struct Dyr
{
	Art art;
	int alder = 0, folger = 0;
	bool mett = false, sliten = false;
	bool operator==(const Dyr&) const = default;
};
struct Lass
{
	int igjen, framme = 0;
};
bool Gammelt(const Dyr& d);
int Morgen(Dyr& d, int forlager); // returnerer brukt fôr, hvile krever en egen turpause
void Hvil(Dyr& d);
int Trekk(Dyr& d, Lass& lass, Underlag hvor); // flytter varer, returnerer antall flyttet
bool Folg(Dyr& d, int person); // første tur knytter hunden til én person
void Skriv(std::ostream& o, const Dyr& d);
bool Les(std::istream& i, Dyr& d);
}
