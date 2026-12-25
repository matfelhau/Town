#pragma once
// Hvordan folk ser ut: hud, hår og øyne som arves fra begge foreldrene, frisyre, og klærne de har på seg i jobben de har og årstiden det er.
// Hvilke deler som finnes og hva som passer sammen, står i folk.txt (Katalog). Her er bare reglene for arv og påkledning.
// Kjenner ikke bygda: tar inn enkle verdier og et tilfeldig tall, og gir svar. Samme verdier og samme tall gir alltid samme svar.
#include "Drakt.h"
#include "Katalog.h"
#include <functional>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::utseende
{
using katalog::Katalog;
enum class Ansikt : int { Form, Oye, Bryn, Nese, Munn, Antall };
constexpr int ANSIKT = int(Ansikt::Antall);

// Hvert trekk har to anlegg, ett fra hver forelder. Det er anleggene som arves, ikke det man ser, så et trekk kan hoppe over et ledd
struct Gener
{
	int hud[2] = {};      // 0 lysest til 100 mørkest. Huden er midt mellom de to
	int haar[2] = {};     // 0 lyst, 1 blondt, 2 brunt, 3 svart. Det mørkeste bestemmer mest
	int rod[2] = {};      // 1 er rødt. Synes bare når man har fått det fra begge
	int oye[2] = {};      // 0 blå, 1 grå, 2 grønn, 3 nøttebrun, 4 brun, 5 mørkebrun. Det mørkeste synes
	int krus[2] = {};     // 0 rett, 1 bølget, 2 krøllete, 3 tett krus. Håret er midt mellom
	int fregner[2] = {};
	int foflekk[2] = {}, smilehull[2] = {}; // synes bare når man har fått det fra begge
	int kropp[2] = {50, 50}; // 0 slank til 100 bred. Kroppen er midt mellom, som huden
	int ansikt[ANSIKT][2] = {}; // nummeret på delen. Den første synes, og den andre kan komme fram hos barna
	bool operator==(const Gener&) const = default;
};

struct Utseende
{
	Gener g;
	std::string fast;     // figuren til en av de 24 fra gamle lagringer, som har sine egne klær og frisyrer. Tomt for alle andre
	std::string stil;     // stilen i folk.txt. Tomt eller ukjent: en stil ut fra fro
	int farge = 0, farge2 = 1; // Toy. Yndlingsfargene, som følger personen hele livet
	uint32_t fro = 0;     // bestemmer frisyre og klær innenfor det som passer
	bool operator==(const Utseende&) const = default;
};

Utseende FraFigur(const Katalog& k, const std::string& figur, const std::string& navn); // de 24 har samme hud, hår, øyne og klær som før. Ukjente får et utseende ut fra navnet
Utseende Fremmed(const Katalog& k, uint32_t slump, const katalog::Opphav* o = nullptr); // en ny person der hud, hår og øyne passer sammen
Utseende NyttBarn(const Katalog& k, const Utseende& mor, const Utseende& far, uint32_t slump);

// Det man ser
int Hud(const Gener& g);
drakt::Haarfarge Haar(const Gener& g);
int Oye(const Gener& g);                         // 0 til 5, som i Gener
uint32_t Iris(const Gener& g);
int Krus(const Gener& g);
bool Fregner(const Gener& g);
int Kropp(const Gener& g);                       // 0 til 100
int Del(const Utseende& u, Ansikt a, const Katalog& k); // hvilken nese, og så videre

// Klærne. Arbeidstøyet tas utenpå personens egne klær, og alle får varme klær når det er kaldt
struct Kledning { bool kvinne = false, barn = false, gammel = false; int fag = 0; /* person::Fag, som Jobb */ bool vinter = false; std::string rolle; /* navn på en rolle i folk.txt, som doktor eller kriger. Går foran faget */ int merke = -1; /* Toy, fargen til bygda eller byen. -1: personens egen */ int alder = -1; /* dager. -1: ukjent, og da gjelder bare barn og gammel */ };
drakt::Drakt Kle(const Katalog& k, const Utseende& u, const Kledning& q);
int Likhet(const drakt::Drakt& a, const drakt::Drakt& b); // hvor like to ser ut. Høyere er likere
// Folk fra gamle lagringer: utkast(n) er ulike mulige utgaver av personen, og den som ligner mest på det gamle bildet, vinner. Uendret når figuren er ukjent
void Gjenkjenn(const Katalog& k, Utseende& u, const std::string& figur, const Kledning& q, const std::function<Utseende(uint32_t)>& utkast);

// tekst spilleren ser
const char* Haarnavn(const Gener& g, bool gammel); // "Red hair"
const char* Oyenavn(const Gener& g);               // "Green eyes"

void Skriv(std::ostream& o, const Utseende& u);
bool Les(std::istream& i, Utseende& u);          // false når noe er galt
}
