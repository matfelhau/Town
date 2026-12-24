#pragma once
// Små uoverensstemmelser som ikke handler om mat: søsken som krangler om et hus de har arvet, og den som føler seg lurt på markedet. De fleste ordner opp selv.
// Blir de to fiender, tar feiden over, se Feide.h. Kjenner ikke Bygd.
#include "Person.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::tvist
{
enum class Slag : int { Arv, Handel, Antall }; // nye legges til sist
struct Tvist
{
	Slag slag = Slag::Arv; int fra = -1, mot = -1, hva = 0, dag = 0, runder = 0; // fra er den som føler seg urettferdig behandlet. hva er huset, eller tingen det ble handlet med (marked::Kram). runder er hvor mange ganger det har blusset opp
	bool operator==(const Tvist&) const = default;
};
using Tilstand = std::vector<Tvist>;            // de som er åpne
struct En { int id = -1; std::string navn; person::Person* hvem = nullptr; bool bor = false; std::vector<int> naer; }; // en voksen i bygda. bor er om hen bor i huset det gjelder, og naer er dem hen var sammen med det siste døgnet
struct Bytte { int a = -1, b = -1, gir = 0, faar = 0; }; // a ga den ene tingen og fikk den andre
struct Hendelse { enum Slag : int { Arv, Lurt, Ordnet } slag; Tvist t; std::string fra, mot; };

int Overflod(int matdager);                     // prosent. Når det så vidt er mat, har folk annet å tenke på
// Kalles når noen dør og flere voksne arver det samme huset, og etter en markedsdag. Høyst én ny tvist hver gang
std::vector<Hendelse> Arvet(Tilstand& t, std::vector<En>& arvinger, int hus, int dag, int overflod, uint32_t slump);
std::vector<Hendelse> Handlet(Tilstand& t, std::vector<En>& folk, const std::vector<Bytte>& bytter, int dag, int overflod, uint32_t slump);
std::vector<Hendelse> Morgen(Tilstand& t, std::vector<En>& folk, int dag, uint32_t slump);
void Borte(Tilstand& t, int id);                // den som dør eller drar
std::string Tekst(const Hendelse& h);           // engelsk

void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
