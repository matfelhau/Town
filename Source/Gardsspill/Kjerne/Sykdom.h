#pragma once
// Feberen som kommer noen høster: hvem som blir smittet, hvordan den går, og hva hvile, lege og urter gjør. Kjenner ikke bygda: tar inn enkle verdier og et tall fra Slump.
// Alt avgjøres om morgenen, så hvert trinn varer minst ett døgn. Den som hviler varmt og mett med lege og urt, blir alltid bedre. En ny Syk{} er frisk.
#include "Person.h"

namespace gard::sykdom
{
constexpr int VERRE = 45, KRITISK = 75, FULL = 100; // tyngden der trinnene begynner, og den noen kan dø av
constexpr int UTBRUDD = 20;                     // prosent sjanse hver høstmorgen når ingen er syke. Omtrent annenhver høst
constexpr int FRED = person::AAR;               // så mange dager går før den første feberen kan komme
constexpr int IMMUN = person::AAR;              // dager etter at man ble frisk
constexpr int PASIENTER = 4;                    // så mange rekker én lege om dagen

enum class Trinn : int { Frisk, Feber, Verre, Kritisk };
enum class Valg : int { Hjemme, Arbeid, Antall }; // spillerens valg for de syke i bygda
struct Syk
{
	int tyngde = 0, dager = 0;                   // 0 er frisk. dager er morgener siden man ble syk
	int full = 0;                                // morgener på rad med full tyngde
	int immun = 0;                               // til og med denne dagen
	bool ligger = false;                         // har vært kritisk, og holder sengen til feberen er helt over
	bool operator==(const Syk&) const = default;
};
Trinn Trinnet(const Syk& s);
bool Arbeider(const Syk& s, Valg v);             // den som er eller har vært kritisk, ligger uansett til feberen er over
int Fart(const Syk& s);                          // prosent for en syk som arbeider

// Det siste døgnet for én person. hus og plass er -1 når man ikke har noen
struct Dogn
{
	bool barn = false; int alder = 0, hus = -1, plass = -1; // der man sov, og der man arbeidet. Den som lå hjemme, har plass -1
	std::vector<int> naer;                       // id-ene til dem man ellers var lenge ved siden av. Brukes når arbeidet ikke har noe felles sted
	bool kald = false, sulten = false;
	bool lege = false, urt = false;              // lå i legehytta og ble stelt, og fikk en urt. Bygda har alt tatt urten ut av lageret og ført den som brukt
	int fare = 100;                              // prosent av vanlig smitte, for eksempel rasjon::Smitte og renslighet ganget sammen
};
struct En { int id = 0; Syk* syk = nullptr; person::Person* hvem = nullptr; Dogn dogn; };
struct Bygda { int dag = 1; bool host = false, vinter = false; int lege = -1; bool dodAlt = false; }; // id-en til legen som arbeidet, og om livslop alt har mistet noen i natt

struct Nytt { int id = 0; Trinn trinn = Trinn::Feber; bool bedre = false; int fra = -1; }; // fra er den som smittet, -1 når ingen gjorde det
struct Morgen { std::vector<Nytt> nytt; bool utbrudd = false; int dod = -1; };
// Kalles én gang hver morgen, etter person::NyHelse og livslop::NyMorgen. Høyst én dør, og aldri når det bare er tall::MINST_FOLK voksne igjen
Morgen NyMorgen(std::vector<En>& alle, const Bygda& b, uint32_t slump);
bool Stikk(Syk& s, int dag);                      // feber av mygg. false når hen alt er syk eller immun
bool Svak(const Dogn& d, const person::Person& p); // trenger lege eller urt for å bli bedre
int Endring(const Syk& s, const Dogn& d, const person::Person& p); // hvor mye tyngden endres til i morgen. Under 0 er bedre
int Smittefare(const En& e, const std::vector<En>& alle, const Bygda& b); // prosent sjanse for å bli smittet i natt
std::vector<int> Pasienter(const std::vector<En>& alle, int leger); // hvem legen tar imot og gir urt først

person::Grunn Humor(const Syk& s, const std::string& sykINaerheten); // navnet på en syk i familien, eller tomt. Legges til person::Grunner når poeng ikke er 0
void Skriv(std::ostream& o, const Syk& s); bool Les(std::istream& i, Syk& s);

// Tekst spilleren ser
const char* Navn(Trinn t); const char* Navn(Valg v); const char* Hjelp(Valg v);
std::string Tekst(const std::string& navn, const Nytt& n, const std::string& fra = "");
std::string Raad(const Syk& s, const Dogn& d, const person::Person& p); // hva som hjelper nå
}
