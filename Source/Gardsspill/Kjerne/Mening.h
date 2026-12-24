#pragma once
// Én tilstand per voksen. Bygda fyller ut forholdene og kaller Morgen én gang per døgn.
#include <array>
#include <iosfwd>
#include <vector>

namespace gard::mening
{
constexpr int TAK = 100, DAARLIG = -25, DAGER = 5, VIS = 3, VERSJON = 1;
enum class Sak { Mat, Seng, Varme, Venner, Sorg, Hjem, Vei, Rett, Igar, Antall };
struct Forhold
{
	int matdager = 0;
	bool seng = false, varme = false;
	int venner = 0, naboerDode = 0;
	bool bosted = false; // eget hjem
	int arbeidsvei = 0; // ruter
	bool rettferdig = true;
	int igar = 0;
};
struct Grunn { Sak sak = Sak::Antall; int poeng = 0; const char* tekst = ""; };
using Bidrag = std::array<int, int(Sak::Antall)>;
struct Tilstand { int mening = 0, daarlige = 0; Bidrag bidrag{}; };
struct Oversikt { double snitt = 0; int misfornoyde = 0; Grunn vanligst; int antall = 0; };

Bidrag Regnskap(const Forhold& f); // alle bidrag, også gårsdagens virkning
int Mening(const Forhold& f);
std::array<Grunn, VIS> Grunner(const Forhold& f);
void Morgen(Tilstand& t, Forhold f); // henter gårsdagens tall fra t
bool VilDra(const Tilstand& t);
Oversikt Byen(const std::vector<Tilstand>& folk);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
