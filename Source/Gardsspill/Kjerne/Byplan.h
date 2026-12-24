#pragma once
// Hvor hus, jorder og folk i en annen by står. Regnes ut av byen hver gang og lagres aldri: samme by gir alltid samme gater, og et hus som er bygget, flytter seg ikke når byen vokser.
// Byen har en hovedgate nord og sør og tverrgater med tomter på nordsiden, så det alltid går en fri vei fra dør til dør. Kjenner verken Bygd eller Unreal.
// Rutene regnes som i Nabo.h, fra hjørnet av startområdet. Gir bare det skjermen trenger, og endrer ingenting i Verden.
#include "Ferdsel.h"
#include "Nabo.h"
#include <functional>

namespace gard::byplan
{
using nabo::Innbygger;
using Fri = std::function<bool(int, int)>;       // om det er tørt land der. Trær og stein teller ikke, for byen har ryddet dem. Må gi samme svar hver gang

constexpr int GATE = 8, TOMT = 8, RADER = 5, TOMTER = 4; // ruter mellom gatene, bredden på en tomt, gater nord og sør for torget, og tomter på hver side av hovedgaten
constexpr int TAKT = 5;                          // tikk per rute når de går

enum class Slag : int { Baal, Lager, Hus, Ruin, Aaker, Taarn, Grav, Skilt, Antall };
struct Sted { Slag slag = Slag::Hus; int x = 0, y = 0, b = 1, h = 1; int gate = 0, dor = 0; uint32_t fro = 0; int nr = 0; }; // gate er ruten foran, og dor er x-en man går inn fra. nr teller for hvert slag

// Delene huset settes sammen av, med navnene fra Verktoy/husdeler.js
struct Husstil { const char* vegg = "tommer"; const char* tak = "rod"; const char* dor = "gront"; bool hoyre = false, venstre = false, etasje = false, blomster = false, lykt = false; };

// Det planen lages av. Det første er byen slik den er, og skal bare brukes når noen ser den. Det andre er slik spilleren husker den
struct Grunnlag { int x = 0, y = 0; uint32_t fro = 0; Biom biom = Biom::Skog; int hus = 0, folk = 0, alder = 0 /* år siden den ble grunnlagt */; bool lever = false, taarn = false; };
Grunnlag Fra(const nabo::By& b, int dag);
Grunnlag Fra(const nabo::By& b, const nabo::Vet& k, int dag);

struct Plan
{
	Grunnlag av; std::vector<Sted> steder;       // sortert etter y, så det bakerste tegnes først
	int hus = 0;                                 // så mange som fikk plass
	int x0 = 0, y0 = 0, x1 = 0, y1 = 0;          // rammen rundt alt, med en rute luft
	struct Rad { bool fri = false; int fra = 0, til = 0; }; Rad rader[2 * RADER + 1]; // hvor langt hver tverrgate går, regnet fra hovedgaten
	const Sted* Finn(Slag s, int nr) const { for (const Sted& q : steder) if (q.slag == s && q.nr == nr) return &q; return nullptr; }
	bool Ryddet(int rx, int ry) const;           // her skal det ikke stå trær eller stein
	bool Gate(int rx, int ry) const;             // tråkket jord
};
Plan Lag(const Grunnlag& g, const Fri& fri);
Husstil Stil(const Sted& s, Biom biom);
struct Bit { std::string navn; double x = 0, y = 0; bool speil = false; }; // et bilde på arket, regnet fra husets fotpunkt før skalering
std::vector<Bit> Husbiter(const Husstil& h, bool lys, bool vinter); // bakerst først, som deler() i Verktoy/husdeler.js. lys er lys i vinduene. Dørpunktet er Sted::dor + 1
struct Flekk { int x = 0, y = 0, b = 0, h = 0, tone = 0; };  // i piksler fra hjørnet av ruten, som er 32 bred. tone er 0 jord, 1 lys og 2 mørk
std::vector<Flekk> Sti(const Plan& p, int rx, int ry); // tråkket i en rute der Gate er sann, med ujevne kanter mot gresset

enum class Gjor : int { Inne, Gaar, Staar, Prater, Sitter, Dyrker, Hogger, Baerer, Leker, Vakt, Sover, Ligger /* såret, uten hjelp */, Baare /* såret, og noen steller dem */, Antall };
constexpr bool Ligger(Gjor g) { return g == Gjor::Sover || g == Gjor::Ligger || g == Gjor::Baare; }
struct Figur { Innbygger hvem; double x = 0, y = 0; Gjor gjor = Gjor::Inne; bool mot = false /* ser mot venstre */; }; // x og y er føttene, i ruter
// Hvor alle er på dette tikket av døgnet. Den som er inne, er med i listen, men skal ikke tegnes
std::vector<Figur> Folk(const Plan& p, const nabo::Folkeflokk& folk, int dag, int tikk, bool vinter);

// Handelsfolk og andre på besøk: de slår leir ved x, y og blir stående til de går. x og y i Leir er vogna
struct Leir { double x = 0, y = 0; std::vector<Figur> folk; };
Leir Besok(const nabo::Flokk& f, int x, int y, const Fri& fri);
std::vector<Figur> Rekke(const nabo::Flokk& f, const std::function<ferdsel::Punkt(double)>& ved, const Fri& vann, const Fri& stengt); // en flokk på vei: to og to, med den første foran. ved er midten av ruten et stykke bak den første, og ingen settes ut i vannet
}
