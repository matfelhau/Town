#pragma once
#include <iosfwd>
#include <vector>

namespace gard::spor
{
constexpr int UTGAVE = 1, MAKS_SPOR = 128, VARIGHET = 3, SIKKER = 4;
enum class Slag { Fot, Borte, Vasket, Antall };
constexpr int VEKT[] = {2,2,3};
static_assert(sizeof(VEKT)/sizeof(*VEKT) == int(Slag::Antall));
struct Tegn
{
	Slag slag;
	int person; // den skoen passer eller den som eier redskapet
	int nr; // rute for fotspor, ellers redskapets nummer
	int dager = VARIGHET;
	bool funnet = false;
	bool operator==(const Tegn&) const = default;
};
struct Sak
{
	std::vector<Tegn> tegn;
	int anklaget = -1, skyldig = -1;
	bool operator==(const Sak&) const = default;
};
bool Legg(Sak& s, Slag slag, int person, int nr);
void Morgen(Sak& s, bool nysno);
int Let(Sak& s, int rute); // undersøker fotspor på denne ruta
bool Undersok(Sak& s, int redskap);
int Mistanke(const Sak& s, int person);
bool Anklag(Sak& s, int person);
bool Oppklar(Sak& s, int skyldig);
bool FeilPerson(const Sak& s);
void Skriv(std::ostream& o, const Sak& s);
bool Les(std::istream& i, Sak& s);
}
