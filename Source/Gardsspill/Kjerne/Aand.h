#pragma once
// Byens ånd, altså spilleren: poengene bygda gir, og tegnene som sendes for dem. Prisen og vekten regnes i Innflytelse, og hva folk mener tegnet betyr, avgjøres et annet sted.
// Bygd har Bygd::aand, og sender et tegn med Bygd::SendTegn.
#include "Innflytelse.h"
#include <iosfwd>
#include <vector>

namespace gard { class Bygd; }

namespace gard::aand
{
enum class Tegn : int { Fugl, Drom, Baal, Antall }; // tallet lagres, så nye legges til sist. Styrken og prisen er tallet pluss 1
constexpr int NYLIG = 4;                        // så mange dager tilbake tegn gjør at folk bryr seg mindre om det neste
constexpr int SER_OPP = 35;                     // prosent av de våkne som tilfeldigvis ser fuglen. Minst én gjør det
constexpr int ILDLYS = 5;                       // ruter fra bålet der man ser hva som skjer i flammene
constexpr int FORNOYD = 60;                     // humøret der en voksen har det bra. Fra 60 sier personkortet «Happy». En by som går godt, får da rundt to poeng om dagen
constexpr int ALLE = -1;                        // drømmen går til hvem som helst som sover

struct Sendt { Tegn tegn = Tegn::Fugl; innflytelse::Sak sak = innflytelse::Sak::Krig; int dag = 0; bool operator==(const Sendt&) const = default; };
struct Aand
{
	innflytelse::Konto konto; std::vector<Sendt> sendt; // tegnene de siste dagene, eldste først
	int graver = -1;                            // så mange var gravlagt forrige morgen. -1 før den første
	bool operator==(const Aand&) const = default;
};

enum class Nei : int { Ingen, Poeng, Ugyldig, Angrep /* ingen ser etter tegn mens fienden er her */, Natt, IngenUte, IngenSover, IngenVedBaalet };
struct Svar { Nei nei = Nei::Ingen; int vekt = 0; std::vector<int> saa; }; // vekt har ingen retning. saa er id-ene til de voksne som så tegnet, og er aldri tom når det ble sendt

int Pris(Tegn t, innflytelse::Sak s);           // 0 for noe som ikke finnes
int Nylige(const Aand& a, int dag);             // tegn sendt de siste dagene
// De som kan få se tegnet akkurat nå. For fuglen er det alle som er våkne, og bare noen av dem ser opp. hvem er den som skal drømme, eller ALLE
std::vector<int> Mulige(const Bygd& g, Tegn t, int hvem = ALLE);
Nei Hindring(const Bygd& g, Tegn t, innflytelse::Sak s, int hvem = ALLE); // hvorfor tegnet ikke kan sendes nå
const char* Tekst(Nei n);                       // engelsk, tom når det går

void Skriv(std::ostream& o, const Aand& a);
bool Les(std::istream& i, Aand& a, int dag);    // dag er dagen i bygda
}
