#pragma once
// Én livsdrøm per person. Bygda eier personene, slektskapet, varene og det som faktisk skjer.
// Oppsparte dagsverk er mål på innsats, ikke et lager eller betaling for et bygg.
#include <cstdint>
#include <iosfwd>

namespace gard::livsdrom
{
enum class Maal : int { Ingen, Smie, Hav, Antall }; // nye mål sist, tallene lagres
enum class Fase : int { Uten, Vil, Tom, Gitt, Ofret, Naadd, Antall };
constexpr int VERSJON = 1, HVILE = 5, UTSATT = 30, HJELP = 2, GLEDE = 3, STOLTHET = 2, HEMMELIG = 4;
constexpr int MAKS_GLEDE = 12;
struct Onske { const char* navn; int dagsverk; bool vaar; };
inline constexpr Onske ONSKER[] = {
	{"", 0, false},
	{"A forge of my own", 240, false},
	{"To see the sea", 3, true}
};

struct Liv
{
	Maal maal = Maal::Ingen;
	Fase fase = Fase::Uten;
	int innsats = 0, ventet = 0, tom = 0, glede = 0;
	bool hemmelig = false;
	Maal avkall = Maal::Ingen; // barnets minne om det en forelder la bort. Består også om forelderen dør
	bool operator==(const Liv&) const = default;
};

struct Dag
{
	Maal lyst = Maal::Ingen; // fra personens interesser og erfaring, ikke en ordre
	bool vendepunkt = false, gammel = false, voksen = false, venner = false;
	bool vaarstart = false, kanDra = false, overskudd = false;
	Maal enAnnenNaadde = Maal::Ingen, naadde = Maal::Ingen; // nye hendelser, ikke det personen eier fra før
};
struct Svar
{
	bool ny = false, endret = false, ekstraArbeid = false, pakker = false, drar = false;
	bool klar = false, hjelp = false, gratulererOgGaar = false, oppfylt = false;
	Maal oppdaget = Maal::Ingen;
	bool operator==(const Svar&) const = default;
};

// Én gang per morgen. Meld tilbake i naadde når drømmen faktisk gikk i oppfyllelse.
// Ved andres seier går personen hjem i stedet for å arbeide med drømmen den dagen.
Svar Morgen(Liv& l, const Dag& d, uint32_t slump);
// Ved familiebegivenheter. Bruk bare på forelder og eget barn. Barnet velger ut fra sin egen interesse.
bool GiVidere(Liv& forelder, Liv& barn, Maal barnetsLyst);
bool LeggBort(Liv& forelder, Liv& barn, bool barnetTrengerHjelp);
void Skriv(std::ostream& o, const Liv& l);
bool Les(std::istream& i, Liv& l);
}
