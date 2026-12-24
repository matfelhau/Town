#pragma once
// Fast handel med andre byer: en avtale om å bytte de samme varene hver årstid, og hva folk vet om hvem som mangler hva.
// Skiller som Nabo mellom det som er sant og det bygda vet: når ingen kommer med varene, får ingen her vite hvorfor.
// Kjenner ikke Bygd, se Fasthandel.cpp. Ingenting er tilfeldig. Varene flyttes av nabo::SendAvtalt og nabo::Lever, så regnskapet er på ett sted.
#include "Nabo.h"

namespace gard::byhandel
{
using nabo::AAR; using nabo::Gods; using nabo::Verden;

// Tallene er ikke godkjent av Mathias ennå, så de skal være lette å endre
constexpr int HVER = tall::AARSDAGER;           // dager mellom hvert bytte
constexpr int LANGT = tall::AARSDAGER;          // så mange dagers reise orker de
constexpr int MINST = 4, STEG = 4, MEST = 24;   // hvor mye bygda kan love om gangen
constexpr int TILLIT = 0;                       // så mye må de stole på oss
constexpr int GIR = 90, GIR_ALLIERT = 110;      // hva de gir for varene våre, i prosent av verdien
constexpr int KNAPT = 150, RIKELIG = 60;        // så mye er en vare verdt når de mangler den, og når de har mye, i prosent av vanlig
constexpr int GODTAR = 75;                      // de sier ja når det de får, er verdt så mange prosent av det de gir
constexpr int UTEBLIR = 2;                      // så mange ganger på rad uten at noen kommer, og avtalen er over
constexpr int SVIKET = 20, NABOENE = 8;         // tillit vi mister hos dem vi svikter, og hos vennene deres
constexpr int MISTENKSOM = 2 * AAR, NABOER_MISTENKSOMME = AAR; // så lenge vil de ikke ha noen ny avtale
constexpr int GAMMELT = AAR / 2;                // eldre nytt om hva de mangler, regnes ikke med

struct Vilkaar { Gods gir = nabo::Ved, faar = nabo::Mat; int girAntall = MINST, faarAntall = 1; bool operator==(const Vilkaar&) const = default; }; // sett fra bygda
struct Avtale { Vilkaar v; int siden = 0, neste = 0 /* dagen de skal være her */, flokk = -1 /* de som er på vei hit */, venter = -1 /* dagen de kom, når vi ikke hadde det vi lovet */, uteblitt = 0, handler = 0; bool slutt = false /* det neste byttet er det siste */; bool operator==(const Avtale&) const = default; };
struct Spurt { Vilkaar v; int flokk = 0; bool operator==(const Spurt&) const = default; };
struct Mangel { int dag = -1, mangler = -1, mye = -1; bool operator==(const Mangel&) const = default; }; // varer, eller -1
struct Byhandel                                 // det bygda må lagre
{
	std::map<int, Avtale> avtaler; std::map<int, Spurt> spurt; std::map<int, int> mistenksom; /* til og med dagen før */ std::map<int, Mangel> mangler;
	bool Tom() const { return avtaler.empty() && spurt.empty() && mistenksom.empty() && mangler.empty(); }
	bool operator==(const Byhandel&) const = default;
};

enum class Hinder : int { Ingen, Ukjent, Langt, Tillit, Mistenksom, Angrep /* de har nettopp angrepet oss */, Underveis, Avtale, Antall };
enum class Avslag : int { Ingen, Borte /* ingen bor der */, Tillit, Lager /* de har ikke nok */, Pris, Antall };
struct Nytt { enum Slag : int { Ja, Nei, Byttet, Venter, Sviktet, Krig /* vi angrep dem */, Uteble, Over /* de sluttet å komme */, Ferdig /* vi ville slutte */, Mangler } slag = Ja; int by = -1, dag = 0; Vilkaar v; Avslag hvorfor = Avslag::Ingen; };

Mangel Vet(const Byhandel& b, int by, int dag);  // det bygda vet om hva de mangler, uten det som er for gammelt
int Pris(const Byhandel& b, const Verden& v, int by, Gods gir, int antall, Gods faar, int dag); // det som er rimelig å be om, etter det bygda vet
Hinder Hindrer(const Byhandel& b, const Verden& v, const nabo::Bygda& vi, int by);
bool KanGi(const nabo::Bygda& vi, const Vilkaar& v); // ingen gir bort maten de trenger i dag

void Spoer(Byhandel& b, int by, int flokk, const Vilkaar& v); // noen er på vei dit med forslaget
bool ErSpurt(const Byhandel& b, int flokk);
Nytt Svaret(Byhandel& b, Verden& v, int by, int dag); // de er hjemme igjen
bool Slutt(Byhandel& b, int by, bool slutt);      // det neste byttet blir det siste, eller likevel ikke

std::vector<Nytt> Bytt(Byhandel& b, Verden& v, const nabo::Bygda& vi);     // med alle som er her og venter. Byttet betyr at bygda skal føre varene i sitt eget regnskap
std::vector<Nytt> Frist(Byhandel& b, Verden& v, const nabo::Bygda& vi);    // før nabo::NyMorgen: de som har ventet siden i går, går hjem
std::vector<Nytt> NyMorgen(Byhandel& b, Verden& v, const nabo::Bygda& vi); // etter nabo::NyMorgen, og før Bytt

void Skriv(std::ostream& o, const Byhandel& b); bool Les(std::istream& i, Byhandel& b, int byer);
std::string Tekst(const Verden& v, const Nytt& n); // spilltekst
const char* Tekst(Hinder h);
nabo::Nyhet::Slag Slaget(const Nytt& n);          // hva slags beskjed det blir
}
