#pragma once
// Byens lover: hva hver lov sier, når noen tar den opp, hvem som stemmer, og hva den fører til. Folk stemmer ut fra hvem de er og det de har opplevd, og synet deres endrer seg, se Holdning.h.
// Hvem som avgjør, kommer fra styreformen (Styret). Kjenner ikke Bygd. Ingenting er tilfeldig, så skjermen kan vise hvem som er for og imot før det stemmes. Spilleren kan foreslå og hviske, aldri bestemme.
#include "Avgjorelse.h"
#include "Rasjon.h"

namespace gard::lov
{
using avgjorelse::Grunn; using avgjorelse::Regel; using avgjorelse::Vedtakene; using holdning::Syn;

// Lagres. En ny lov er én linje her (sist), én i tabellen i Lov.cpp, ett spørsmål i Avgjorelse og én Regel. Valg 0 er det som gjelder før noen har bestemt noe, altså som i dag
enum class Lov : int { Mat, Krig, Ekteskap, Drap, Antall };
constexpr int LOVER = int(Lov::Antall);
enum : int { MAT_SOM_FOER, MAT_HALV, MAT_BARNA };              // det samme som rasjon::Porsjon
enum : int { KRIG_FRIVILLIGE, KRIG_HJEM, KRIG_ALLE };
enum : int { GIFTE_ALLE, GIFTE_MANN_OG_KVINNE };
enum : int { DRAP_HVER_SAK, DRAP_FORVIST, DRAP_DOED };

constexpr int FRED = person::AAR;               // dager fra en lov ble stemt over til den kan tas opp igjen
constexpr int VENT = 4;                         // så mange dager på rad må flertallet like ett bestemt forslag bedre enn loven før noen tar det opp
constexpr int FRIST = 2;                        // dager fra en sak er tatt opp til det stemmes
constexpr int USIKKER = 10;                     // skiller det mindre enn dette, har man ikke bestemt seg
constexpr int HVISKE = 20, VENN = 12;           // så mye teller det spilleren hvisker, og det en god venn eller partneren mener. En venn teller bare for den som er usikker
constexpr int LEDER = 15;                       // en som bestemmer alene, endrer bare en lov når hen er så sikker

// Hvem som avgjør nå, fylt ut av styreformen. folket er sann når folk selv kan ta opp en lov. Ellers er det bare lederen som gjør det
struct Styret { avgjorelse::Bestemmer hvordan = avgjorelse::Bestemmer::Alle; std::vector<int> hvem; bool folket = true; };
struct Borger { avgjorelse::Velger v; int alder = 0 /* dager */, partner = -1, mor = -1, far = -1; }; // én for hver voksen som hører til her, også når hen er ute. v.syn fylles ut her inne
struct Sted { avgjorelse::Byen byen; bool dommer = false; bool spilleren[LOVER] = {}; }; // straffen for drap stemmes det ikke over før byen har en dommer. spilleren er sann for loven der spilleren bestemmer selv, og da tar ingen den opp

struct Sak { Lov lov = Lov::Mat; int valg = 0, dag = 0 /* når det stemmes */, av = -1 /* hvem som tok det opp, -1 er spilleren */, hvisket = -1 /* til hvem */, til = 0 /* for hvilket valg */; bool operator==(const Sak&) const = default; };
struct Lovbok                                   // det bygda må lagre, sammen med Vedtakene
{
	std::map<int, Syn> syn; std::vector<Sak> saker; // høyst én sak om gangen
	int sist = 0;                               // til og med denne dagen er minnene regnet med
	int uenig[LOVER] = {}, stemt[LOVER] = {};   // dager på rad flertallet har villet noe annet, og dagen det sist ble stemt. 0 er aldri
	bool operator==(const Lovbok&) const = default;
};
struct Hendelse { enum Slag : int { Tatt_opp, Vedtatt, Avslaatt, Bestemt /* av en leder alene */ } slag = Tatt_opp; Lov lov = Lov::Mat; int valg = 0, av = -1; Grunn grunn = Grunn::Magefolelse; int minne = 0; avgjorelse::Utfall utfall; }; // minne: hendelsen som veide tyngst for den som tok det opp

int Gjelder(const Vedtakene& v, Lov l);
bool Aapen(Lov l, const Sted& s);               // om det går an å stemme over den ennå

// Én gang i døgnet, etter minner::NyMorgen
void Tenk(Lovbok& b, const std::vector<Borger>& voksne, const minner::Minnebok& m, int dag); // folk tenker over det som hendte til og med i går. NyMorgen gjør det først
std::vector<Hendelse> NyMorgen(Lovbok& b, Vedtakene& v, const std::vector<Borger>& voksne, const minner::Minnebok& m, const Sted& s, const Styret& styret, int dag);
void Borte(Lovbok& b, int id);                  // den som døde eller flyttet

bool KanForeslaa(const Lovbok& b, const Vedtakene& v, Lov l, int valg, const Sted& s, int dag);
bool Foreslaa(Lovbok& b, const Vedtakene& v, Lov l, int valg, const Sted& s, int dag); // det samme som når noen i byen gjør det. De som avgjør, kan si nei
bool Hvisk(Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const minner::Minnebok& m, const Sted& s, const Styret& styret, int id, int valg, int dag); // til én som er usikker. Én gang for hver sak

// Hva folk mener om en lov akkurat nå, med alle voksne. Med en sak er det bare de som avgjør, og det blir det samme som når det stemmes hvis ingenting skjer imens
avgjorelse::Utfall Stemning(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const minner::Minnebok& m, const Sted& s, Lov l, int dag);
avgjorelse::Utfall Stem(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const minner::Minnebok& m, const Sted& s, const Styret& styret, int dag);
inline bool Usikker(const avgjorelse::Svar& s) { return s.poeng < USIKKER; }

struct Misnoye { int id = -1, tall = 0 /* 0 til 100 */; Lov lov = Lov::Mat; Grunn grunn = Grunn::Magefolelse; int minne = 0; }; // og loven som plager mest. Styret bruker det til tillit og protest
std::vector<Misnoye> Misfornoyde(const Lovbok& b, const Vedtakene& v, const std::vector<Borger>& voksne, const minner::Minnebok& m, const Sted& s, int dag); // én for hver voksen

// ------------------------------------------------ følgene. Alle som trenger en lov, spør her
rasjon::Porsjon Porsjonen(const Vedtakene& v);  // det byen gjør når det er lite mat
struct Mann { int id = -1, hjem = -1 /* -1 er alene */, styrke = 0; bool gammel = false, vil = false; };
std::vector<int> Innkalt(const Vedtakene& v, const std::vector<Mann>& voksne); // hvem som må dra. Den som er gammel, drar bare når hen vil
bool KanGifte(const Vedtakene& v, bool kvinne, bool annenKvinne); // par som alt er gift, forblir gift
int Drapsfare(const Vedtakene& v);              // prosent av vanlig fare for drap. En streng straff skremmer noen

const char* Navn(Lov l); std::string Tekst(const Vedtakene& v, Lov l); // engelsk: "Food" og valget som gjelder
std::string Tekst(const Hendelse& h, const std::string& navn); // "Una wants a new law on murder", "The town voted 14 to 13: Death penalty"

void Skriv(std::ostream& o, const Lovbok& b); bool Les(std::istream& i, Lovbok& b); // egen del med eget versjonstall
}
