#pragma once
// Hvem folk er: trekk, ferdigheter, humør, helse, forhold, sorg og livshistorie. Ingen skades eller dør her, modulen gir bare grunnlaget. Kjenner ikke bygda: tar inn enkle verdier, og et tall fra Slump der noe er tilfeldig.
// Samme verdier og samme tall gir alltid samme svar. Alt i Person må lagres; bruk Skriv og Les.
#include "Tall.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace gard::person
{
// Arbeid man kan bli god i. De ti første har samme tall som Jobb i Bygd.h. Nye legges alltid til sist, for tallene lagres
enum class Fag : int { Ingen, Hogg, Gruve, Fiske, Dyrk, Bygg, Baer, Sank, Skogvokt, Utforsk, Smi, Kokk, Jakt, Vakt, Gjet, Antall };
constexpr int FAG = int(Fag::Antall), FAG_START = 7, FAG_NAA = 10; // de som er mindre enn FAG_NAA, finnes i spillet i dag. De under FAG_START trenger ingen hytte og ikke nytt land, så de første folkene kan slike

// Hvert trekk er en side av en motsetning: +1, -1, eller 0 når det ikke er noe å merke
enum class Akse : int { Flid, Mot, Selskap, Ute, Laere, Kropp, Antall };
constexpr int AKSER = int(Akse::Antall), TREKK_MIN = 2, TREKK_MAKS = 3;
// Et særtrekk er en vane i tillegg til trekkene. Høyst ett per person. Nye legges alltid til sist
enum class Saer : int { Ingen, Morkredd, Ryddig, Rotete, StilleHelt, Gavmild, Sein, Antall };

// ------------------------------------------------ tallene
constexpr int AAR = 4 * tall::AARSDAGER;        // dager
constexpr int MESTER = 9000, TAK = 10000;       // ferdighet går fra 0 til TAK. 100 poeng er én prosent fart
constexpr int OVE_TIKK = 40;                    // Ov kalles én gang for hver så mange tikk med arbeid
constexpr int OVELSE = 100 * 1400 / NATT > 0 ? 100 * 1400 / NATT : 1; // poeng for den første øvelsen, mindre jo flinkere man er. Følger lengden på dagen
constexpr int HVILE = AAR / 2;                  // dager uten øvelse før noe glemmes. Lengre enn vinteren, så ingen glemmer jorda
constexpr int GLEMMER = 100, HUSKER = 70;       // poeng om dagen, og prosent av det beste man har vært som aldri glemmes
constexpr int LIKER_FART = 5;                   // prosent mer eller mindre fart i arbeid man liker eller misliker
constexpr int HUMOR_FART = 8;                   // prosent fart mellom vanlig humør og det beste eller verste
constexpr int FART_MIN = -25, FART_MAKS = 30;   // så mye kan alt utenom ferdigheten endre farten, i prosent
constexpr int BAERER_STERK = 8;                 // en sterk bærer minst så mye
constexpr int VENN = 40, NAER = 75;             // forhold går fra -100 til 100. Uvenn og fiende er det samme med minus foran
constexpr int SLINGRING = 15;                   // så mye må tallet tilbake før forholdet skifter igjen
constexpr int KRANGEL = 15, KRANGEL_BUNN = -80; // det en krangel koster, og så langt ned krangler alene kan føre. Fare krever at noe mer har hendt, eller at de går oppå hverandre lenge. Se Feide.h
constexpr int GJOR_OPP = 60, KAN_GJORE_OPP = -60; // prosent sjanse når begge er klare, og så dårlig kan kjemien være
constexpr int NAG_HVILE = 3;                    // dager uten noe nytt vondt før uvennskap begynner å gå over, ett poeng om dagen
constexpr int HAT_DAGER = 3, FARE_DAGER = 6, FARE_TALL = -81, FARE_HUMOR = 60, FARE_GAMMEL = 30; // dager på rad som fiende. Et gammelt hat er farlig også i bedre humør, opptil så mye. Se Trusselen
constexpr int SORG = AAR / 2;                   // dager til man er over at noen er borte
constexpr int FRISK = 70, SVAK = 40, KRITISK = 15; // helse går fra 0 til 100
constexpr int SKROPELIG = 3 * AAR, SKROPELIG_ULIKT = 3 * AAR; // dager fra man er gammel til man er skrøpelig, og hvor mye det kan variere
constexpr int TIME = DOGN / 24;                 // tikk
constexpr int RYTME_FART = 5, VAAKEN_FART = 12; // prosent for morgenfugl og nattugle tidlig og sent på dagen, og for den som er våken til feil tid om natten
constexpr int TALENT_FART = 8, TALENT_VISES = 1000; // prosent, og hvor mye man må ha øvd før noen oppdager det
constexpr int TAKK_DAGER = AAR / 3;             // så lenge holder den stille helten ut uten at noen takker
constexpr int SULTET_BARN = 2, SPARER = 10;     // dager uten mat som barn som gjør noen sparsommelig for livet, og prosent mindre mat
constexpr int MOTLOS = AAR;                     // dager en som mistet motet, bærer på det
constexpr int MINNER = 20;                      // linjer i livshistorien

struct Minne
{
	enum Slag : int { Kom, Fodt, Voksen, Venn, Uvenn, Fiende, Forsont, Par, Barn, Mistet /* dro */, Dode /* en annen */, Vinter, HardVinter, Mester, Dod /* personen selv */, Drepte, Meglet, Dom, Talent, Vendte, Skam /* drepte noen forsvarsløse i krig */, Sverget, Hevnet, Angret /* dømte feil person */, Antall } slag = Kom;
	int dag = 0, tall = -1; std::string navn;    // tall er faget for Mester og Talent, 1 eller -1 for Vendte, Aarsak for Uvenn og Fiende, Dodsfall for Dode og Dod, og feide::Dom for Dom. navn er den andre, som kan være borte siden
	bool operator==(const Minne&) const = default;
};
enum class Dodsfall : int { Alder, Sult, Kulde, Sykdom, Angrep, Drap, Torst, Bitt, Ulver, Antall }; // nye legges alltid til sist, for tallet lagres
constexpr int FORSTE_DODSFALL = 6; // så mange var det da delen LIV i lagringen ble laget. Tallene for resten står i delen DODE

// Det en person føler for en annen. Den andre har sitt eget tall, for sjalusi går bare én vei
enum class Forhold : int { Fiende = -2, Uvenn, Bekjent, Venn, NaerVenn };
enum class Aarsak : int { Ingen, Ulike /* passer ikke sammen */, Krangel, Sjalusi, Mat /* sult */, Svik, Hjelp, Arbeid /* jobbet sammen */, Krig /* det den andre gjorde i krig */, Arv, Handel /* lurt på markedet */, Mork /* ingen grunn noen kan se, se feide::Farlig */, Antall };
struct Bekjent
{
	int tall = 0; Forhold nivaa = Forhold::Bekjent; std::string navn;
	Aarsak aarsak = Aarsak::Ingen; int vekt = 0; // det som har betydd mest i den retningen tallet peker
	int sist = 0;                                // dagen det sist skjedde noe vondt
	int hat = 0;                                 // dager på rad som fiende. Går dobbelt så fort ned
	bool venn = false;                           // vennskapet står alt i livshistorien
	bool operator==(const Bekjent&) const = default;
};

struct Person
{
	int trekk[AKSER] = {};
	int liker[2] = {}, misliker = 0;             // Fag, 0 er ingen
	int ferdighet[FAG] = {}, topp[FAG] = {}, hvile[FAG] = {}; // nå, det beste man har vært, og dager siden sist
	Saer saertrekk = Saer::Ingen; int rytme = 1; // 1 er morgenfugl og -1 nattugle. Alle er en av delene
	int talent = 0; bool talentKjent = false;    // Fag, 0 er ingen. Vis det aldri før talentKjent er sann
	int takk = 0; bool overset = false;          // dagen noen sist viste at de satte pris på en, og om det er for lenge siden
	int sultetBarn = 0; bool deler = false;      // dager uten mat som barn, og om man har lært å dele av en venn
	int motlosFra = 0;                           // dagen man mistet motet, 0 er aldri
	uint32_t saer = 0;                           // skiller to med samme trekk når de blir kjent
	int helse = 100;
	std::map<int, Bekjent> kjente;               // etter id. Blir værende selv om bygda nullstiller kjent
	int tap = 0, tapDag = 0; std::string tapNavn; bool tapDod = false; // hvor tungt savnet er, og fra hvilken dag
	int vintre = 0;                              // vintre man har vært gjennom her
	std::vector<Minne> historie;                 // eldste først
	bool operator==(const Person&) const = default;
};

// ------------------------------------------------ hvem noen er
Person FraFigur(const std::string& figur, const std::string& navn); // de 24 har faste trekk og litt øvelse. Barn og ukjente får trekk ut fra navnet
Person NyttBarn(const Person& a, const Person& b, const std::string& navn, uint32_t slump); // ett eller to trekk fra foreldrene og ett eget
int FraEvne(int evne);                           // evne i Bygd var prosent fart fra 80 til 200
void SettEvner(Person& p, const std::vector<int>& evne); // gamle lagringer: ferdighetene blir som de var

// ------------------------------------------------ arbeid
struct Sted { int folk = 1, venner = 0, uvenner = 0; bool langtUnna = false; int klokke = 50; bool ute = true; }; // andre som arbeider like ved, om det er langt hjem, og hvor langt dagen er kommet: 0 ved soloppgang, 100 ved solnedgang, mer om natten
int Fart(const Person& p, Fag f, const Sted& s, int humor); // prosent, der 100 er en vanlig nybegynner. Sult, kulde og Kraft regner bygda med etterpå
int Egnet(const Person& p, Fag f);               // farten et vanlig sted i vanlig humør. Til å finne den beste til en jobb. Et talent ingen har oppdaget, er ikke med
int Gangfart(const Person& p, Fag f);            // prosent. Gjelder alle, og bæreren blir raskere med øvelse
int Baerer(const Person& p, int plass);          // plass er det bygda alt har gitt personen
int Matlyst(const Person& p);                    // prosent av vanlig sult
int Rekkevidde(const Person& p);                 // prosent av hvor langt en utforsker ellers går
int Pratelyst(const Person& p);                  // prosent av hvor ofte man ellers går bort til noen i fritiden

int Laerefart(const Person& p, Fag f);           // prosent
enum class Nytt : int { Ingen, Talent, Mester };
Nytt Ov(Person& p, Fag f, int dag);              // én øvelse, og om det førte til at et talent ble oppdaget, eller at noen ble mester for første gang
struct Tid { int start, slutt; };                // tikk etter soloppgang
Tid Arbeidstid(const Person& p);                 // den som alltid kommer for sent, blir igjen like lenge
bool Tor(const Person& p, const Sted& s);        // false når det er for mørkt ute uten en venn like ved
bool Sovner(const Person& p, const Sted& s, uint32_t slump); // spørres én gang i løpet av en nattevakt
bool PaaPlass(const Person& p, uint32_t slump);  // false når varene blir sluppet ved døra til lageret, så noen må bære dem inn
bool DelerMat(const Person& p, int mett, Forhold til, int mettAndre); // om noen gir bort måltidet sitt til en som sulter. Den som selv er svak av sult, spiser
void Delte(Person& giver, int idG, const std::string& navnG, Person& faar, int idF, const std::string& navnF, int dag);
bool SaaDeling(Person& venn, int idGiver);       // en som så det. true når vennen begynner å dele selv
void Takk(Person& p, int dag);                   // noen satte pris på det personen gjør. Prat med en venn gjør det av seg selv
bool StorHendelse(Person& p, int dag, uint32_t slump); // etter et dødsfall i nær krets, en hard vinter eller en redning. Den bedagelige kan forandre seg, én gang i livet
void NyDag(Person& p, int dag);                  // hver morgen: det som ikke brukes, glemmes litt etter litt, og uvennskap går sakte over

// ------------------------------------------------ humør
struct Tilstand
{
	int mett = tall::METT; bool kald = false, vinter = false;
	bool seng = false, eget = false;             // sover inne, og i et hus som er familiens
	bool partner = false; int barn = 0;          // som bor her nå
	Fag fag = Fag::Ingen; int dag = 1;
	int kolleger = 1, pratsomme = 0;             // andre som arbeider like ved, og hvor mange av dem som er pratsomme
};
struct Grunn { int poeng; std::string tekst; };
std::vector<Grunn> Grunner(const Person& p, const Tilstand& t); // de som veier mest, først
int Humor(const std::vector<Grunn>& g);          // 0 til 100, og 50 er vanlig
int Taalmod(int humor);                          // prosent av grensene for å dra. Aldri under 100, så varselet alltid kommer i tide

// ------------------------------------------------ alder og helse
enum class Livsfase : int { Barn, Voksen, Gammel, Skropelig };
int Skropelig(const Person& p);                  // alderen i dager da kroppen begynner å svikte. Ulik for hver, og alltid flere år etter at man ble gammel
Livsfase Fase(const Person& p, int alder);
void NyHelse(Person& p, const Tilstand& t, int alder); // hver morgen, med det verste fra det siste døgnet. Faller aldri så mye at et trinn hoppes over
int Kraft(const Person& p, int alder);           // prosent av farten. Aldri under 50

// ------------------------------------------------ forhold. Barn og foreldre er familie uansett, så ikke kall Prat for dem
int Kjemi(const Person& a, const Person& b);     // hvor godt to passer sammen, samme svar begge veier
Forhold Til(const Person& p, int id);
int Venner(const Person& p); int Uvenner(const Person& p); // med nære venner og fiender
void FraKjent(Person& a, int idA, const std::string& navnA, Person& b, int idB, const std::string& navnB, int kjent); // gamle lagringer. Skriver ikke i livshistorien
// Noe hendte som endrer hva p føler for en annen. Bruk Sjalusi, Mat, Svik og Hjelp fra bygda. true når forholdet fikk et nytt nivå
bool Endre(Person& p, int id, const std::string& navn, int poeng, Aarsak a, int dag);
// Høyst én gang om dagen for to som prater. Forholdet nærmer seg det kjemien tilsier, men dårlig humør og gammelt nag kan gi krangel. true når de kranglet
bool Prat(Person& a, int idA, const std::string& navnA, int humorA, Person& b, int idB, const std::string& navnB, int humorB, int dag, uint32_t slump);
// To uvenner som ikke er for ulike, kan gjøre opp når det har vært rolig en stund. Fiender må først bli mindre sinte. Kall Forsones før Prat
bool KanForsones(const Person& p, int id, int dag); // om p er klar for det
bool Forsones(Person& a, int idA, const std::string& navnA, Person& b, int idB, const std::string& navnB, int dag, uint32_t slump);
bool KanForelske(const Person& a, int idA, const Person& b, int idB, int dag); // begge er glade i den andre, og ingen sørger. Slekt og alder sjekker Familie
// Hvor farlig et fiendskap er blitt. Trinnene kommer alltid i rekkefølge og med dager imellom, så spilleren kan gripe inn. Fare er bare et grunnlag, reglene for drap avgjør resten
enum class Trussel : int { Ingen, Nag, Hat, Fare };
Trussel Trusselen(const Person& p, int id, int humor);

// ------------------------------------------------ livshistorie
void Husk(Person& p, Minne::Slag slag, int dag, const std::string& navn = "", int tall = -1); // det minst viktige glemmes når listen er full
void Forkort(std::vector<Minne>& historie, int antall); // til så mange linjer, det viktigste blir igjen
void Vaar(Person& p, int dag, bool hard);        // etter en vinter. hard når noen i bygda frøs eller sultet
enum class Baand : int { Ingen, Familie, Barn, Partner };
void Dro(Person& p, int id, const std::string& navn, Baand b, int dag);             // en annen flyttet. Vennskap finner den selv
void Dode(Person& p, int id, const std::string& navn, Baand b, Dodsfall d, int dag); // en annen døde. Tyngre sorg enn når noen drar
bool Sorger(const Person& p, int dag);
void Avslutt(Person& p, Dodsfall d, int dag);    // siste linje i ens egen livshistorie, til graven

// ------------------------------------------------ tekst spilleren ser
const char* Trekknavn(Akse a, int side);         // "Hardworking"
const char* Trekkhjelp(Akse a, int side);        // hva trekket gjør
const char* Saernavn(Saer s); const char* Saerhjelp(Saer s); // "Tidy"
const char* Rytmenavn(int rytme); const char* Rytmehjelp(int rytme); // "Early bird"
const char* Fagnavn(Fag f);
const char* Nivaa(int ferdighet);                // "Beginner" til "Master"
const char* Humornavn(int humor);
const char* Helsenavn(int helse);
const char* Forholdnavn(Forhold f);              // "Rival"
const char* Aarsaktekst(Aarsak a);               // "after a quarrel"
const char* Trusseltekst(Trussel t);
std::string Tekst(const Minne& m);

void Skriv(std::ostream& o, const Person& p);
bool Les(std::istream& i, Person& p);            // false når noe er galt. Tåler at det er kommet flere fag siden
}
