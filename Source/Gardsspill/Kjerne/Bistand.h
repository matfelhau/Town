#pragma once
// Allierte som ber oss om hjelp. En by som er alliert med bygda og vet at en nabo samler folk, sender en løper hit og venter noen dager på svar.
// Folk her bestemmer selv, hver for seg, og spilleren kan bare påvirke dem med tegn. De som vil, går dit (Aerend::Vern), slåss sammen med dem og kommer hjem igjen. Slaget står i Nabo.cpp.
// Går ingen, stoler de mindre på oss, og svikter vi dem igjen, er alliansen over. Hvordan det gikk, får bygda vite når noen har vært der.
// Reglene her kjenner ikke Bygd. Koblingen står nederst i Bistand.cpp. Ingenting er tilfeldig utenom selve slaget.
#include "Allianse.h"

namespace gard::bistand
{
using nabo::AAR;

// Tallene er ikke godkjent av Mathias ennå
constexpr int VENTER = 2;                       // dager løperen venter på svar
constexpr int HVILER = AAR;                     // dager før den samme byen kan spørre på nytt
constexpr int SJANSE = 25;                      // prosent hver morgen for at en alliert med en farlig nabo blir truet
constexpr int LANGT = 3;                        // dager. De spør ikke noen som bor lenger unna
constexpr int MINST = 5;                        // eller en bygd med færre voksne
constexpr int MEST = 4;                         // så mange går på det meste, og aldri flere enn halvparten av de voksne
constexpr int MINST_TO = 2;                     // ingen går alene
constexpr int SKUFFET = 15;                     // tillit et nei koster
constexpr int NEI = 2, HUSKES = 3 * AAR;        // så mange nei innen så mange dager, og alliansen er over
constexpr int GLEMT = AAR;                      // dager før en sak bygda aldri får høre slutten på, legges bort
constexpr int SAARSKADE = 40;                   // liv en såret kommer hjem uten

enum class Svaret : int { Venter, Ja, Nei, Truet /* vi har fienden på vei hit selv, og det forstår de */, Antall };
struct Bonn // en by som har bedt om hjelp
{
	int by = -1, mot = -1, dag = 0, frist = 0 /* siste dagen de venter */, angrep = 0 /* dagen de andre er framme hos dem */; Svaret svar = Svaret::Venter; int flokk = -1; // dem herfra som gikk
	bool dratt = false /* angriperne har gått, eller ga opp */, slaatt = false; int slagdag = 0, doede = 0, skadde = 0 /* våre */, brent = 0; bool holdt = false; // holdt: byen slo dem tilbake. Skjermen skal ikke vise noe av dette før det er kjent
	bool operator==(const Bonn&) const = default;
};
struct Nei { int by = 0, dag = 0; bool operator==(const Nei&) const = default; };
struct Bok                                      // det bygda må lagre
{
	std::vector<Bonn> l; std::map<int, int> spurt; /* dagen en by sist spurte */ std::vector<Nei> nei;
	bool Tom() const { return l.empty() && spurt.empty() && nei.empty(); }
	bool operator==(const Bok&) const = default;
};

struct Nytt { enum Slag : int { Spor, Gikk, Ingen /* ville gå */, Opptatt, Hjemme, Hort /* hvordan det gikk uten oss */ } slag = Spor; Bonn b; int dag = 0; std::vector<std::string> navn; /* de som gikk */ };

const Bonn* Ventende(const Bok& b);              // den som venter på svar. Aldri mer enn én om gangen
const Bonn* Flokken(const Bok& b, int flokk);    // saken en flokk herfra har gått for
int Neiene(const Bok& b, int by, int dag);       // så mange nei de husker
bool Truet(const nabo::Verden& v);               // noen er på vei hit, eller har krevd noe av bygda, så ingen kan gå

std::vector<Nytt> NyMorgen(Bok& b, const allianse::Allianser& a, nabo::Verden& v, const nabo::Bygda& vi); // etter allianse::NyMorgen: sender angriperne, spør om hjelp, og forteller det bygda har fått vite
void Slaget(Bok& b, const nabo::Nyhet& n);       // Nyhet::Hosdem
void Gikk(Bok& b, int flokk);                    // den som ventet, får folk
std::vector<allianse::Nytt> Sviktet(Bok& b, allianse::Allianser& a, nabo::Verden& v, int dag, Svaret hvorfor); // den som ventet, får ingen. Gir beskjeden når det var slutten på alliansen
Nytt Hjemme(Bok& b, int flokk, int dag);         // de er hjemme igjen, og saken er over

void Skriv(std::ostream& o, const Bok& b); bool Les(std::istream& i, Bok& b, int byer);
std::string Tekst(const nabo::Verden& v, const Nytt& n); // spilltekst
nabo::Nyhet::Slag Slaget(const Nytt& n);         // hva slags beskjed det blir
}
