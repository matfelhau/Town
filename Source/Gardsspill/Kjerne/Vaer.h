#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::vaer
{
// De fire første følger Tellere.h.
enum class Slag : int { Klart, Regn, Uvaer, Snoe, Vind, Torke, Flom, Antall };
struct Effekt { int vekst, ute, gange, fiske, ved; bool lyn; };
struct Type { const char* navn; int sjanse[4]; Effekt effekt; int lyn; };
inline constexpr Type typer[] = {
	{"Clear",    {45,50,35,30}, {100,100,100,100,100,false},  0},
	{"Rain",     {25,12,28, 5}, {120, 90, 95,110,105,false},  0},
	{"Storm",    { 5, 6, 8, 5}, { 70, 60, 80, 40,120,false}, 20},
	{"Snow",     { 0, 0, 0,45}, {  0, 75, 80, 60,140,false},  0},
	{"Wind",     {17,14,20,15}, { 95, 95, 95, 80,110,false},  0},
	{"Drought",  { 4,16, 3, 0}, { 40, 85,100, 70, 90,false},  0},
	{"Flood",    { 4, 2, 6, 0}, { 20, 50, 60, 50,115,false},  0}
};
constexpr int MAKS_DAGER = 3, FEILVARSEL = 12, PROSENT = 100, VERSJON = 1;
struct Tilstand
{
	int dag = 0, rekke = 0;
	Slag idag = Slag::Klart;
	uint32_t neste = 0; // morgendagens trekk må være kjent når varselet vises
	bool lyn = false;
};
Slag Morgen(Tilstand& t, int dag, int aarstid, uint32_t slump);
Slag Varsel(const Tilstand& t, int nesteAarstid); // bruk årstiden som gjelder i morgen
Effekt Virkning(const Tilstand& t);
const char* Himmel(Slag s);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
