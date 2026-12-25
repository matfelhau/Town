#pragma once
// Allianser med andre byer, første trinn: hva som skal til, hva de gir, og hvordan de tar slutt. Hjelp i slag står i Hjelpere.h.
// Skiller som Nabo mellom det som er sant og det bygda vet: en allianse kan være brutt lenge før noen her får høre det.
// Kjenner ikke Bygd, se Forbund.cpp. Ingenting er tilfeldig. Hvem her som er for og imot, regnes ut i Avgjorelse. Varer flyttes aldri her.
#include "Krigsfolk.h"
#include "Nabo.h"

namespace gard::allianse
{
using nabo::AAR; using nabo::Verden;

// Tallene er ikke godkjent av Mathias ennå, så de skal være lette å endre. Hva alliansen gjør med prisene, står øverst i Nabo.h
constexpr int TILLIT = nabo::VENN;              // så mye må de stole på oss
constexpr int SVIKET = 15, HUSKES = 4 * AAR;    // så mye mer tillit krever de for hvert løfte vi har brutt som de har hørt om, og så lenge huskes det
constexpr int STRAFF = 20;                      // tillit vi mister hos dem vi svikter
constexpr int VENNSKAP = 15;                    // så godt må en herfra og en derfra kjenne hverandre
constexpr int LAVT = 6;                         // dager på rad med for lite tillit før de sier takk for seg, der alle voksne avgjør. Andre styreformer står i Oppsigelse.h
constexpr int BYTTER = 3, BYTTETID = AAR / 2;   // så mange bytter med fienden deres innen så mange dager, og det er slutt
constexpr int VENTER = 2;                       // dager budet deres venter på svar
constexpr int KRIGERSK = 70;                    // en nabo med så mye stridslyst er noe å være redd for, hvis de ikke er venner
constexpr int SPOR_IGJEN = AAR / 2;             // dager før de spør på nytt
constexpr int RAAD = 10;                        // så mye teller rådet fra spilleren hos hver voksen

enum class Slutt : int { Ingen, Tillit, Handel, Angrep, Tom /* ingen bor der lenger */, Hjelp /* vi kom ikke da de trengte oss, se Bistand.h */, Selv /* vi sa den opp, se Oppsigelse.h */, Antall };
struct Pakt { int siden = 0, lavt = 0; std::map<int, int> bytter; /* dagen, og fienden deres vi byttet med */ Slutt slutt = Slutt::Ingen; int sluttdag = 0, skyld = -1; /* byen det gjaldt */ bool operator==(const Pakt&) const = default; }; // en som er slutt, blir stående til bygda får vite det
struct Svik { int by = 0, dag = 0; bool operator==(const Svik&) const = default; };
struct Allianser                                // det bygda må lagre
{
	std::map<int, Pakt> pakter; std::vector<Svik> svik; int tilbud = -1, frist = 0; // byen som venter på svar fra oss
	std::map<int, int> spurt;                    // dagen en by sist spurte
	bool Tom() const { return pakter.empty() && svik.empty() && tilbud < 0 && spurt.empty(); }
	bool operator==(const Allianser&) const = default;
};

struct Nytt { enum Slag : int { Sagt_ja, Sagt_nei, Spor, Brutt, Varsler /* by så folk fra annen gå mot bygda */, Hjelper /* tall folk er på vei for å slåss sammen med oss mot annen, se Hjelpere.h */, Falt /* navn falt her */ } slag = Spor; int by = -1, annen = -1, dag = 0, tall = 0; Slutt slutt = Slutt::Ingen; std::string navn; };

bool Gjelder(const Allianser& a, int by);       // sant nå. Bare for reglene
bool Tror(const Allianser& a, int by);          // det bygda vet. Skjermen skal bruke denne
int Krever(const Allianser& a, const Verden& v, int by, int dag); // tilliten som skal til
const krigsfolk::Venn* Vennene(const krigsfolk::Krigsfolk& k, int by); // de to som kjenner hverandre best. nullptr når ingen gjør det
std::vector<int> Uvenner(const Verden& v, int by); // byene de ligger i strid med, av dem bygda vet om

enum class Hinder : int { Ingen, Tom, Ukjent, Tillit, Venn, Alliert, Antall };
Hinder Hindrer(const Allianser& a, const Verden& v, const krigsfolk::Krigsfolk& k, int by, int dag); // etter det bygda vet

void Inngaa(Allianser& a, Verden& v, int by, int dag);
Nytt Svaret(Allianser& a, Verden& v, int by, int dag); // budet vårt er hjemme igjen, og har med seg svaret fra den dagen det var der
void Handlet(Allianser& a, const Verden& v, int by, int dag); // bygda har byttet med eller gitt noe til byen
bool Spurt(Allianser& a, const Verden& v, const krigsfolk::Krigsfolk& k, int by, int dag); // folk derfra er her. true når de spør om en allianse, og det gjør de når noen truer dem
std::vector<Nytt> NyMorgen(Allianser& a, Verden& v, int dag); // etter nabo::NyMorgen
Nytt Sviktet(Allianser& a, Verden& v, int by, int dag); // de bryter alliansen mens budet deres er her, så bygda vet det med en gang
Nytt SagtOpp(Allianser& a, Verden& v, int by, int dag, int mister); // vi sier den opp. Det er ikke svik, men de liker det ikke
void Merk(const Allianser& a, Verden& v);       // sier fra til byene hvem som er alliert. Kalles av funksjonene over, og etter lasting

void Skriv(std::ostream& o, const Allianser& a); bool Les(std::istream& i, Allianser& a, int byer);
std::string Tekst(const Verden& v, const Nytt& n); // spilltekst
const char* Tekst(Hinder h);
nabo::Nyhet::Slag Slaget(const Nytt& n);        // hva slags beskjed det blir
}
