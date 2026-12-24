#pragma once
// Oppveksten: skolen med en voksen som lærer, lek som blir ferdighet, lett arbeid for de større barna, og jobber å prøve for dem som er nesten voksne. De velger selv mellom skole og arbeid, og spilleren kan bestemme for dem. Kjenner ikke bygda: tar inn enkle verdier, og et tall fra Slump der noe er tilfeldig.
// Valget er flere hender nå eller flinkere folk om noen år. Voksne som kom utenfra, og folk i gamle lagringer, påvirkes ikke. En ny Skolegang{} er trygg.
#include "Familie.h"
#include "Person.h"

namespace gard::skole
{
using person::Fag;

// ------------------------------------------------ tallene
constexpr int LEKER_FRA = 4, SKOLE_FRA = familie::SKOLE_ALDER; // alder i dager
constexpr int SKOLETID = familie::NESTEN_VOKSEN - SKOLE_FRA; // så mange skoledager er full skolegang
constexpr int PLASSER = 8;                      // elever per lærer. Hver lærer trenger sin egen skole
constexpr int LAERER_ELEV = 270, ELEV_TAK = 3500; // poeng for en vanlig skoledag, og så langt kommer ingen forbi på skolen
constexpr int LEK = 45, LEK_TAK = 800;          // det samme for en dag med lek
constexpr int HJELP = 55, HJELP_TAK = 1500;    // og for en dag i lett arbeid
constexpr int HAND_MIN = 35, HAND_MAKS = 65;    // prosent av farten til en voksen. Mer jo eldre barnet er
constexpr int VIL_SKOLE = 40, VIL_LAERE = 30, VIL_FLID = -15, VIL_BEGYNT = 20; // så gjerne vil et barn på skolen: alle, for hvert trinn av lærelyst og flid, og når det alt har begynt. Over null går det dit
constexpr int TRANGT = 4, VIL_TRANGT = 20;      // rekker maten kortere enn TRANGT dager, trekkes så mye fra for hver dag som mangler
constexpr int UNG_FRA = familie::NESTEN_VOKSEN, PROVE_DAGER = 2; // nesten voksen: prøver ett arbeid om gangen så mange dager, til et av dem passer
constexpr int PROVE = 200, PROVE_TAK = 4500, UNG_FART = 80; // poeng for en dag, så langt kommer man, og farten i prosent av en voksen
constexpr int UTEN_TAK = person::MESTER;        // så flink kan man bli uten skole. Med full skolegang er det person::TAK
constexpr int NOD = 2;                          // rekker maten kortere enn så mange dager, arbeider alle barna som ikke er bedt om noe annet
constexpr int GLAD = 20;                        // så mye bedre liker en ferdig elev læreren sin
constexpr int SKOLE_VED = 24, SKOLE_STEIN = 8, ARBEID_SKOLE = 90000; // forslag til prisen på bygningen

// Det som må lagres for hver person
struct Skolegang
{
	bool her = false;                            // vokste opp her, og var liten nok til å rekke skolen
	int dager = 0, hjalp = 0;                    // på skolen, og i arbeid hjemme
	int undervist = 0;                           // dager som lærer
	int laerer = -1;                             // den siste læreren, eller -1
	int rest = 0;                                // øvelse til gode, i prosent
	int provd = 0;                               // én bit for hvert fag som er prøvd
	Fag prover = Fag::Ingen; int provdager = 0;  // det som prøves nå, og hvor mange dager det har vart
	Fag passer = Fag::Ingen;                     // det den nesten voksne fant ut at hen vil gjøre
	bool operator==(const Skolegang&) const = default;
};

enum class Vil : int { Selv, Skole, Arbeid };     // det spilleren har bestemt for barnet. Selv er at barnet velger
enum class Hvorfor : int { Ingen, Vanlig, Laerelyst, Mat, Virketrang, IkkePlass, Spilleren, Prover, Passer, Antall };
struct En
{
	int id = 0; std::string navn; person::Person* hvem = nullptr; Skolegang* skole = nullptr;
	int alder = 0; bool barn = false;
	bool kan = true;                             // frisk nok til skole, undervisning eller arbeid i dag
	int mor = -1, far = -1;                      // id, eller -1. Trenger ikke bo her lenger
	Fag arbeid = Fag::Ingen;                     // det en voksen gjør i dag
	Vil vil = Vil::Selv; Fag onske = Fag::Ingen; // for et barn: det spilleren har bestemt, og hvilket arbeid det i så fall er. Ingen er at barnet velger arbeidet
	std::vector<Fag> naer;                       // arbeid barnet kan se der det leker. Bare dette kan bli til lek
};
enum class Gjor : int { Ingenting, Leker, Skole, Hjelper, Prover };
struct Plan { int id = 0; Gjor gjor = Gjor::Ingenting; int hos = -1; Fag fag = Fag::Ingen; Hvorfor hvorfor = Hvorfor::Ingen; }; // hos er læreren, og fag er arbeidet til den som hjelper

struct Hendelse
{
	enum Slag : int { Begynte /* a begynte hos læreren b */, Fullt /* det er ikke plass til a */, Hjemme /* tall barn holdes hjemme fordi det er lite mat */, Talent /* a oppdaget faget på skolen eller i lek */, Ferdig /* a er ferdig etter tall dager hos b */, Fant /* a har prøvd faget, og det passer */, Antall } slag = Begynte;
	int a = -1, b = -1, tall = 0; Fag fag = Fag::Ingen;
	bool operator==(const Hendelse&) const = default;
};

// ------------------------------------------------ dagen
int Laererevne(const person::Person& p, const Skolegang& s, bool gammel); // prosent, der 100 er en vanlig voksen. Gamle og de som kan mange fag, passer godt
int BesteLaerer(const std::vector<En>& alle);    // id, eller -1. Et forslag til spilleren. Den som er best til noe annet, blir helst der
bool Skolealder(int alder);                      // stor nok til skole eller lett arbeid, og ikke nesten voksen
bool Ung(int alder);                             // nesten voksen: for gammel for skolen, og kan prøve det meste
bool KanProve(Fag f);                            // alt det en voksen gjør i dag, bortsett fra å dra ut for å utforske
int Best(const En& e);                           // faget en nesten voksen tar med seg som voksen. 0 når ingenting er prøvd
bool Lett(Fag f);                                // det et barn kan arbeide med: dyrke, bære og sanke. Resten er bare for voksne
bool TilSkolen(const En& e, int matdager, Hvorfor& hvorfor); // det barnet selv velger når det er plass på skolen
// Hver morgen. laerere er de som er satt til å undervise, én for hver skole. matdager er hvor lenge maten rekker. lett er det lette arbeidet som finnes i dag, og alt er alt arbeidet en nesten voksen kan prøve
std::vector<Plan> Morgen(std::vector<En>& alle, const std::vector<int>& laerere, int matdager, const std::vector<Fag>& lett, const std::vector<Fag>& alt, std::vector<Hendelse>& nytt);
// Når dagen er over, med den samme planen. Barna får det de har lært. Den som er borte, hoppes over
void Kveld(std::vector<En>& alle, const std::vector<Plan>& plan, int dag, uint32_t slump, std::vector<Hendelse>& nytt);
int Hjelp(int alder);                            // farten til et barn eller en nesten voksen i arbeid, i prosent av en voksen
Hendelse FerdigPaaSkolen(En& ny, En* laerer, int dag); // kalles den dagen barnet blir nesten voksent. Er slaget Antall, er det ingenting å fortelle

// ------------------------------------------------ livet etterpå
int Skolering(const Skolegang& s);               // prosent av full skolegang
int Tak(const Skolegang& s);                     // så flink kan personen bli
person::Nytt Ov(person::Person& p, Skolegang& s, Fag f, int dag); // bruk denne i stedet for person::Ov. Full skolegang gir dobbelt så rask øvelse

std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b); // det spilleren ser
const char* Tekst(Hvorfor h);                    // hvorfor barnet gjør det det gjør i dag. Tom når det ikke er noe å si
std::string Tekst(const Skolegang& s, bool barn); // til personkortet. Tom når det ikke er noe å si
void Skriv(std::ostream& o, const Skolegang& s); bool Les(std::istream& i, Skolegang& s); // false når noe er galt
bool Gyldig(const Skolegang& s);                 // tall som kan stemme
}
