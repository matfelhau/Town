#pragma once
// Uvennskap som i sjeldne tilfeller ender i mord, og det som skjer etterpå: spor, mistanke og et oppgjør folkene avgjør selv. Kjenner ikke bygda.
// Etterforskningen har mange veier: spor i snøen, et vitne som tier, et redskap, en venn som lyver, en som rømmer, og gamle saker som løses mange år etterpå. Bygda kan også ta feil.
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
constexpr int MISNOYD = 50, SKYLD = 14;         // er humøret lavere enn dette, går det hver dag ut over den uvennen man er nær: halvparten av det som mangler, og høyst SKYLD
constexpr int SULTEN = 20, FRYSER = 35;         // det samme for den som sulter og den som fryser. Derfor blir det mer vondt blod i harde tider
constexpr int SLAASS = 8, SLAASS_HAT = 16, BLAMERKER = 10, SLAASS_SINNE = 10; // prosent om dagen for at to som er nær hverandre, ryker sammen når den ene bærer nag eller hater, det helsen taper, og det forholdet taper for den som ble angrepet
constexpr int FARE_VENT = 2;                    // dager med det siste varselet før noe kan skje
constexpr int FARE_SJANSE = 75, DODELIG = 65;   // prosent per dag for at det sier stopp hvis de er nær hverandre, og for at det går helt galt
// PRESSET på en som bærer på hat: 0 til 100. Jo høyere, jo mindre skal til før det blir farlig, og jo mer skal til for å roe seg igjen. Uten press er alt som før
constexpr int PRESS_SULT = 40, PRESS_FRYS = 25, PRESS_SINNE = 25, PRESS_SORG = 10, PRESS_KNAPP = 30, PRESS_FARLIG = 45, PRESS_HUMOR = 3, PRESS_SITTER = 2, PRESS_MEST = 10; // de tre siste: så mye press skal til for å telle som ett dårligere humør, og for at faren sitter i ett poeng lenger, men høyst så mange. Ellers kunne ikke venner roe noen
constexpr int KNAPP_DAGER = 10, KNAPP_KRANGEL = 10, KNAPP_VONDT = 25; // under så mange dager med mat blir folk urolige. Prosent om dagen for å ryke sammen om maten når lageret er tomt, og det det koster
// NOEN FÅ ER FØDT FARLIGE. De trenger ingen god grunn, men varsles som alle andre, og folk merker det på dem lenge før
constexpr int FARLIGE = 35;                     // av tusen
constexpr int NYKK = 6, NYKK_VONDT = 85, URO = 3; // prosent om dagen for at en slik person henger seg opp i en som er i nærheten, det det gjør med forholdet, og prosent om dagen for at noen merker noe
constexpr int MEGLERE = 2, GRIPER_INN = 50;      // så mange venner prøver å snakke med den sinte om dagen, og prosent for at en som er glad i offeret og er i nærheten, stopper et angrep. Ikke flere i en stor bygd
constexpr int LITEN_BY = 20, SPREDT = 2, LANGT_FRA = 40; // i en by med så få voksne ser alle hverandre. For hver voksen over det når en venn hen ikke har vært sammen med det siste døgnet, så mange prosent dårligere inn, ned til LANGT_FRA. La folk arbeide og bo nær vennene sine
constexpr int FRED = person::AAR;               // minst så mange dager mellom to mord i bygda
constexpr int MINST_VOKSNE = tall::MINST_FOLK + 4; // offeret kan dø og den skyldige sendes bort, og bygda klarer seg likevel. De aller første folkene trenger hverandre for mye
constexpr int SETT = 20, SPOR = 20, BEVIS = 100, UTEN_BEVIS = 80; // prosent for at noen så det, og for et spor hver dag. En uskyldig kan aldri mistenkes mer enn UTEN_BEVIS
constexpr int MISTENKT = 50;                    // da snakker folk om det
constexpr int SAK_DAGER = person::AAR;          // så lenge leter de etter sannheten
constexpr int SONING = person::AAR / 2;         // dager med ekstra arbeid for fellesskapet
constexpr int SNOSPOR = 2, SNOSJANSE = 60;      // dager fotspor i snøen varer hvis det ikke snør igjen, og prosent om dagen for å finne dem
constexpr int VITNE = 30, SNAKKER = 6, SNAKKER_GLAD = 8; // prosent for at noen så det og tier, for at vitnet snakker en dag, og tillegget når vitnet var glad i den døde
constexpr int REDSKAP = 35, REDSKAP_FEIL = 30;  // prosent for at et redskap mangler eller er vasket for godt, og for at det var en annens
constexpr int LYVER = 60, SPREKKER = 7;         // prosent for at en som er glad i den skyldige, gir ham et alibi, og for at løgnen sprekker en dag
constexpr int FEIL_VENT = person::AAR / 3, FEIL_SJANSE = 12; // dager før bygda kan bli sikker på feil person, og prosent om dagen når noen uskyldig er mest mistenkt
constexpr int ROMMER = 60, ROMMER_SJANSE = 5;   // så mistenkt må den skyldige være for å stikke av, og prosent om dagen. Mer for den modige
constexpr int FUNNET_SENT = 4;                  // så mange dager kan det gå før noen finner en som ble drept alene i skogen
constexpr int GAMMELT_SPOR = 5, GAMMELT_FEIL = 15; // prosent i året for at en uløst sak får svar, og for at en uskyldig blir renvasket
constexpr int UTRYGG = person::AAR / 3;         // dager folk låser dørene og er redde etterpå
constexpr int SAAR = 30;                        // helsen til en som overlevde et angrep, er høyst dette

// En innbygger denne morgenen
struct En
{
	int id = 0; std::string navn; Person* hvem = nullptr; int humor = 50;
	bool voksen = true, sulten = false, mett = false; // sulten: har et varsel om sult. mett: har spist godt i det siste
	int partner = -1; std::vector<int> familie;  // foreldre, søsken og voksne barn
	std::vector<int> aldri;                      // de hen aldri kunne blitt sammen med, og derfor ikke blir sjalu på. Bare NyttPar bruker den
	std::vector<int> naer;                       // de som arbeidet ved siden av eller sov under samme tak det siste døgnet
	bool fryser = false;                         // har et varsel om kulde
	bool farlig = false;                         // se Farlig
	bool ute = false;                            // var langt fra folk. Da tar det tid før noen finner en
};

enum class Dom : int { Tilgitt, Soner, Forvist, Antall };
struct Stemme { int id = 0; Dom dom = Dom::Soner; std::string grunn; };

struct Hendelse
{
	enum Slag : int { Nag, Hat, Fare, Rolig, Megling /* a snakket med b */, Angrep /* a angrep b, som overlevde. c grep inn, eller -1 */, Mord /* b er død. a er -1 når ingen vet hvem */, Vitne, Funn, Mistanke, Tilstod, Avslort, Dommen, Uoppklart, Renvasket, Savnet /* b kom ikke hjem */, Funnet /* og ble drept */, Snospor, Snakker /* a så det, og har tiet */, Redskap /* a eier det */, Lognen /* a løy for c */, Overbevist /* bygda er sikker på a, og kan ta feil */, Romte, Gammelt /* svaret kom mange år etter */, Angrer /* a var uskyldig, og ble dømt */, Slagsmaal /* a gikk løs på b, og begge fikk blåmerker */, Uro /* folk merker noe ved a. c er hva de så */, Antall } slag = Nag;
	int a = -1, b = -1, c = -1; person::Aarsak aarsak = person::Aarsak::Ingen; Dom dom = Dom::Soner;
	std::string aNavn, bNavn;                    // når de kan være borte fra bygda. Tekst bruker dem hvis den ikke får navn
};

// Det bygda må lagre
struct Feiden { int fra = 0, mot = 0; Trussel trinn = Trussel::Ingen; int dager = 0, varslet[4] = {}; bool operator==(const Feiden&) const = default; }; // dager på rad i trinnet, og dagen hvert varsel sist kom
struct Sak
{
	int offer = -1, skyldig = -1, dag = 0; std::string navn, skyldigNavn; person::Aarsak aarsak = person::Aarsak::Ingen; // dag er da det ble oppdaget
	bool sinne = false;                          // en krangel som gikk for langt, ikke planlagt
	bool skjult = false, snoBorte = false;       // ingen har funnet den døde, og sporene i snøen er borte
	int vitne = -1, redskap = -1, logner = -1;   // den som så det og tier, eieren av redskapet, og den som lyver for den skyldige
	int domt = -1; std::string domtNavn;         // en uskyldig bygda er sikker på
	std::vector<int> alibi, dommere;             // de som var sammen med noen den natten, og de som ikke tilga en uskyldig
	bool avslort = false, tilstod = false; int avslortDag = 0;
	std::map<int, int> mistanke; std::vector<int> sorg; // poeng mot hver mistenkt, og de som sto offeret nær
	bool operator==(const Sak&) const = default;
};
struct Straff { int id = 0; Dom dom = Dom::Soner; int dag = 0; bool operator==(const Straff&) const = default; };
struct Romling { int id = 0; std::string navn, offer; int dag = 0; bool operator==(const Romling&) const = default; };
struct Feider
{
	std::vector<Feiden> feider; std::vector<Sak> saker; std::vector<Straff> straffer; int sistMord = -FRED;
	std::vector<Sak> gamle;                      // uløst, eller med en uskyldig dømt. Barna forteller om dem
	std::vector<Romling> romt;                   // de som stakk av. Kan dukke opp i en annen by
	bool operator==(const Feider&) const = default;
};

struct Morgen
{
	std::vector<Hendelse> hendelser; std::vector<Stemme> stemmer; // stemmene hører til Dommen
	int dod = -1;                                // den som ble drept. Bygda gjør som for alle dødsfall, med Dodsfall::Drap
	bool savnet = false;                         // ingen vet at dod er død. Ta personen bort, men vent med person::Dode og graven til Funnet
	int forvist = -1;                            // den som må dra, eller som rømmer. Bygda gjør som når noen flytter
};
enum class Sno : int { Ingen, Ligger, Faller };
struct Natt { bool rolig = false; int vakter = 0; Sno sno = Sno::Ingen; std::vector<int> borte; int knapp = 0; }; // knapp er hvor lite mat det er igjen, se Knapphet. borte er de som er på reise og kommer hjem igjen: saker og feider om dem venter. rolig er sann når noen alt døde i natt, og da skjer det ikke noe mord. vakter er de som gikk vakt
int Knapphet(int matdager);                      // 0 når det er mat til KNAPP_DAGER eller mer, og 100 når lageret er tomt
bool Farlig(uint32_t dal, int id);               // født farlig. Følger personen hele livet, og er ulikt fra dal til dal. Vis det aldri til spilleren
int Press(const En& e, int dag, int knapp);      // 0 til 100
// Én gang hver morgen, etter person::NyDag og livslop::NyMorgen
Morgen NyMorgen(Feider& f, std::vector<En>& alle, int dag, const Natt& natt, uint32_t slump);
void NyttPar(std::vector<En>& alle, int a, int b, int dag, uint32_t slump); // en som var glad i den ene, kan bli sjalu på den andre
bool Soner(const Feider& f, int id, int dag);
std::vector<int> Mistenkte(const Feider& f);     // de folk snakker om nå, den mest mistenkte først. Røper ikke den skyldige
bool Utrygg(const Feider& f, int dag);           // folk låser dørene, og går sammen om kvelden
bool Tynget(const Feider& f, int id, int dag);   // sover dårlig, spiser lite og unngår folk. Gjelder den skyldige, men også dem som sørger, så det røper ingen
std::vector<person::Grunn> Humor(const Feider& f, int id, int dag); // legges til person::Grunner
std::vector<std::string> Historier(const Feider& f, int dag); // det barna forteller om de uløste sakene

void Skriv(std::ostream& o, const Feider& f); bool Les(std::istream& i, Feider& f);

// Tekst spilleren ser. a, b og c er navnene til dem i hendelsen
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b, const std::string& c = "");
const char* Domnavn(Dom d);
}
