#pragma once
// Matrasjoner: når det er lite igjen, velger spilleren full porsjon, halv porsjon eller barna først. Gir hvor lenge maten varer, hvem som får spise nå, og hva det gjør med folk. Kjenner ikke bygda.
// En vare er alltid ett måltid. Halv porsjon betyr færre måltider, så regnskapet for varer er som før. Alle får minst ett måltid om dagen så lenge det er mat, og da blir ingen verre av sult, se Livslop.h
#include "Person.h"

namespace gard::rasjon
{
enum class Porsjon : int { Full, Halv, BarnaForst, Antall };

constexpr int LITE = 3;                         // er det mat til færre dager enn dette, er det lite igjen
constexpr int VARSEL = 2;                       // så mange dager før vinteren sies det fra om at maten må rekke til våren. Målt: å spare hjelper litt, å sette flere til å fiske redder alle, og med to dager blir halvparten så mange sultne
constexpr int TUNGT_DAGER = person::AAR / 3;    // så mange dager tar det før det kjennes tyngst
constexpr int SAMME = 1;                        // dager et valg minst varer før det kan endres igjen, så ingen spiser to ganger på det

constexpr int TRYGT = 9;                        // så mange ganger på rad må det være nok mat før alle får fulle måltider igjen av seg selv. Bygda ser etter så mange ganger i døgnet, så det er én hel dag

struct Rasjon { Porsjon valg = Porsjon::Full; int siden = 0; /* dagen det ble valgt */ int nok = 0; /* ganger på rad det har vært nok */ bool operator==(const Rasjon&) const = default; };
struct Bygda { int voksne = 0, barn = 0, mat = 0, dag = 1; int tilVaar = 0; /* dager til noe kan vokse igjen, fra VARSEL dager før vinteren. Ellers 0 */ int overVinter = 0; /* dager til vinteren er over, når den er nær eller her. Ellers 0 */ };

bool KanVelge(const Rasjon& r, Porsjon p, int dag);
bool Velg(Rasjon& r, Porsjon p, int dag);        // false når det er for tidlig å endre

int Behov(Porsjon p, bool barn);                 // halve måltider om dagen for én
int Maaltider(Porsjon p, bool barn, int id, int dag); // det meste én kan spise denne dagen. Den som får halvannet, får ett den ene dagen og to den neste
int DagerMat(Porsjon p, const Bygda& b);         // hele dager maten varer, og tall::METT når ingen spiser
// Om en som er sulten, får spise nå. spist er måltider siden i morges, og kritisk er sann når livslop::Trinn er KRITISK. Den som er i ferd med å dø, blir aldri nektet et første måltid
bool FaarSpise(const Rasjon& r, const Bygda& b, bool barn, int id, int spist, bool kritisk);

enum class Raad : int { Ingen, Spar /* maten varer ikke til våren */, Nok /* det er trygt å gå tilbake til full porsjon */ };
Raad Raadet(const Rasjon& r, const Bygda& b);    // når valget skal vises, og når spilleren kan slutte å spare
bool NyVintermangel(const Rasjon& r, const Bygda& b, bool& manglet); // om maten akkurat har sluttet å rekke til våren. manglet husker forrige svar
Porsjon Forslag(const Bygda& b);                 // den mildeste som varer til våren, ellers den som varer lengst

bool SeEtter(Rasjon& r, const Bygda& b);         // TRYGT ganger i døgnet. Går tilbake til full porsjon når det har vært nok i én dag, og gir da true. Nær vinteren må maten også rekke gjennom den, så ingen må spare igjen med en gang

person::Grunn Humor(const Rasjon& r, bool barn, bool harBarn, int dag); // legges til person::Grunner når poeng ikke er 0
int Smitte(const Rasjon& r, bool barn, int dag); // prosent av vanlig fare for å bli syk (F3)

void Skriv(std::ostream& o, const Rasjon& r); bool Les(std::istream& i, Rasjon& r);
const char* Navn(Porsjon p); const char* Hjelp(Porsjon p); // engelsk
std::string Varer(const Rasjon& r, const Bygda& b); // "Food for 4 days, 2 days until spring"
}
