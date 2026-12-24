#pragma once
// Reglene for par, barn, arv og oppvekst. Kjenner ikke bygda: tar inn enkle verdier og et tilfeldig tall, og gir svar uten å endre noe.
// Samme verdier og samme tall gir alltid samme svar, så en lagret bygd går likt videre. Alle 32 bitene i tallet kan brukes.
#include <cstdint>
#include <string>
#include <vector>

namespace gard::familie
{
constexpr int SKOLE_ALDER = 8, NESTEN_VOKSEN = 18, VOKSEN_ALDER = 24; // dager fra fødselen. Først er man liten, så i skolealder, så nesten voksen, og etter to år voksen
constexpr int BARN_MELLOMROM = 12;   // dager mellom hvert barn i samme par, altså høyst ett i året
constexpr int FODSEL_MELLOMROM = 2;  // så mange dager teller en fødsel mot det bygda klarer på en gang
constexpr int FODSEL_FOLK = 30;      // for hver så mange folk i bygda er det plass til én fødsel til på de dagene
constexpr int SENGER_HOLDES = 2;     // så mange senger holdes av til par som kan vente barn, for hver fødsel det er plass til. Resten er til dem som flytter hit
constexpr int Fodsler(int folk) { return 1 + folk / FODSEL_FOLK; }              // så mange kan bli født på FODSEL_MELLOMROM dager
constexpr int FodslerMorgen(int folk) { return (Fodsler(folk) + FODSEL_MELLOMROM - 1) / FODSEL_MELLOMROM; } // og så mange av dem samme morgen
constexpr int Holdes(int par, int folk) { return par < SENGER_HOLDES * Fodsler(folk) ? par : SENGER_HOLDES * Fodsler(folk); } // senger som holdes av når så mange par kan få barn
constexpr int BARN_MAT = 6;          // så mye mat per person må ligge på lager
constexpr int BARN_SJANSE = 35;      // prosent hver morgen når alt ligger til rette
constexpr int BARN_PORSJON = 50;     // prosent av det en voksen spiser. Brukes av bygda
constexpr int PAR_KJENT = 10;        // så godt må to kjenne hverandre før de blir par
constexpr int KJENT_PRAT = 2, KJENT_TAK = 1; // for en prat, høyst én gang om dagen, og for en natt under samme tak
constexpr int ALDER_VOKSEN = 36, ALDER_GAMMEL = 84; // dager, for dem som flytter hit. Fra voksen til gammel er det fem år
constexpr int EVNE_VANLIG = 100, EVNE_MIN = 80, EVNE_MAKS = 200, EVNE_AVVIK = 10;
constexpr int BARNEFIGURER = 8;      // barn0 til barn7: partall er jenter, oddetall er gutter

// Hvem en person kan bli glad i. Følger av et tall som aldri endrer seg for personen, så den lagres ikke
enum class Legning : int { Andre, Samme, Begge }; // det andre kjønnet, samme kjønn eller begge
constexpr int LEGNING_SAMME = 4, LEGNING_BEGGE = 4; // prosent. Resten er glade i det andre kjønnet. Da er rundt ett av tjue par av samme kjønn
Legning Legningen(uint32_t fro);
bool Tiltrekkes(bool kvinne, Legning l, bool annenKvinne);
inline bool Passer(bool a, Legning la, bool b, Legning lb) { return Tiltrekkes(a, la, b) && Tiltrekkes(b, lb, a); } // a og b er om de er kvinner

// Det reglene trenger å vite om hver person i bygda. mor og far beholdes også når de har dratt, ellers glemmes det hvem som er søsken.
struct Person
{
	int id = 0; std::string navn, figur;
	bool kvinne = false, gammel = false, barn = false;
	int alder = 0;                       // dager. Øker hver morgen, også etter at man er voksen
	int partner = -1, mor = -1, far = -1; // id eller -1
	Legning legning = Legning::Begge;    // Bygd::Liste setter den
};
// Søsken eller halvsøsken. Den felles forelderen kan stå som mor hos den ene og far hos den andre, og den som mangler, er ingens
inline bool Sosken(int morA, int farA, int morB, int farB) { return (morA >= 0 && (morA == morB || morA == farB)) || (farA >= 0 && (farA == farB || farA == morB)); }
using Folkeliste = std::vector<Person>;

struct Voksen { const char* navn; const char* figur; bool kvinne, gammel; };
const std::vector<Voksen>& Voksne();                    // de 24 som finnes
const Voksen* FinnVoksen(const std::string& navn);      // til gamle lagringer og de fire første, nullptr hvis navnet er ukjent
const Voksen* NyInnflytter(const Folkeliste& alle, uint32_t slump); // en som ikke bor her, nullptr når ingen er igjen

// Par
// foer er de som bodde her før, døde eller dratt. De må være med, ellers glemmes leddene over dem
bool Slekt(const Folkeliste& alle, int a, int b, const Folkeliste& foer = {}); // i rett linje, eller med felles forelder eller besteforelder
bool KanBliPar(const Folkeliste& alle, int a, int b, const Folkeliste& foer = {}); // to ledige voksne som ikke er i slekt, og som begge kan bli glade i den andre. Par som alt finnes, spørres det ikke om

// Barn. Spørres om ett par om gangen, etter at alder har økt. Legg barnet til i listen før neste par, så teller det med. Bytt på hvilket par som spørres først
bool KanFaaBarn(const Folkeliste& alle, int a, int b, int ledigeSenger, int mat, bool vinter);
bool FaarBarn(const Folkeliste& alle, int a, int b, int ledigeSenger, int mat, bool vinter, uint32_t slump);
Person NyttBarn(const Folkeliste& alle, int a, int b, uint32_t slump); // navn, figur, kjønn og foreldre. id settes av bygda
std::vector<int> ArvEvner(const std::vector<int>& a, const std::vector<int>& b, uint32_t slump);
int ArvPlass(int a, int b, uint32_t slump);             // hvor mye man kan bære

// Oppvekst
bool BlirVoksen(const Person& p);
std::string VoksenFigur(const Folkeliste& alle, bool kvinne, uint32_t slump); // figuren et barn får som voksen. Navnet beholdes
}
