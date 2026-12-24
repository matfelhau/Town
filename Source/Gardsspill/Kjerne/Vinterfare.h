#pragma once
// Brå hendelser om vinteren: rotter i lageret, en storm og brann i lageret. Alle varsles, og alle kan møtes med jobbene folk har.
// Kjenner ikke bygda. Dagene er de samme som Bygd::Dag(). Bygda henter tapet her og fører det som brukt, se Vinterfarene.cpp.
// Skal en av dem av, sett paa til false. Alt som kan tenkes endret, står i REGLER.
#include "Tall.h"
#include <cstdint>
#include <iosfwd>
#include <string>

namespace gard::vinterfare
{
enum class Slag : int { Rotter, Storm, Brann, Antall };
constexpr int SLAG = int(Slag::Antall);
// Tre tall er for rolig, vanlig og hard
struct Regel { bool paa; int sjanse[3]; /* prosent hver vinter */ int dager[3]; /* så lenge den varer */ int tap[3]; /* prosent, hver natt */ int hjelp; /* prosent av tapet som blir borte når nok folk hjelper til */ int folk; /* så mange innbyggere for hver som trengs */ };
constexpr Regel REGLER[SLAG] = {
	{true, {15, 35, 70}, {2, 3, 3}, {25, 40, 60}, 75, 10}, // rottene spiser av maten i alle lagre. Bud holder dem unna
	{true, {15, 35, 70}, {1, 1, 2}, { 0,  0,  0},  0,  0}, // i storm arbeider ingen ute
	{true, {15, 35, 70}, {1, 1, 1}, {30, 50, 75}, 67,  8}, // brannen tar mat og ved i det største lageret. Vakter og bud slukker
};
constexpr int TIDLIGST = 2;                      // året de kan komme for første gang
constexpr int ROYK = NATT - 900;           // tikk i døgnet da noen lukter røyk
constexpr int SKJER = NATT + 300;          // tikk i døgnet da rottene spiser og brannen tar

struct Fare { int fra = 0, til = 0; bool operator==(const Fare&) const = default; }; // første og siste dag. 0 er ingen
struct Farene { Fare f[SLAG]; bool operator==(const Farene&) const = default; };     // denne vinteren, også før de er varslet

void Trekk(Farene& a, int vinter, int dager, int vanskelighet, uint32_t slump); // den siste høstdagen. vinter er den første vinterdagen, og dager er hvor lang vinteren er
bool Naa(const Farene& a, Slag s, int dag);      // den er her denne dagen
bool Varsles(const Farene& a, Slag s, int dag);  // dagen før, om morgenen. Brannen varsles samme dag, ved ROYK
bool Kjent(const Farene& a, Slag s, int dag, int tikk); // spilleren har fått varselet, og den er ikke over. tikk er tiden i døgnet
bool Tom(const Farene& a);
int Trengs(Slag s, int folk);                    // hjelpere som skal til for å berge så mye som går an
int Tap(Slag s, int vanskelighet, int hjelpere, int folk); // prosent
void Skriv(std::ostream& o, const Farene& a); bool Les(std::istream& i, Farene& a);

// Tekst spilleren ser
std::string Varselet(Slag s, int vanskelighet);
std::string Etter(Slag s, int mat, int ved, bool hjulpet); // tom når det ikke er noe å si
}
