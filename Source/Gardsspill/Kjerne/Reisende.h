#pragma once
// Reisende som stopper i bygda og vil noe: en mester som kan lære bort et fag, en som bestiller varer, en kjøpmann som gir på krita, og folk som sitter fast i uværet om vinteren.
// Hver sak er et spørsmål med to eller tre svar. Får de ikke noe svar, går de, og det regnes som nei.
// Kjenner ikke Bygd, se Reisekobling.cpp. Modulen flytter aldri varer selv: den sier i Utfall hva bygda skal føre som laget og brukt.
// Skal en av dem av, sett paa til false. Tallene er ikke godkjent av Mathias ennå, så de skal være lette å endre.
#include "Person.h"
#include "Tall.h"
#include "Vare.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::reisende
{
enum class Slag : int { Mester, Bestilling, Krita, Vaerfast, Blir /* en av dem som satt fast, vil bli boende */, Bytte /* en by låner oss byggere mot at vi sender folk til dem senere */, Antall }; // tallet lagres, så nye legges til sist
constexpr int SLAG = int(Slag::Antall);
struct Regel { bool paa; int vekt[4]; /* hvor ofte den trekkes om våren, sommeren, høsten og vinteren */ int venter; /* dager de venter på svar, i tillegg til i dag */ };
constexpr Regel REGLER[SLAG] = {
	{true, {2, 2, 2, 2}, 1},
	{true, {3, 3, 1, 0}, 1},
	{true, {3, 2, 0, 0}, 1},
	{true, {0, 0, 0, 5}, 0},
	{true, {0, 0, 0, 0}, 1}, // kommer bare etter Vaerfast
	{true, {6, 4, 0, 0}, 1},
};
constexpr int FORSTE = 4;                       // dagen de første kan komme
constexpr int MELLOM = 2, SJANSE = 50;          // minst så mange dager fra en sak er over til den neste, og så sjansen hver morgen etter det, i prosent
constexpr int MIN_FOLK = 4;                     // de stopper ikke der det nesten ikke bor noen
constexpr int LANGE = 2;                        // en bestilling og varer på krita må komme minst så mange dager før de gjøres opp

constexpr int MESTER_MAT = 8;                   // det mesteren spiser mens hen er her
constexpr int LAERT = 2900, UKJENT = 1500;      // så god blir den som lærer (like under den første fordelen i Kunnen.h, så den kommer av eget arbeid), og så god kan den beste være i et fag ingen kan
constexpr int PER_FOLK = 2, MINST = 12, MEST = 60; // hvor stor en bestilling er, i ved. Stein og mat er verdt det dobbelte, så av dem er det halvparten
constexpr int KRYSTALLER = 2, JERN_PER = 6;     // det sjeldne de betaler med: krystaller, og ett jern for hver sjette ved det var verdt
constexpr int KRITA_PER_FOLK = 2, RENTE = 125;  // hvor mange måltider kjøpmannen gir på krita, og hva som skal tilbake, i prosent
constexpr int VAERFAST_FOLK = 2, VAERFAST_DAGER = 2; // minst så mange, og så lenge. Det kan bli én mer av begge
constexpr int GJEST_MAT = 3, GJEST_VED = 4;     // hva hver av dem spiser og hugger om dagen
constexpr int VIL_BLI = 50;                     // sjansen for at en av dem vil bli boende, i prosent

constexpr int BYTTE_FOLK = 2, BYTTE_FOER = 3;   // så mange går hver vei, og så mange dager før vinteren vil de ha våre
constexpr int BYTTE_ARBEID = 100;               // hvor fort hver av byggerne deres arbeider, i prosent
constexpr int BYTTE_SVIK = 20;                  // tillit vi mister når vi ikke sender noen

struct Elev { int id = -1; std::string navn; };
struct Bygda                                    // slik det er nå. aarstid er 0 om våren til 3 om vinteren, og ledige er senger ingen bruker
{
	int dag = 1, aarstid = 0, tilVinter = 0, vinterIgjen = 0 /* med i dag */, folk = 0, ledige = 0, voksne = 0, lager[VARER] = {}; bool uro = false; // uro: noen angriper
	int fag = 0; std::vector<Elev> elever;       // et fag ingen kan, og de som passer best til det. Tom når det ikke finnes noe
	int by = -1; std::vector<std::string> byer;  // en by som kan bytte arbeidskraft nå, og navnene på alle byene. Navnet er tomt når byen er borte eller ikke vil ha noe med oss å gjøre
	int Mat() const { return lager[FISK] + lager[KAAL] + lager[BAER]; }
};
struct Sak
{
	Slag slag = Slag::Mester; bool gjor = false;  // gjor: det er avtalt, og de er tilbake for å gjøre det opp
	int nr = 0, dag = 0, frist = 0;             // frist er den siste dagen de venter
	int vare = 0, antall = 0, faar = 0, faarAntall = 0; // det vi gir og får. For Vaerfast er antall folk og faarAntall dager
	int fag = 0, by = -1; std::vector<Elev> elever;
	bool operator==(const Sak& s) const;
};
struct Tilstand
{
	std::vector<Sak> saker, avtaler;            // de som venter på svar, og det som er lovet til frist
	int neste = FORSTE, nummer = 1, sist = -1 /* det forrige slaget */, gjester = 0, til = 0 /* den siste dagen gjestene er her */;
	int borte[SLAG] = {};                       // de kommer ikke igjen før denne dagen. ALDRI når de aldri gjør det
	bool operator==(const Tilstand&) const = default;
	bool Tom() const { return *this == Tilstand(); }
};
constexpr int ALDRI = 1 << 28;

struct Utfall { int inn[VARER] = {}, ut[VARER] = {}, elev = -1, fag = 0; bool flytter = false; int laaner = -1, sender = -1, svikter = -1; std::string tekst; int alvor = 0; }; // elev har lært faget, og flytter er én ny innbygger. laaner er byen som sender byggere, sender er den vi sender folk til, og svikter er den vi brøt løftet til

std::vector<Utfall> NyMorgen(Tilstand& t, const Bygda& b, uint32_t slump); // én gang hver morgen
int Svarene(const Sak& s);                      // hvor mange svar det er. Det siste er alltid nei
std::string Hindrer(const Sak& s, const Bygda& b, int svar); // hvorfor det ikke går nå. Tom når det går
bool Svar(Tilstand& t, const Bygda& b, int nr, int svar, Utfall& ut); // false når saken er borte, eller det ikke går

// Alt skjermen viser om en sak. Teksten er engelsk
struct Knapp { std::string tekst, hvorfor; bool kan = true; };
struct Side { int nr = 0; std::string tittel, kort /* til lappen */, frist; std::vector<std::string> linjer; std::vector<Knapp> knapper; int dager = 0; };
Side Vis(const Sak& s, const Bygda& b);

void Skriv(std::ostream& o, const Tilstand& t); bool Les(std::istream& i, Tilstand& t, int dag, int byer = 0);
}
