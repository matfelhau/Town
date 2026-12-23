#pragma once
// Hvordan folk ser ut: hud, hår og øyne som arves fra begge foreldrene, frisyre, og klærne de har på seg i jobben de har og årstiden det er.
// Kjenner ikke bygda: tar inn enkle verdier og et tilfeldig tall, og gir svar. Samme verdier og samme tall gir alltid samme svar.
#include "Drakt.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::utseende
{
// Hvert trekk har to anlegg, ett fra hver forelder. Det er anleggene som arves, ikke det man ser, så et trekk kan hoppe over et ledd
struct Gener
{
	int hud[2] = {};      // 0 lysest til 100 mørkest. Huden er midt mellom de to
	int haar[2] = {};     // 0 lyst, 1 blondt, 2 brunt, 3 svart. Det mørkeste bestemmer mest
	int rod[2] = {};      // 1 er rødt. Synes bare når man har fått det fra begge
	int oye[2] = {};      // 0 blå, 1 grå, 2 grønn, 3 nøttebrun, 4 brun, 5 mørkebrun. Det mørkeste synes
	int krus[2] = {};     // 0 rett, 1 bølget, 2 krøllete, 3 tett krus. Håret er midt mellom
	int fregner[2] = {};
	bool operator==(const Gener&) const = default;
};

struct Utseende
{
	Gener g;
	int fast = -1;        // nummeret i Voksne() for de 24, som har sine egne klær og frisyrer. -1 for alle andre
	bool bred = false;    // kraftig bygd
	int farge = 0, farge2 = 1; // Toy. Yndlingsfargene, som følger personen hele livet
	uint32_t stil = 0;    // bestemmer frisyre og klær innenfor det som passer
	bool operator==(const Utseende&) const = default;
};

Utseende FraFigur(const std::string& figur, const std::string& navn); // de 24 ser ut som før. Ukjente får et utseende ut fra navnet
Utseende Fremmed(uint32_t slump);                                      // en ny voksen der hud, hår og øyne passer sammen
Utseende NyttBarn(const Utseende& mor, const Utseende& far, uint32_t slump);

// Det man ser
int Hud(const Gener& g);
drakt::Haarfarge Haar(const Gener& g);
int Oye(const Gener& g);                         // 0 til 5, som i Gener
uint32_t Iris(const Gener& g);
int Krus(const Gener& g);
bool Fregner(const Gener& g);

// Klærne. Arbeidstøyet tas utenpå personens egne klær, og alle får varme klær når det er kaldt
struct Kledning { bool kvinne = false, barn = false, gammel = false; int fag = 0; /* person::Fag, som Jobb */ bool vinter = false; };
drakt::Drakt Kle(const Utseende& u, const Kledning& k);

// tekst spilleren ser
const char* Haarnavn(const Gener& g, bool gammel); // "Red hair"
const char* Oyenavn(const Gener& g);               // "Green eyes"

void Skriv(std::ostream& o, const Utseende& u);
bool Les(std::istream& i, Utseende& u);          // false når noe er galt
}
