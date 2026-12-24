#pragma once
// Det som finnes i de fire landene langt ute: dadler og kaktusfrukt, bananer og legeplanter, svovel og salt. Hvor mye det er, hvordan det vokser igjen, hvor lenge det holder seg, og hva det brukes til.
// Kjenner ikke bygda. Ørkenen og regnskogen er koblet inn i Villmarken.cpp, og kildelandet og saltsletta ikke ennå. Alt som plukkes, skal ligge i en Bod, og for hver vare er laget lik det som ligger der pluss det som er spist, brukt og råtnet.
#include "Kart.h"
#include <iosfwd>
#include <string>

namespace gard::villvarer
{
enum class Slag : int { Daddel, Kaktusfrukt, Banan, Legeplante, Svovel, Salt, Antall }; // nye legges alltid til sist, for tallene lagres
constexpr int SLAG = int(Slag::Antall);
constexpr int RUTER = 220;                      // så mange ruter av landet må det være i et felt for hvert sted noe vokser
constexpr int FLEST = 4;                        // steder av hvert slag i ett felt
constexpr int SALTER = 5;                       // så mange varer én salt holder friske
constexpr int SALTET = 24;                      // dager det som er saltet, holder seg. To år

struct Data
{
	Slag slag; Biom biom;
	int fullt, dager;                            // så mye er det på et sted, og dager mellom hver gang det kommer én til. 0 dager: kommer aldri igjen
	bool vinter;                                 // vokser også om vinteren
	int arbeid, metthet, vann;                   // arbeid for én, og hva den som spiser den, får: metthet som i Tall.h, og vann som i Villfare.h
	int holder;                                  // dager før det råtner. 0 er aldri
};
const Data& Om(Slag s);
const char* Navn(Slag s); const char* Hjelp(Slag s); // på engelsk, slik spilleren ser det

// ------------------------------------------------ der det vokser
struct Sted { Slag slag = Slag::Daddel; uint32_t kast = 0; int igjen = 0, vekst = 0; bool operator==(const Sted&) const = default; }; // kast velger ruten i feltet. vekst er dager mot den neste
std::vector<Sted> Stedene(uint32_t fro, int fx, int fy, const std::array<int, ALLE_BIOMER>& ruter); // ruter er hvor mange det er av hvert biom i feltet. Samme felt gir alltid de samme stedene
void NyMorgen(Sted& s, bool vinter);

// ------------------------------------------------ der det ligger
struct Kasse { Slag slag = Slag::Daddel; int antall = 0, igjen = 0; bool saltet = false; int hos = -1; bool operator==(const Kasse&) const = default; }; // igjen er dager før det råtner. hos er den som bærer det hjem, og da kan ingen andre bruke det
struct Bod
{
	std::vector<Kasse> kasser; long long laget[SLAG] = {}, spist[SLAG] = {}, brukt[SLAG] = {}, raatnet[SLAG] = {};
	int Antall(Slag s) const; int Alt() const; bool Stemmer() const; // alt som finnes, og om regnskapet går opp
	int Inne(Slag s) const; int Baerer(int id) const; // det som er hjemme, og det én bærer
	std::string Lever(int id);                   // hen er hjemme. Gir det hen hadde med, på engelsk
	void Mist(int id);                           // det blir liggende der ute, og føres som råtnet
	bool operator==(const Bod&) const = default;
};
int Plukk(Sted& s, Bod& b, int antall, int hos = -1); // gir hvor mange det ble
enum class Til : int { Spist, Brukt };
int Ta(Bod& b, Slag s, int antall, Til til);     // det som råtner først, går først. Gir hvor mange det ble
int Salt(Bod& b, Slag s, int antall);            // det ferskeste saltes. Bruker én salt for hver SALTER, og gir hvor mange som ble saltet
int NyMorgen(Bod& b);                            // gir hvor mange som råtnet

void Skriv(std::ostream& o, const Sted& s); bool Les(std::istream& i, Sted& s);
void Skriv(std::ostream& o, const Bod& b); bool Les(std::istream& i, Bod& b);
}
