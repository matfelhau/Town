#pragma once
// Lager hele mennesker ut fra et tall: navn, alder, utseende, stil, personlighet, ferdigheter, yrke og litt bakgrunn. Til startfolk, innflyttere, fremmede og folk i andre byer.
// Barn som fødes i bygda, lages ikke her. De arver, med Nyfodt under. Samme verdier og samme tall gir alltid samme menneske, så ingen trenger å lagres før de er i bygda.
#include "Katalog.h"
#include "Kart.h"
#include "Person.h"
#include "Utseende.h"
#include <cstdint>
#include <string>
#include <vector>

namespace gard::folkelag
{
using katalog::Katalog; using person::Fag;

constexpr int VOKSEN = 12, GAMMEL = 72;        // dager, som i Familie.h
constexpr int NYBEGYNNER = 1200, FAGLART = 7000; // ferdigheten i eget yrke når man blir voksen, og det nærmeste en gammel en kommer. Ingen kommer hit som mester

// Et sted folk kommer fra. De derfra ligner litt på hverandre, har ofte samme slags navn og går i klær som passer landskapet
struct Hjem { uint32_t fro = 0; Biom biom = Biom::Skog; bool operator==(const Hjem&) const = default; };

struct Menneske
{
	std::string navn; bool kvinne = false; int alder = 0;
	utseende::Utseende utseende; person::Person person;
	Fag yrke = Fag::Ingen;                       // det en voksen kan best. Barn har ikke yrke, men det de blir, er bestemt
	std::string bakgrunn;                        // engelsk, to eller tre korte setninger
	Hjem hjem;
	int partner = -1, mor = -1, far = -1;        // plassen i listen fra Husstand og Startfolk, eller -1
	bool Barn() const { return alder < VOKSEN; } bool Gammel() const { return alder >= GAMMEL; }
	bool operator==(const Menneske&) const = default;
};
using Navneliste = std::vector<std::string>;     // navn som er i bruk

Menneske Lag(const Katalog& k, uint32_t fro, const Hjem& hjem, int alder, const Navneliste& tatt = {});
// Innbygger nummer nr i en by. Er den samme hele livet: navn, ansikt og farger følger med fra barn til gammel. De første i en by har alle ulike navn
Menneske Innbygger(const Katalog& k, const Hjem& by, int nr, int alder);
// En familie: ett eller to voksne først, så barna deres, eldste først. Barna ligner på foreldrene. Et par er aldri i slekt
std::vector<Menneske> Husstand(const Katalog& k, uint32_t fro, const Hjem& hjem, int voksne, int barn, const Navneliste& tatt = {});
// De første i en ny bygd: unge voksne fra hvert sitt sted, like mange av hvert kjønn, som kan ulike ting og passer til jobbene som finnes fra starten
std::vector<Menneske> Startfolk(const Katalog& k, uint32_t fro, int antall);
// Et barn født i bygda. Arver utseende og personlighet, og får et navn ingen har
Menneske Nyfodt(const Katalog& k, const Menneske& mor, const Menneske& far, uint32_t slump, const Navneliste& tatt);

// Teksten om hvem noen er: hvor de kommer fra, hva de lærte der, og hvorfor de kom. Høyst tre setninger. biom er HER for den som er født i bygda. Regnes ut når den trengs, så nye tekster i folk.txt også gjelder dem som finnes
constexpr int HER = -1;
std::string Bakgrunn(const Katalog& k, const person::Person& p, Fag yrke, int biom, bool barn, uint32_t fro, const std::string& by = "", const std::string& grunn = ""); // by er navnet på byen personen kommer fra, når den finnes på kartet, og grunn setningen om hvorfor, når vi vet det
std::string Stilen(const Katalog& k, const person::Person& p, Biom biom, uint32_t fro, int bystil = -1); // klesstilen følger personligheten og landskapet. bystil er stilen som er vanligst på stedet
std::string LedigNavn(const Katalog& k, bool kvinne, const Hjem& hjem, uint32_t fro, const Navneliste& tatt);
utseende::Kledning Klaer(const Menneske& m, Fag jobb, bool vinter, const std::string& rolle = "", int merke = -1); // rolle og merke er som i Kledning
int Merke(const Katalog& k, const Hjem& hjem);   // Toy. Fargen til stedet, som mange der går i, og som krigerne bærer
int Merke(const Katalog& k, const Hjem& hjem, const std::vector<int>& opptatt); // det samme, men en farge ingen av de opptatte har så lenge det finnes en. Bygda til spilleren står alltid først blant de opptatte
// Klærne til en som er på reise, på flukt eller i kamp, i fargen til byen. Regn dem ut én gang og ta vare på dem
drakt::Drakt Reisedrakt(const Katalog& k, const Menneske& m, int merke, bool vinter, bool flykter = false);
drakt::Drakt Slagdrakt(const Katalog& k, const Menneske& m, int merke, bool vinter, int vil, bool forer = false); // vil er som i herjing::Kar. Våpen, skjold og fane tegnes utenpå. Barn og gamle får sine vanlige klær
void Likne(const Katalog& k, Menneske& barn, const Menneske& forbilde, uint32_t fro); // barnet kler seg som en det ser opp til: samme stil, og oftest en av fargene
}
