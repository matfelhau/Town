#pragma once
// Farene i de fire landene langt ute: tørst og sandstorm i ørkenen, slanger og mygg i regnskogen, geysirer i kildelandet, og tørst og blendende lys på saltsletta.
// Kjenner ikke bygda. Ørkenen og regnskogen er koblet inn i Villmarken.cpp, og kildelandet og saltsletta ikke ennå. Alt som er farlig, varsler først: stormen dagen før, geysiren rumler, og ingen dør uten å ha vært kritisk i minst ett helt døgn.
// Folk passer på seg selv: Snu sier når det er på tide å gå hjem, og den som følger det, tørster aldri i hjel.
#include "Kart.h"
#include "Tall.h"
#include <iosfwd>
#include <string>

namespace gard::villfare
{
constexpr int DEL = DOGN / 12;                  // tikk mellom hver gang tørsten regnes. Tolv i døgnet
constexpr int FULLT = 100;                      // vannet en person har med seg og i seg
constexpr int DRIKKER = 4;                      // vann på én DEL i vanlig land. Dobbelt i varmen, og mer i sandstorm
constexpr int TORST = 45, SVIMMEL = 20;         // under dette merkes det
constexpr int UTTORKET = 12;                    // DEL på rad helt uten vann før noen kan dø. Et helt døgn
constexpr int STORMCELLE = 6;                   // felt hver vei som har den samme stormen
constexpr int STORMFARE = 9;                    // prosent av dagene
constexpr int BITT = 6;                         // prosent sjanse på en vanlig tur i regnskogen for den som ikke kjenner den
constexpr int MYGG = 10;                        // prosent sjanse for feber etter en natt ute i regnskogen
constexpr int KRITISK = 80, FULLGIFT = 100;     // giften
constexpr int BRENT_DAGER = 3;
constexpr int GEYSIR_VIDDE = 2;                 // ruter unna man må stå for å være trygg
constexpr int GEYSIR_RUMLER = 50, GEYSIR_SPRUTER = 60; // tikk

// ------------------------------------------------ været og landet. Regnes ut av tallet til verdenen, så ingenting av dette lagres
bool Hett(Biom b, bool vinter, bool natt);
bool Storm(uint32_t fro, int fx, int fy, int dag);  // sandstorm i dette feltet, hvis det er ørken der. Aldri to dager på rad
inline bool Varsel(uint32_t fro, int fx, int fy, int dag) { return Storm(fro, fx, fy, dag + 1); }
enum class Geysir : int { Rolig, Rumler, Spruter };
int Utbrudd(uint32_t fro, int x, int y, long long tikk); // tikk siden den begynte å sprute, eller så mange under null til neste gang
Geysir Geysiren(uint32_t fro, int x, int y, long long tikk); // alltid Rumler rett før Spruter
enum class Kildestein : int { Terrasse, Svovel, Basseng, Geysir }; // det et berg i kildelandet er. x og y er i startkartets egne tall, så det aldri endrer seg
Kildestein Steinen(uint32_t fro, int x, int y);
int Syn(Biom b, bool storm, int klokke, bool vinter); // prosent av vanlig syn. klokke er 0 ved soloppgang og 100 ved solnedgang

// ------------------------------------------------ kroppen
struct Kropp
{
	int vann = FULLT, tomt = 0;                  // og hvor mange DEL på rad det har vært tomt
	int gift = 0, full = 0;                      // 0 er ikke bitt, og morgener på rad med full gift
	int brent = 0;                               // dager igjen
	bool operator==(const Kropp&) const = default;
};
struct Ute { Biom biom = Biom::Skog; bool vinter = false, natt = false, storm = false, ly = false, arbeider = false, gammel = false; };
int Forbruk(const Ute& u);                       // vann på én DEL
void Gaa(Kropp& k, const Ute& u);                // én DEL er gått
void Drikk(Kropp& k, int vann = FULLT);          // ved ferskt vann eller hjemme. Vannet i kildelandet og på saltsletta kan ikke drikkes
bool Drikkelig(Biom b);
bool Snu(const Kropp& k, const Ute& u, int tikkHjem); // må gå nå for å rekke fram med vann igjen

int Bittfare(Biom b, bool vinter, bool kjent);   // prosent om dagen. kjent: boken om regnskogen er full, så bygda vet hvor slangene er
int Myggfare(Biom b, bool vinter, bool ute, bool roek); // prosent om natten. Den som blir stukket, får feberen i Sykdom.h
void Bit(Kropp& k); void Brenn(Kropp& k);

enum class Trinn : int { Frisk, Plaget, Daarlig, Kritisk };
Trinn Torsten(const Kropp& k); Trinn Giften(const Kropp& k); Trinn Verst(const Kropp& k);
int Fart(const Kropp& k, bool storm);            // prosent for den som går eller arbeider ute

// ------------------------------------------------ om morgenen
struct En { int id = 0; Kropp* kropp = nullptr; bool barn = false, gammel = false, hvilte = false, plante = false; }; // plante: fikk en legeplante, som bygda har ført som brukt
enum class Av : int { Ingen, Torst, Gift };
struct Morgen { struct Nytt { int id = 0; Trinn trinn = Trinn::Frisk; }; std::vector<Nytt> gift; int dod = -1; Av av = Av::Ingen; };
Morgen NyMorgen(std::vector<En>& alle, bool dodAlt); // høyst én dør, og aldri når det bare er tall::MINST_FOLK voksne igjen

void Skriv(std::ostream& o, const Kropp& k); bool Les(std::istream& i, Kropp& k);

// Tekst spilleren ser
std::string Tekst(const std::string& navn, const Kropp& k); // det som plager mest nå, eller tomt
const char* Stormvarsel(); const char* Raad(Av av);
}
