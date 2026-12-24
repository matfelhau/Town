#pragma once
// Markedsdag uten mynter. Hver husstand lager småting på fritiden og har dem hjemme. På markedsdagen bytter den det den har for mye av, mot det den mangler.
// Tingene er ikke varene i Vare.h: lageret, maten og veden røres aldri. For hver ting er det som finnes, alltid laget minus borte. Kjenner ikke Bygd.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::marked
{
enum class Kram : int { Krukke, Skjerf, Honning, Kurv, Lys, Leke, Antall }; // nye legges til sist
constexpr int TING = int(Kram::Antall), HVER = 2, MER = 3; // hver voksen lager noe hver HVER dag, til husstanden har MER flere enn den trenger
using Skap = std::array<int, TING>;

struct Bod { int hus = 0, hvem = -1, folk = 0, barn = 0; }; // hvem er den som står i boden. folk er alle i husstanden, også barna
struct Bytte { int hus = 0, hvem = -1, tilHus = 0, tilHvem = -1; Kram gir = Kram::Krukke, faar = Kram::Krukke; bool operator==(const Bytte&) const = default; }; // én ting mot én ting
struct Tilstand
{
	std::map<int, Skap> skap;           // det hver husstand har, etter id-en til huset. Tingene følger huset, så de går i arv med det
	std::array<long long, TING> laget = {}, borte = {};
	std::vector<Bytte> sist; int dag = 0; // byttene på den siste markedsdagen, og hvilken dag det var
	bool operator==(const Tilstand&) const = default;
};

const char* Navn(Kram t, bool flere = false);
Kram Fag(int person);                       // det denne personen lager
int Trenger(Kram t, const Bod& b);
int Verdi(Kram t, int har, int trenger);    // hva én til er verdt for den som har så mange. 0 når ingen der trenger den
void Lag(Tilstand& m, const Bod& b, int person);  // én ting, hvis det er bruk for den
void Slit(Tilstand& m);                     // hver husstand bruker opp én av hver ting
void Mist(Tilstand& m, int hus);            // huset er borte, og tingene med det
int Marked(Tilstand& m, std::vector<Bod> boder, int dag); // antall bytter. Listen ligger i m.sist
long long Avvik(const Tilstand& m, Kram t); // 0 når regnskapet stemmer

void Skriv(std::ostream& o, const Tilstand& m);
bool Les(std::istream& i, Tilstand& m);
}
