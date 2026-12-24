#pragma once
// Husutbygging: et lite hus som er ferdig fra begynnelsen, og som får rom, etasje og bedre vegger. Vær og vinter sliter på det, og det må repareres.
// Kjenner ikke bygda: tar inn enkle verdier og sier hva arbeidet koster, hvor det skal stå, og hva huset gir dem som bor der. Varene ligger hos bygda, og føres som brukt når Bygg gir true.
#include "Person.h"

namespace gard::husbygg
{
enum class Del : int { Ingen, RomHoyre, RomVenstre, Etasje, Puss, Stein, Reparasjon, Antall }; // det som bygges. Nye legges alltid til sist, for tallene lagres
enum class Vegg : int { Tommer, Puss, Stein, Antall };
enum class Tak : int { Rod, Bla, Gronn, Gul, Lilla, Rosa, Brun, Antall };
enum class Dor : int { Gront, Rod, Gul, Lilla, Bla, Hvit, Brun, Antall }; // nye legges til sist, også her
enum Pynt : int { BLOMSTER = 1, VIMPLER = 2, LYKT = 4, ALL_PYNT = 7 };

// ------------------------------------------------ tallene
constexpr int HUS_VED = 30, HUS_STEIN = 10, ARBEID_HUS = 100000; // et nytt, lite hus. Arbeid telles som i Tall.h: 100 poeng i tikket for en vanlig person, altså 450000 på en hel dag
constexpr int ARBEID_HUS_07 = 200000, ARBEID_ROM_07 = 400000, ARBEID_ETASJE_07 = 600000; // slik var de i 0.7. Senkes et tall igjen, må lagringer med mer arbeid igjen fortsatt åpnes
constexpr int ROM_VED = 20, ROM_STEIN = 8, ARBEID_ROM = 160000;
constexpr int ETASJE_VED = 30, ETASJE_STEIN = 12, ARBEID_ETASJE = 240000; // med mer enn dette rakk ikke bygda senger til nye folk, og den sto på fire til dag seks
constexpr int VEGG_VED[] = {0, 8, 6}, VEGG_STEIN[] = {0, 10, 40}, ARBEID_VEGG[] = {0, 200000, 400000}; // andre vegger enn tømmer på et lite hus, også i det som bygges til senere. Et større hus trenger mer, se Storrelse
constexpr int STOR_ROM = 50, STOR_ETASJE = 70;  // hvor mye større huset blir, i prosent av et lite
constexpr int SENGER = 2, SENGER_GAMMELT = tall::SENGER, SENGER_ROM = 2, SENGER_ETASJE = 2; // hus fra før utbyggingen beholder sengene sine
constexpr int ROM_B = 2, HUS_B = 4, HUS_H = 3;  // ruter
constexpr int VED = 12, VED_GAMMELT = tall::VED_HUS, VED_ROM = 3, VED_ETASJE = 3; // per vinternatt. Flere under samme tak bruker mindre hver
constexpr int VEGG_VARME[] = {100, 90, 75};     // prosent av veden
constexpr int TREKK[] = {100, 112, 135};        // prosent ved når huset er helt, slitt og lekk
constexpr int HELT = 1000, SLITT = 400, LEKK = 750; // slitasjen går fra 0 til HELT
constexpr int SLIT[] = {45, 36, 22};            // om dagen for hver vegg. Et tømmerhus blir slitt på tre årstider, og et av stein på litt over ett år
constexpr int SLIT_VINTER = 200, SLIT_TOMT = 150, SLIT_UVAER = 40; // prosent om vinteren og når ingen bor der, og det en storm legger til
constexpr int REP_VARER = 18, REP_ARBEID = 600000; // det det koster å sette i stand et lite hus som er slitt helt ned. Er det mindre slitt, koster det tilsvarende mindre
constexpr int BYGGERE = 4, FELLES = 10;         // så mange får plass, og prosent hver av dem taper for hver ekstra
constexpr int NYTT_DAGER = person::AAR / 3;     // så lenge gleder de som bor der, seg over noe nytt

// ------------------------------------------------ huset
struct Hus                                       // alt dette må lagres
{
	Vegg vegg = Vegg::Tommer; bool hoyre = false, venstre = false, etasje = false;
	bool gammelt = false;                        // fra før husene kunne bygges ut: fire senger i det lille huset
	int slitt = 0;                               // 0 er nytt
	Tak tak = Tak::Rod; Dor dor = Dor::Gront; int pynt = 0; bool speilvendt = false; // bare utseende, og koster ingenting
	Del bygger = Del::Ingen; int igjen = 0, fra = 0; // det som er i gang, arbeid igjen, og hvor slitt huset var da en reparasjon ble bestilt
	int nytt = -NYTT_DAGER; Del siste = Del::Ingen; // dagen noe nytt ble ferdig, og hva det var
	bool operator==(const Hus&) const = default;
};
Hus Nytt(uint32_t slump);                        // et lite hus med tilfeldig takfarge, noen ganger speilvendt
Hus Gammelt();                                   // et hus fra en gammel lagring, slik det så ut da

int Senger(const Hus& h);
int Storrelse(const Hus& h);                     // prosent av et lite hus
int VedPerNatt(const Hus& h);                    // aldri mindre enn 1
enum class Stand : int { Helt, Slitt, Lekk };
Stand Standen(const Hus& h);
std::vector<person::Grunn> Trivsel(const Hus& h, int bor, int dag); // legges til dem fra person::Grunner før person::Humor

// ------------------------------------------------ å bygge
struct Kost { int ved = 0, stein = 0, arbeid = 0; bool operator==(const Kost&) const = default; };
struct Rute { int x = 0, y = 0, b = 0, h = 0; }; // b er 0 når det ikke trengs mer plass på bakken
enum class Feil : int { Ingen, Finnes, Opptatt, IkkeSlitt, IngenPlass, Stenger /* de to siste sier bygda */, Antall };
Kost Koster(const Hus& h, Del d);
Feil Hindring(const Hus& h, Del d);              // om huset kan få delen. Om det er plass på bakken, sjekker bygda med Plass
Rute Plass(const Hus& h, Del d, int x, int y);   // rutene delen trenger. x og y er hjørnet til hele huset slik det står nå. Bygda må ta plassen med en gang arbeidet bestilles, som for en tomt, og sjekke at ingen blir stengt inne
Rute Grunn(const Hus& h, int x, int y);          // hele huset. x og y er hjørnet til det lille huset i midten
bool Start(Hus& h, Del d);                       // false når det ikke går an. Varene må bæres dit før noen begynner, se Koster(h, h.bygger)
bool Stans(Hus& h);                              // spilleren ombestemte seg. Varene som er kommet, må bygda legge tilbake
int Fart(int byggere);                           // prosent for hver av dem
bool Bygg(Hus& h, int poeng, int dag);           // true når delen ble ferdig nå
Del Raad(const Hus& h, int bor, int venter, bool hoyre, bool venstre); // det huset trenger mest: reparasjon, eller plass til dem som bor der og barna de venter. hoyre og venstre sier om det er plass til et rom der

// Én gang hver morgen. Gir true når huset nettopp ble slitt eller lekk, så spilleren kan få vite det
bool NyDag(Hus& h, bool vinter, bool uvaer, bool bebodd);

void Skriv(std::ostream& o, const Hus& h); bool Les(std::istream& i, Hus& h, bool fra07 = false); // fra07: lagret av 0.7, da arbeidet tok lengre tid. Like stor del er gjort etterpå

// ------------------------------------------------ tekst spilleren ser
const char* Tekst(Del d);                        // «Add room»
const char* Tekst(Feil f);
const char* Tekst(Stand s);
}
