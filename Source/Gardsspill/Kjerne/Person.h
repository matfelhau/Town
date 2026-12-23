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
// Arbeid man kan bli god i. De sju første har samme tall som Jobb i Bygd.h. Nye legges alltid til sist, for tallene lagres
enum class Fag : int { Ingen, Hogg, Gruve, Fiske, Dyrk, Bygg, Baer, Sank, Skogvokt, Utforsk, Smi, Kokk, Jakt, Vakt, Gjet, Antall };
constexpr int FAG = int(Fag::Antall), FAG_NAA = 7; // de som er mindre enn FAG_NAA, finnes i spillet i dag

// Hvert trekk er en side av en motsetning: +1, -1, eller 0 når det ikke er noe å merke
enum class Akse : int { Flid, Mot, Selskap, Ute, Laere, Kropp, Antall };
constexpr int AKSER = int(Akse::Antall), TREKK_MIN = 2, TREKK_MAKS = 3;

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
constexpr int NAG_HVILE = 3;                    // dager uten noe nytt vondt før uvennskap begynner å gå over, ett poeng om dagen
constexpr int HAT_DAGER = 4, FARE_DAGER = 8, FARE_TALL = -85, FARE_HUMOR = 45, FARE_GAMMEL = 30; // dager på rad som fiende. Et gammelt hat er farlig også i bedre humør, opptil så mye. Se Trusselen
constexpr int SORG = AAR / 2;                   // dager til man er over at noen er borte
constexpr int FRISK = 70, SVAK = 40, KRITISK = 15; // helse går fra 0 til 100
constexpr int SKROPELIG = 3 * AAR, SKROPELIG_ULIKT = 3 * AAR; // dager fra man er gammel til man er skrøpelig, og hvor mye det kan variere
constexpr int MINNER = 20;                      // linjer i livshistorien

struct Minne
{
	enum Slag : int { Kom, Fodt, Voksen, Venn, Uvenn, Fiende, Forsont, Par, Barn, Mistet /* dro */, Dode /* en annen */, Vinter, HardVinter, Mester, Dod /* personen selv */, Drepte, Meglet, Dom, Antall } slag = Kom;
	int dag = 0, tall = -1; std::string navn;    // tall er faget for Mester, Aarsak for Uvenn og Fiende, Dodsfall for Dode og Dod, og feide::Dom for Dom. navn er den andre, som kan være borte siden
	bool operator==(const Minne&) const = default;
};
enum class Dodsfall : int { Alder, Sult, Kulde, Sykdom, Angrep, Drap, Antall };

// Det en person føler for en annen. Den andre har sitt eget tall, for sjalusi går bare én vei
enum class Forhold : int { Fiende = -2, Uvenn, Bekjent, Venn, NaerVenn };
enum class Aarsak : int { Ingen, Ulike /* passer ikke sammen */, Krangel, Sjalusi, Mat /* sult */, Svik, Hjelp, Arbeid /* jobbet sammen */, Antall };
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
struct Sted { int folk = 1, venner = 0, uvenner = 0; bool langtUnna = false; }; // andre som arbeider like ved, og om det er langt hjem
int Fart(const Person& p, Fag f, const Sted& s, int humor); // prosent, der 100 er en vanlig nybegynner. Sult, kulde og Kraft regner bygda med etterpå
int Egnet(const Person& p, Fag f);               // farten et vanlig sted i vanlig humør. Til å finne den beste til en jobb
int Gangfart(const Person& p, Fag f);            // prosent. Gjelder alle, og bæreren blir raskere med øvelse
int Baerer(const Person& p, int plass);          // plass er det bygda alt har gitt personen
int Matlyst(const Person& p);                    // prosent av vanlig sult
int Rekkevidde(const Person& p);                 // prosent av hvor langt en utforsker ellers går
int Pratelyst(const Person& p);                  // prosent av hvor ofte man ellers går bort til noen i fritiden

int Laerefart(const Person& p, Fag f);           // prosent
bool Ov(Person& p, Fag f, int dag);              // én øvelse. true når personen nettopp ble mester for første gang
void NyDag(Person& p, int dag);                  // hver morgen: det som ikke brukes, glemmes litt etter litt, og uvennskap går sakte over

// ------------------------------------------------ humør
struct Tilstand
{
	int mett = tall::METT; bool kald = false, vinter = false;
	bool seng = false, eget = false;             // sover inne, og i et hus som er familiens
	bool partner = false; int barn = 0;          // som bor her nå
	Fag fag = Fag::Ingen; int dag = 1;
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
bool KanForelske(const Person& a, int idA, const Person& b, int idB, int dag); // begge er glade i den andre, og ingen sørger. Slekt og alder sjekker Familie
// Hvor farlig et fiendskap er blitt. Trinnene kommer alltid i rekkefølge og med dager imellom, så spilleren kan gripe inn. Fare er bare et grunnlag, reglene for drap avgjør resten
enum class Trussel : int { Ingen, Nag, Hat, Fare };
Trussel Trusselen(const Person& p, int id, int humor);

// ------------------------------------------------ livshistorie
void Husk(Person& p, Minne::Slag slag, int dag, const std::string& navn = "", int tall = -1); // det minst viktige glemmes når listen er full
void Vaar(Person& p, int dag, bool hard);        // etter en vinter. hard når noen i bygda frøs eller sultet
enum class Baand : int { Ingen, Familie, Barn, Partner };
void Dro(Person& p, int id, const std::string& navn, Baand b, int dag);             // en annen flyttet. Vennskap finner den selv
void Dode(Person& p, int id, const std::string& navn, Baand b, Dodsfall d, int dag); // en annen døde. Tyngre sorg enn når noen drar
bool Sorger(const Person& p, int dag);
void Avslutt(Person& p, Dodsfall d, int dag);    // siste linje i ens egen livshistorie, til graven

// ------------------------------------------------ tekst spilleren ser
const char* Trekknavn(Akse a, int side);         // "Hardworking"
const char* Trekkhjelp(Akse a, int side);        // hva trekket gjør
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
