#pragma once
// Ulver om natten: når de kommer, hvordan de lusker rundt lyset, tar mat som ligger mørkt, skremmer og biter, og hvordan vakter ser dem og jager dem. Kjenner ikke bygda.
// Bygda flytter folkene selv, og forteller hvert tikk hvor de er. Modulen flytter bare ulvene, og sier hva de gjorde.
// En ulv går aldri på en rute med lys. De går aldri løs på barn, dreper høyst én hver natt, og den første natten tar de bare mat.
#include "Tall.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::ulv
{
// ------------------------------------------------ når de kommer
constexpr int AAR = 4 * tall::AARSDAGER;        // dager
constexpr int TIDLIGST = tall::AARSDAGER * 2;   // dagen i det første året da det kan skje for første gang
constexpr int MINST_BYGD = 4;                   // så mange folk må bo der
constexpr int HVILE = 2;                        // minst så mange dager mellom to netter med ulver
constexpr int SJANSE = 20, SJANSE_VINTER = 50;  // prosent hver natt etter det
constexpr int BESTAND = 8, FLEST = 6;           // ulver i skogene rundt, og så mange kommer høyst sammen
constexpr int NY_ULV = 6;                       // dager mellom hver ny ulv når noen er felt

// ------------------------------------------------ lys og syn, i ruter
constexpr int BAAL_LYS = 5, FAKKEL_LYS = 4, HUS_LYS = 2, TAARN_LYS = 4; // HUS_LYS er vinduene i et hus der noen bor
constexpr int FAKKEL_VED = 1;                   // ved for hver fakkel hver natt
constexpr int SYN_TAARN = 24, SYN_BAKKEN = 10, SYN_HUND = 14; // hvor langt unna en våken vakt, eller en hund, merker ulvene
constexpr int REDD_FOR = 6;                     // en vakt skremmer ulver som er så nær. Fra tårnet ser de langt, men rekker ikke lenger

// ------------------------------------------------ det de gjør
constexpr int KOMMER_FRA = 28;                  // skritt fra midten av bygda til der de kommer ut av skogen, eller så langt de kommer
constexpr int GANG = 5, FLUKT = 3;              // tikk per rute
constexpr int JAKT = 5;                         // de går mot folk som står mørkt og er så nær
constexpr int ETE = 60, TAR = 8;                // tikk for å rive til seg mat, og hvor mye hver tar. Hver ulv tar bare én gang. Med 3 merket ingen at maten lå mørkt
constexpr int BITT = 60, SKADE = 24;            // tikk mellom hvert bitt, og hvor mye helse et bitt tar i snitt. Med 16 døde nesten ingen, heller ikke uten vern
constexpr int LURER = 500;                      // tikk de venter på en vei inn i mørket før de gir opp
constexpr int MOT_VAKT = 4, MOT_ANDRE = 1;      // mot en ulv mister hvert tikk nær en vakt, og nær en annen modig voksen
constexpr int MODIG = 60;                       // så modig må man være for å jage dem uten å være vakt

enum class Rolle : uint8_t { Vakt, Voksen, Gammel, Barn };
struct Land { int x = 0, y = 0, B = 0, H = 0; std::vector<uint8_t> stengt; bool Inne(int a, int b) const { return a >= x && b >= y && a < x + B && b < y + H; } size_t R(int a, int b) const { return size_t(b - y) * size_t(B) + size_t(a - x); } }; // et utsnitt av kartet rundt bygda. x og y er hjørnet, og alle andre steder er ruter på hele kartet
struct Lys { int x = 0, y = 0, radius = 0; };
struct Mat { int id = 0, x = 0, y = 0, b = 1, h = 1, mat = 0; }; // lager, haug eller hytte med mat
struct En
{
	int id = 0; Rolle rolle = Rolle::Voksen; int x = 0, y = 0;
	bool inne = false, vaaken = true, taarn = false, hund = false; // inne i et hus, og da er man trygg. taarn: står i et vakttårn. hund: har en hund med seg
	int styrke = 100, mot = 50, helse = 100;     // styrke er smie::Styrke. Bygda trekker skaden fra helsen selv
};
// Det modulen ser i ett tikk. midt er bålet
struct Naa { const Land* land = nullptr; const std::vector<uint8_t>* lys = nullptr; std::vector<En> folk; std::vector<Mat> mat; bool natt = true; int tapbare = 0; }; // tapbare er hvor mange som kan dø uten at bygda går under

enum class Gjor : uint8_t { Lusker, Lurer /* finner ingen vei utenom lyset */, Eter, Jakter, Flykter, Dod, Borte };
struct Ulv
{
	int id = 0, x = 0, y = 0, liv = 100, mot = 100; Gjor gjor = Gjor::Lusker;
	int vent = 0, tid = 0, maal = -1, baerer = 0, sistX = 0, sistY = 0; // vent: tikk til neste skritt eller bitt. maal er maten eller personen. sist er der den kom fra, så skjermen kan vise gangen
	std::vector<int> bane;                       // rutene som er igjen i utsnittet, nærmeste sist
	bool operator==(const Ulv&) const = default;
};
struct Hendelse
{
	enum Slag : int { Kommer /* de er i skogen, og ingen har sett dem */, Varsel /* hvem så dem */, Hyl, Tok /* hvem er maten, og tall er hvor mye */, Skremt, Bitt /* tall er skaden */, Drept, Felt /* en ulv. hvem felte den */, Jaget, Snudde /* de fant bare lys */, Slutt, Antall } slag = Kommer;
	int hvem = -1, tall = 0, x = 0, y = 0;
	bool operator==(const Hendelse&) const = default;
};
struct Rapport { int kom = 0, tatt = 0, felt = 0, bitt = 0, drept = -1; bool varslet = false; bool operator==(const Rapport&) const = default; }; // til beskjeden om morgenen
struct Ulvene                                    // alt dette må lagres
{
	int bestand = BESTAND, netter = 0, sist = -100, nyUlv = 0; // netter med ulver til nå, og dagen for den siste
	uint32_t rng = 1; int tikk = 0; bool ute = false, varslet = false, tamt = false; // ute: de er her nå. tamt: den første natten, da de ikke rører folk
	int fraX = 0, fraY = 0; std::vector<Ulv> ulver; std::vector<int> skremt; Rapport rapport;
	bool operator==(const Ulvene&) const = default;
};

struct Kveld { int dag = 0; bool vinter = false; int folk = 0, fare = 100; }; // dag regnes fra den første dagen i bygda. fare er vanskeligheten i prosent, og 0 er uten ulver
int Sjansen(const Ulvene& u, const Kveld& k);    // prosent i natt
bool Kommer(Ulvene& u, const Kveld& k, uint32_t slump); // spørres én gang hver kveld. true betyr at bygda kaller Start
std::vector<uint8_t> Lyskart(const Land& l, const std::vector<Lys>& lys); // én verdi per rute i utsnittet, 0 der det er mørkt
bool Start(Ulvene& u, const Kveld& k, const Naa& n, int midtX, int midtY, uint32_t slump, std::vector<Hendelse>& ut); // finner et mørkt sted de kan komme fra. false når det ikke finnes, og da blir det ingen ulver
void Tikk(Ulvene& u, const Naa& n, std::vector<Hendelse>& ut); // så lenge ute er sann
std::vector<int> Utsatt(const Naa& n, int midtX, int midtY);           // mat som kan nås uten å gå gjennom lys. Vis det om kvelden, så spilleren vet hvor en fakkel trengs
bool Trygg(const Naa& n, const En& e);           // inne eller i lyset

void Skriv(std::ostream& o, const Ulvene& u); bool Les(std::istream& i, Ulvene& u);
std::string Tekst(const Hendelse& h, const std::string& navn = ""); // tom når det ikke skal stå noe
std::string Tekst(const Rapport& r, const std::string& drept = "");
}
