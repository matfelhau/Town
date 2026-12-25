#pragma once
// Byer som betaler skatt til bygda etter en tapt krig: hvor mye de gir, og uroen som stiger når de har det vondt. Blir den for stor, slutter de å betale, og så gjør de opprør.
// Selve varene flyttes av Nabo, og hva de voksne her mener, står i Avgjorelse. Koblingen til bygda er Skatt.cpp. Bare bygdas egen bok lagres.
#include "Nabo.h"
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace gard::skatt
{
// Tallene som kan endres. Bestemt av Mathias: uroen fører til at de slutter å betale, og så til opprør. Tallene er ikke godkjent
constexpr int TRINN = 3, VANLIG = 1;             // lite, vanlig og mye
constexpr int DEL[TRINN] = {24, 12, 6};          // hver årstid gir de én av så mange av det de har på lager
constexpr int UROEN[TRINN] = {-8, 3, 14};        // så mye endres uroen hver årstid av det de må gi
constexpr int START = 20, FALNE = 5, FALNE_MEST = 30; // uroen rett etter krigen, for hver av dem som falt, og det meste det kan bli av det
constexpr int SULT = 10, SYKE = 5;               // stiger så mye hver årstid de sulter eller er syke
constexpr int LETTE = 15;                        // endres så mye med en gang de skal gi mindre, eller mer
constexpr int GAVE = 4, HJELP = 15;              // så mye må tilliten stige på én dag for at det var hjelp, og det meste uroen synker av det
constexpr int SINTE = 50, NEKTER = 75;           // sinte gir bare halvparten. Så sinte at de ikke gir noe. En årstid etter at de sluttet, gjør de opprør hvis uroen fortsatt er der
constexpr int FRI = 25;                          // tilliten stiger så mye når de slipper fri

struct Avtale
{
	int trinn = VANLIG, uro = START, siden = 0 /* dagen krigen endte */, falt = 0 /* hvor mange av dem */, tillit = 0 /* i går */, sluttet = 0 /* dagen de sluttet å betale */, hjulpet = 0 /* dagen de sist fikk hjelp */;
	int kjentUro = START, kjentDag = 0; bool kjentSult = false, kjentSyk = false; int sist[nabo::GODS] = {}; // slik det var sist noen herfra så dem, og det de ga sist
	bool operator==(const Avtale&) const = default;
};
struct Bok { std::map<int, Avtale> l; };         // én for hver by som betaler
Avtale Ny(int falt, int tillit, int dag);
int Del(const Avtale& a);                        // de gir én av så mange. 0 er ingenting
void Sett(Avtale& a, int trinn);
void Sesong(Avtale& a, bool sulter, bool syke);  // en årstid er gått
void Hjulpet(Avtale& a, int tillit, int dag);    // hver dag. Stiger tilliten brått, har de fått hjelp eller gaver
void Skriv(std::ostream& o, const Bok& b); bool Les(std::istream& i, Bok& b, int byer);

// Det skjermen skriver, på engelsk
enum class Nytt : int { Betaler /* den nye avtalen */, Mindre /* de voksne her vil ta mindre */, Slipper /* de voksne her vil la dem slippe */, Fri /* spilleren lot dem slippe */, Slutter, Igjen, Opproer, Antall };
std::string Tekst(Nytt n, const std::string& by);
}
