#pragma once
// Tolkningen av tegnene fra byens ånd: hva hver som så fuglen, drømmen eller bålet, tror det betyr. Prisen, og hvem som så det, avgjøres av den som sender tegnet.
// Kjenner ikke Bygd. Tolkningen avgjøres én gang når tegnet sendes, og lagres. Siden er den et råd til Avgjorelse, bare for den ene, og folk har det siste ordet.
#include "Avgjorelse.h"

namespace gard::tegn
{
using avgjorelse::Raad; using avgjorelse::Spm; using minner::Hvem;

constexpr int BLEKNER = 8;                        // så mange dager teller et tegn. Det blekner litt for hver dag
constexpr int TYNGDE = 3;                       // poeng i avgjørelsen for hvert poeng vekt, hos en som tror helt og fullt på tegn
constexpr int MEST = 45;                        // det meste tegnene kan bety for én person i én sak. Et ferskt drap på en i familien veier 100
constexpr int TRO_MIN = 25;                     // så mye tror den på tegn som tror minst. 100 er mest

// Det tegnet viser, og det folk kan lese ut av det. Tallene lagres, så nye legges til sist. Hver av dem er én linje i en tabell i Tegn.cpp
enum class Slag : int { Fugl, Drom, Baal, Antall };
enum class Motiv : int { HvitFugl, SvartFugl, DromBrann, DromTomtLager, DromGammelVenn, DromLangtBord, IldUlv, IldSverd, IldTre, Antall };
enum class Tanke : int { Ingenting /* det var bare en fugl */, Fare /* de kommer til å angripe oss */, Uhell /* det går galt om vi drar */, Fred, Hevn, Hjelp /* noen trenger oss */, Vaare /* vi må ta vare på våre egne */, Antall };

struct Tolkning { int folk = -1; Motiv motiv = Motiv::HvitFugl; Tanke tanke = Tanke::Ingenting; avgjorelse::Slag sak = avgjorelse::Slag::Krig; Hvem gjelder; int dag = 0, poeng = 0; bool operator==(const Tolkning&) const = default; };
struct Tegnbok { std::vector<Tolkning> l; bool operator==(const Tegnbok&) const = default; }; // det bygda må lagre, de eldste først

struct Ser { int id = -1; const person::Person* hvem = nullptr; }; // en voksen som så tegnet
struct Sjanse { Tanke tanke; int prosent; };

int Tro(const person::Person& p);               // hvor mye en tror på tegn, TRO_MIN til 100. Det samme hele livet
std::vector<Sjanse> Mulige(Motiv m, const Spm& s, const Ser& v, const minner::Minnebok& b); // hva en kan komme til å tenke, det mest sannsynlige først. Til kortet, og endrer ingenting
// Tegnet er sett. vekt og hvem som så det, kommer fra Bygd::SendTegn, og slump fra Bygd::Kast. Gir det hver av dem tenkte, også dem det ikke betydde noe for
std::vector<Tolkning> Tolk(Tegnbok& t, Motiv m, const Spm& s, int vekt, const std::vector<Ser>& saa, const minner::Minnebok& b, uint32_t slump);

Raad Raadet(const Tegnbok& t, int id, const Spm& s); // det tegnene sier én person i en sak nå. To tegn som drar hver sin vei, opphever hverandre
avgjorelse::Utfall Avgjor(const Tegnbok& t, const Spm& s, const std::vector<avgjorelse::Velger>& voksne, const minner::Minnebok& b, const avgjorelse::Byen& byen, const Raad& r = {}, avgjorelse::Bestemmer hvem = avgjorelse::Bestemmer::Alle); // som avgjorelse::Avgjor, med tegnene. r er rådet alle får
const Tolkning* Tyngst(const Tegnbok& t, int id, const Spm& s); // tegnet som teller mest for svaret, eller nullptr

void NyMorgen(Tegnbok& t, int dag);             // det som er bleknet, ryddes bort
void Borte(Tegnbok& t, int id);                 // den som døde eller flyttet

Slag Slaget(Motiv m); int Peker(Tanke t, avgjorelse::Slag s); // valget tanken taler for, eller -1
const char* Navn(Motiv m); const char* Tekst(Tanke t); // engelsk, som "a white bird" og "They will come for us"
std::string Tekst(const Tolkning& t);           // engelsk, som "Dreamt of a fire: They will come for us"
std::string Hvorfor(const Tegnbok& t, const avgjorelse::Svar& svar, const Spm& s); // som avgjorelse::Hvorfor, men sier hvilket tegn det var

void Skriv(std::ostream& o, const Tegnbok& t); bool Les(std::istream& i, Tegnbok& t); // egen del med eget versjonstall
}
