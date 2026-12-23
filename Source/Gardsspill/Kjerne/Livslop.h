#pragma once
// Når folk dør av alder, sult og kulde, hvordan det varsles, og hvem som tar seg av dem som er igjen. Kjenner ikke bygda: tar inn enkle verdier og et tall fra Slump.
// Alt avgjøres om morgenen, så hvert trinn varer minst ett døgn. En ny Liv{} er trygg: en gammel bygd mister ingen med det samme den lastes.
#include "Familie.h"
#include "Person.h"

namespace gard::livslop
{
using person::Dodsfall;

constexpr int TOM_DAG = DOGN / 3;               // så mange tikk uten metthet, og ikke et eneste måltid, er en dag uten mat
constexpr int VARSLET = 1, KRITISK = 2;         // trinnene for sult og kulde. Etter KRITISK kommer døden, hvis ingen hjelper
constexpr int HELSE_VARSLET = 55, HELSE_KRITISK = 14; // helsen er aldri bedre enn dette i trinnene, så personkortet viser det samme som varselet
constexpr int BARN_EKSTRA = 1;                  // barn holder ut så mange dager lenger
constexpr int ALDER_FRED = person::AAR / 2;     // dager som skrøpelig før noen kan dø av alder
constexpr int ALDER_SNITT = person::AAR;        // omtrent så mange dager til lever de fleste etter det
constexpr int LITEN_BYGD = 4, NYE_VAAR = 2;     // er det færre voksne enn dette når våren kommer, kommer det høyst så mange nye uansett

// Det som må lagres for hver person
struct Liv
{
	int sult = 0, kulde = 0;                     // dårlige døgn på rad. Et godt døgn tar bort ett
	int skropelig = 0;                           // dager siden kroppen begynte å svikte
	bool operator==(const Liv&) const = default;
};

// Det siste døgnet for én person
struct Dogn { bool barn = false; int alder = 0, maaltider = 1, tom = 0, frost = 0; }; // måltider, tikk uten metthet, og tikk uten varme i natt
struct En { int id = 0; Liv* liv = nullptr; person::Person* hvem = nullptr; Dogn dogn; };

struct Varsel { int id = 0; Dodsfall av = Dodsfall::Sult; int trinn = 0; }; // trinn 0 betyr at faren er over
struct Morgen { std::vector<Varsel> varsler; int dod = -1; Dodsfall av = Dodsfall::Alder; }; // dod er id-en til den som døde i natt, eller -1

int Trinn(const Liv& l, Dodsfall av);            // 0, VARSLET eller KRITISK. For alder er det 0 eller VARSLET
// Kalles én gang hver morgen for hele bygda, etter person::NyHelse. Høyst én dør, og aldri når det bare er tall::MINST_FOLK voksne igjen
Morgen NyMorgen(std::vector<En>& alle, uint32_t slump);
int Forst(bool barn, const Liv& l);              // hvem som får mat og varme først når det er for lite: høyest tall

// Etter et dødsfall. doede er de som ligger i gravene, så slekten huskes
int Verge(const familie::Folkeliste& alle, const familie::Folkeliste& doede, const std::vector<int>& verger, int barn, int naa = -1); // den voksne som passer på barnet: helst familie, ellers den med færrest i verger fra før. naa beholdes så lenge det går. -1 når ingen voksne finnes
int NyeOmVaaren(int voksne);                     // hvor mange som kommer den første vårdagen, også uten senger og mat
const familie::Voksen* NyInnflytter(const familie::Folkeliste& alle, const familie::Folkeliste& doede, uint32_t slump); // helst ikke med navnet til en som er død

struct Grav
{
	familie::Person hvem; Dodsfall av = Dodsfall::Alder; int dag = 0, aar = 1, x = 0, y = 0;
	std::vector<person::Minne> historie;         // kalles person::Avslutt først, står dødsfallet sist
};
void Skriv(std::ostream& o, const Liv& l); bool Les(std::istream& i, Liv& l);
void Skriv(std::ostream& o, const Grav& g); bool Les(std::istream& i, Grav& g);

// Tekst spilleren ser
std::string Tekst(const std::string& navn, const Varsel& v); // hvem det gjelder, og hva som hjelper
std::string Tekst(const Grav& g);                // "Ada died of old age in year 5"
}
