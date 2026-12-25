#pragma once
// Hvem som styrer byen: styreformen, lederen, hvordan makten skifter, hverdagsvalgene lederen tar, og hva folk gjør når de er misfornøyde. Kjenner ikke Bygd. Den som bruker modulen, fyller ut Borger og Byen og kaller Morgen én gang i døgnet.
// Innbyggerne har siste ord: spilleren kan foreslå og støtte, aldri bestemme. Ingen dør her. Lover er i en egen modul, som spør Hvem. Hvordan stemmer telles, står i Avgjorelse.h.
#include "Avgjorelse.h"
#include <array>

namespace gard::styre
{
using avgjorelse::Bestemmer; using avgjorelse::Grunn;

// Tallene lagres, så nye legges til sist
enum class Form : int { Eldste, Hovding, Ordforer, Raad, Krone, Antall };
enum class Omraade : int { Jobber, Bygging, Mat, Handel, Forsvar, Utforsking, Antall }; // de seks der en leder bestemmer når området står på folkene. Behov og vennskap styrer hver person selv
enum class Lofte : int { Ingen, Mat, Hus, Trygghet, Antall };
enum class Motstand : int { Ingen, Skjult /* gjør mindre, sier ingenting */, Protest /* står på torget */, Flytte /* vil dra */, Oppror /* samler folk */, Antall };
constexpr int FORMER = int(Form::Antall), OMRAADER = int(Omraade::Antall);

constexpr int AAPNER[FORMER] = {0, 12, 25, 25, 50}; // folk. Høvding åpner også etter det første angrepet. Det som er åpnet, blir ikke stengt igjen
constexpr int PERIODE = 3 * person::AAR;        // dager mellom valg, og så lenge må byen vente før styreformen kan byttes igjen
constexpr int BETENKNING = 2, LEDIG = 4;        // dager fra forslag til avstemning, og uten leder etter et bytte
constexpr int TREGERE = 80;                     // prosent arbeid i dagene uten leder
constexpr int PLASSER = 5, KANDIDATER = 3;      // i rådet og ved et valg
constexpr int MISTRO = -30, SINT = -60;         // tillit fra -100 til 100. Under MISTRO teller dagene, under SINT teller de dobbelt
constexpr int SKJULT = 3, PROTEST = 6, FLYTTER = 12; // dager med mistro før neste trinn
constexpr int DEL = 3;                          // én av så mange voksne må være med før det blir opprør, eller før byen krever en ny leder
constexpr int RO = person::AAR;                 // dager mellom to opprør, og før byen kan ta opp det samme på nytt

struct Borger                                   // en voksen som bor her, også den som er på reise. Rekkefølgen har ikke noe å si
{
	int id = -1; const person::Person* hvem = nullptr; int alder = 0; bool gammel = false, borte = false;
	person::Fag fag = person::Fag::Ingen; int mor = -1, far = -1, partner = -1;
	int kamper = 0;                             // slag personen har vært med i
	int mening = 0;                             // om byen, mening::Tilstand::mening
	int urett = 0;                              // 0 til 100, hvor misfornøyd med lovene
};
struct Byen
{
	int folk = 0, senger = 0, matdager = 0, veddager = 0, lager = 0 /* prosent fullt */, vinterOm = person::AAR /* dager, 0 når det er vinter */, vakter = 0, trussel = 0 /* 0 til 100, det byen vet om */, uvenner = 0;
	bool angrepet = false, sultet = false, drap = false; // siden i går. Et drap teller først når noen har funnet den døde
	std::array<bool, OMRAADER> folkene{};       // områdene der folkene bestemmer. Folk blir bare uenige med lederen om disse
};

struct Hold { int tillit = 0, dager = 0 /* med mistro */, nag = 0 /* etter å ha mistet makten, går ned med én om dagen */; Motstand trinn = Motstand::Ingen; bool operator==(const Hold&) const = default; }; // hva én voksen føler for dem som styrer
struct Forslag { Form til = Form::Antall; int dag = 0 /* da det stemmes */, av = -1 /* spilleren, ellers den som tok det opp */; bool operator==(const Forslag&) const = default; };
struct Tilstand
{
	Form form = Form::Eldste; std::vector<int> ledere; // tom når byen er uten leder. Bare rådet har flere
	int dag = 0, siden = 0;                     // sist gjort opp, og dagen lederen tok over
	int mest = 0, frykt = 0; bool krig = false; // flest folk byen har hatt, 0 til 100 etter angrep og drap, og om den har vært angrepet
	int byttet = -PERIODE, avvist = -RO, ledigTil = 0, valgdag = 0, uro = -RO, utfordret = -RO, krav = 0; // dager. krav er morgener på rad der de fleste ønsker seg en annen styreform
	int forrige = -1, arving = -1;              // den som styrte sist, og den som arver kronen
	Lofte lofte = Lofte::Ingen; bool brutt = false; // det ordføreren lovte
	int stotte = -1, vekt = 0;                  // den spilleren har støttet, til neste gang noen velges
	Forslag forslag; std::array<int, OMRAADER> valg{}; std::map<int, Hold> folk;
	bool operator==(const Tilstand&) const = default;
};

struct Hendelse
{
	enum Slag : int { NyLeder, Gjenvalgt, Borte /* lederen døde eller dro */, Avsatt, Utfordret /* og tapte */, Foreslatt, Byttet, Avvist, LofteBrutt, Protest /* tall er hvor mange */, VilFlytte, Oppror, OpprorSlatt, Antall } slag = NyLeder;
	int hvem = -1, tall = 0; Form form = Form::Eldste; Grunn grunn = Grunn::Magefolelse;
};
struct Kandidat { int id = -1; Lofte lofte = Lofte::Ingen; int stemmer = 0; };
struct Dagen { std::vector<Hendelse> hendt; std::vector<Kandidat> kandidater; std::vector<avgjorelse::Svar> stemmer; }; // stemmer peker inn i kandidater når det var valg, ellers er 1 ja til å bytte

Dagen Morgen(Tilstand& t, std::vector<Borger> voksne, const Byen& b, int dag, uint32_t slump); // en dag som alt er gjort opp, endrer ingenting

// ------------------------------------------------ hvem som bestemmer
enum class Emne : int { Hverdag, Stort /* krig, fred, allianser og hvem som får flytte inn */, Lov };
struct Myndighet { Bestemmer hvordan = Bestemmer::Alle; std::vector<int> hvem; bool folket = true /* folk kan selv ta opp en lov */; }; // tom liste: ingenting endres nå
Myndighet Hvem(const Tilstand& t, const std::vector<Borger>& voksne, Emne e);
bool Leder(const Tilstand& t, int id);
int Anseelse(const std::vector<Borger>& voksne, int id); // -100 til 100, snittet av hva de andre føler for en
int Kamp(const Borger& b);                      // hvor sterk en er i en utfordring
bool Aapen(const Tilstand& t, Form f);
int Tillit(const Tilstand& t);                  // snittet i byen, -100 til 100

// ------------------------------------------------ det lederen velger i hverdagen
// 0 er alltid «som nå», og blir stående når rådet ikke blir enig. Mat er bare hvor mye det spares. Hvem som spiser først, er en lov
int Valgene(Omraade o); const char* Valget(Omraade o, int valg); const char* Navn(Omraade o); // engelsk
avgjorelse::Svar Synes(const Tilstand& t, const Borger& p, const Byen& b, Omraade o); // hva én ville gjort

// ------------------------------------------------ det spilleren kan gjøre
bool KanForesla(const Tilstand& t, Form f, int dag);
bool Foresla(Tilstand& t, Form f, int dag, int av = -1);
bool Stott(Tilstand& t, int id, int vekt);      // teller ved neste valg. Gjelder bare én om gangen
avgjorelse::Svar Vil(const Tilstand& t, const Borger& p, const Byen& b, Form til); // hva én synes om å bytte, også under høvding og krone. 1 er ja
avgjorelse::Utfall OmBytte(const Tilstand& t, const std::vector<Borger>& voksne, const Byen& b, Form til); // hvem som er for og imot i dag, og hvorfor. Under høvding og krone svarer lederen alene

// ------------------------------------------------ når noen har samlet nok merker, se Stotte.h
bool Mistillit(Tilstand& t, std::vector<Borger> voksne, const Byen& b, int dag, int prosent, Dagen& ut); // skal lederen gå? Over halvparten må ha mistet tilliten, og den som styrer alene, svarer selv. prosent er hvor mange som vil det
void Forkast(Tilstand& t, const std::vector<int>& hvem); // lederen sa nei til dem, og de er sintere enn før

// ------------------------------------------------ følgene
int Arbeid(const Tilstand& t, int id, int dag); // prosent av vanlig fart
const char* Navn(Form f); const char* Tittel(Form f); const char* Tekst(Lofte l); const char* Tekst(Motstand m); // engelsk
std::string Tekst(const Hendelse& h, const std::string& navn);
void Skriv(std::ostream& o, const Tilstand& t); bool Les(std::istream& i, Tilstand& t); // egen del med eget versjonstall
}
