#pragma once
// Folk samler støtte: den som vil ha en endring, går fra dør til dør med en stokk og ber om merker. Har en tredel satt merket sitt, må lederen svare. Den som er imot, kan gå samme runde med sin egen stokk.
// Kjenner ikke Bygd. Bygda sier fra når den som samler, har snakket med noen (Besok), og gjør det som står i Dagen. Hva folk mener og hvem som bestemmer, står i Styre.
#include "Styre.h"

namespace gard::stotte
{
using styre::Borger; using styre::Byen; using Styret = styre::Tilstand;

constexpr int MINST_FOLK = 10;                  // voksne før noen trenger en stokk. I en liten leir snakker alle sammen likevel
constexpr int VILJE = 6, MOTVILJE = 25, BEGYNNER = 8; // så mye må noen ønske seg noe, så sterkt må noen være imot for å gå med sin egen stokk, og prosent om dagen for at den som vil det mest, begynner. Lav vilje, for vil halve byen det samme, tar styret det opp selv
constexpr int RUNDE = 10, LEVERES = 3, SVARER = 2; // dager på runden, dager før stokken kan leveres, så den som er imot, også rekker å gå, og dager lederen får på å svare
constexpr int PER_DAG = 2;                      // familier om dagen
constexpr int VENNETJENESTE = 25;               // en venn setter merket sitt så lenge hen ikke er mer imot enn dette
constexpr int MOTSTOKK = 50, JUKSER = 4, OPPDAGES = 60; // prosent: om dagen for at den som er mest imot, går samme runde, for at en ivrig venn setter to merker, og for at noen ser det
constexpr int TYNGDE = 60;                      // så mange prosent av merkene legges til det lederen selv synes
constexpr int HOLDER = styre::RO, MELLOM = person::AAR / 2; // dager lederen holder det hen gikk med på, og dager før noen lager en ny stokk

// Lovene kan få et slag her når de er koblet til bygda. Tallene lagres, så nye legges til sist
struct Sak { enum Slag : int { Ingen, Form, Leder, Valg, Antall } slag = Ingen; int hva = 0 /* styre::Form eller styre::Omraade */, valg = 0; bool operator==(const Sak&) const = default; };
struct Stokk
{
	int eier = -1; std::vector<int> merker, spurt; // merker er blant dem som er spurt
	int juks = -1, idag = 0;                    // den som satte to merker, og familier besøkt i dag
	int Merker() const { return int(merker.size()) + (juks >= 0); }
	bool operator==(const Stokk&) const = default;
};
struct Tilstand
{
	Sak sak; Stokk for_, mot; int fra = 0, svar = 0, slutt = -MELLOM; // dagen den begynte, dagen lederen må svare (0 før det er nok merker), og dagen den forrige var over
	int omraade = -1, valg = 0, holder = 0;     // det lederen gikk med på, og til hvilken dag
	bool operator==(const Tilstand&) const = default; bool Tom() const { return *this == Tilstand(); }
};
struct Hendelse
{
	enum Slag : int { Begynner, Motstokk /* a mot b */, Nok /* tall merker */, Juks /* c satte to */, Ja, Nei, Brent /* en høvding eller konge sa nei, og uroen vokser */, Mot /* b har flere merker enn a */, ForFaa, Antall } slag = Begynner;
	int a = -1, b = -1, c = -1, tall = 0; Sak sak;
};
struct Dagen { std::vector<Hendelse> hendt; std::vector<styre::Hendelse> styret; };

int Syn(const Sak& s, const Styret& t, const Borger& p, const Byen& b); // over 0 er for, under er imot
Stokk* Samler(Tilstand& t, int id); const Stokk* Samler(const Tilstand& t, int id); // stokken en går rundt med nå, eller nullptr
// Hvem hen skal til nå: en fra hver familie som ikke er spurt. hjem er huset til hver voksen, eller noe som er ulikt for hver uten hus
std::vector<int> Igjen(const Tilstand& t, int eier, const std::map<int, int>& hjem);
// Hen har snakket med en fra familien, og alle de voksne der svarer. sint er sant når de kranglet. Gir hvor mange nye merker det ble
int Besok(Tilstand& t, int eier, int hos, bool sint, const std::vector<Borger>& voksne, const std::map<int, int>& hjem, const Styret& styret, const Byen& b, uint32_t slump);
// Hver morgen, rett etter styre::Morgen. nytt er det som skjedde der
Dagen Morgen(Tilstand& t, Styret& styret, const std::vector<styre::Hendelse>& nytt, const std::vector<Borger>& voksne, const std::map<int, int>& hjem, const Byen& b, int dag, uint32_t slump);

std::string Tekst(const Sak& s); std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b); // engelsk
void Skriv(std::ostream& o, const Tilstand& t); bool Les(std::istream& i, Tilstand& t);
}
