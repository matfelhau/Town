#pragma once
// Uvennskap som i sjeldne tilfeller ender i mord, og det som skjer etterpå: spor, mistanke og et oppgjør folkene avgjør selv. Kjenner ikke bygda.
// Et mord har alltid en forhistorie spilleren har fått tre varsler om, med dager imellom. Bare voksne er med på noe av dette, også som mistenkte og i oppgjøret.
#include "Person.h"

namespace gard::feide
{
using person::Person; using person::Trussel;

// HVOR OFTE MORD SKJER: skru bare på dette. 100 gir omtrent ett på fem til åtte år i en bygd med dårlige kår. 50 gir omtrent en firedel færre, og 200 dobler i gode år. Varslene er de samme uansett
constexpr int HYPPIGHET = 100;

constexpr int HETE = 5;                         // så mye vondt gjør det hver dag å være nær en uvenn når årsaken er sjalusi, sult eller svik, eller feiden er gammel
constexpr int GAMMEL_FEIDE = person::AAR / 2;   // dager på rad som fiender før også en krangel kan ende ille
constexpr int NID = 10;                         // det en som sulter, legger hver dag på en som er mett, og som han alt er på kant med
constexpr int FARE_VENT = 2;                    // dager med det siste varselet før noe kan skje
constexpr int FARE_SJANSE = 50, DODELIG = 65;   // prosent per dag for at det sier stopp hvis de er nær hverandre, og for at det går helt galt
constexpr int FRED = person::AAR;               // minst så mange dager mellom to mord i bygda
constexpr int MINST_VOKSNE = tall::MINST_FOLK + 2; // offeret kan dø og den skyldige sendes bort, og bygda lever fortsatt
constexpr int SETT = 20, SPOR = 20, BEVIS = 100, UTEN_BEVIS = 80; // prosent for at noen så det, og for et spor hver dag. En uskyldig kan aldri mistenkes mer enn UTEN_BEVIS
constexpr int MISTENKT = 50;                    // da snakker folk om det
constexpr int SAK_DAGER = person::AAR;          // så lenge leter de etter sannheten
constexpr int SONING = person::AAR / 2;         // dager med ekstra arbeid for fellesskapet
constexpr int SAAR = 30;                        // helsen til en som overlevde et angrep, er høyst dette

// En innbygger denne morgenen
struct En
{
	int id = 0; std::string navn; Person* hvem = nullptr; int humor = 50;
	bool voksen = true, sulten = false, mett = false; // sulten: har et varsel om sult. mett: har spist godt i det siste
	int partner = -1; std::vector<int> familie;  // foreldre, søsken og voksne barn
	std::vector<int> naer;                       // de som arbeidet ved siden av eller sov under samme tak det siste døgnet
};

enum class Dom : int { Tilgitt, Soner, Forvist, Antall };
struct Stemme { int id = 0; Dom dom = Dom::Soner; std::string grunn; };

struct Hendelse
{
	enum Slag : int { Nag, Hat, Fare, Rolig, Megling /* a snakket med b */, Angrep /* a angrep b, som overlevde. c grep inn, eller -1 */, Mord /* b er død. a er -1 når ingen vet hvem */, Vitne, Funn, Mistanke, Tilstod, Avslort, Dommen, Uoppklart, Renvasket, Antall } slag = Nag;
	int a = -1, b = -1, c = -1; person::Aarsak aarsak = person::Aarsak::Ingen; Dom dom = Dom::Soner;
};

// Det bygda må lagre
struct Feiden { int fra = 0, mot = 0; Trussel trinn = Trussel::Ingen; int dager = 0, varslet[4] = {}; bool operator==(const Feiden&) const = default; }; // dager på rad i trinnet, og dagen hvert varsel sist kom
struct Sak
{
	int offer = -1, skyldig = -1, dag = 0; std::string navn; person::Aarsak aarsak = person::Aarsak::Ingen;
	bool avslort = false, tilstod = false; int avslortDag = 0;
	std::map<int, int> mistanke; std::vector<int> sorg; // poeng mot hver mistenkt, og de som sto offeret nær
	bool operator==(const Sak&) const = default;
};
struct Straff { int id = 0; Dom dom = Dom::Soner; int dag = 0; bool operator==(const Straff&) const = default; };
struct Feider
{
	std::vector<Feiden> feider; std::vector<Sak> saker; std::vector<Straff> straffer; int sistMord = -FRED;
	bool operator==(const Feider&) const = default;
};

struct Morgen
{
	std::vector<Hendelse> hendelser; std::vector<Stemme> stemmer; // stemmene hører til Dommen
	int dod = -1;                                // den som ble drept. Bygda gjør som for alle dødsfall, med Dodsfall::Drap
	int forvist = -1;                            // den som må dra. Bygda gjør som når noen flytter
};
// Én gang hver morgen, etter person::NyDag og livslop::NyMorgen. rolig er sann når noen alt døde i natt, og da skjer det ikke noe mord. vakter er de som gikk vakt
Morgen NyMorgen(Feider& f, std::vector<En>& alle, int dag, bool rolig, int vakter, uint32_t slump);
void NyttPar(std::vector<En>& alle, int a, int b, int dag, uint32_t slump); // en som var glad i den ene, kan bli sjalu på den andre
bool Soner(const Feider& f, int id, int dag);
std::vector<int> Mistenkte(const Feider& f);     // de folk snakker om nå, den mest mistenkte først. Røper ikke den skyldige

void Skriv(std::ostream& o, const Feider& f); bool Les(std::istream& i, Feider& f);

// Tekst spilleren ser. a, b og c er navnene til dem i hendelsen
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b, const std::string& c = "");
const char* Domnavn(Dom d);
}
