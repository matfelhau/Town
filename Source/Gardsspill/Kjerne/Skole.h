#pragma once
// Oppveksten: skolen med en voksen som lærer, lek som blir ferdighet, og barn som hjelper til hjemme når de ikke går på skole. Kjenner ikke bygda: tar inn enkle verdier, og et tall fra Slump der noe er tilfeldig.
// Valget er flere hender nå eller flinkere folk om noen år. Voksne som kom utenfra, og folk i gamle lagringer, påvirkes ikke. En ny Skolegang{} er trygg.
#include "Familie.h"
#include "Person.h"

namespace gard::skole
{
using person::Fag;

// ------------------------------------------------ tallene
constexpr int LEKER_FRA = 3, SKOLE_FRA = 6;     // alder i dager. Barndommen er familie::VOKSEN_ALDER
constexpr int SKOLETID = familie::VOKSEN_ALDER - SKOLE_FRA; // så mange skoledager er full skolegang
constexpr int PLASSER = 8;                      // elever per lærer. Hver lærer trenger sin egen skole
constexpr int LAERER_ELEV = 450, ELEV_TAK = 3500; // poeng for en vanlig skoledag, og så langt kommer ingen forbi på skolen
constexpr int LEK = 60, LEK_TAK = 800;          // det samme for en dag med lek
constexpr int HJELP = 150, HJELP_TAK = 1500;    // og for en dag ved siden av en voksen som arbeider
constexpr int HAND_MIN = 15, HAND_MAKS = 40;    // prosent av en voksens fart et barn som hjelper, legger til. Mer jo eldre det er
constexpr int UTEN_TAK = person::MESTER;        // så flink kan man bli uten skole. Med full skolegang er det person::TAK
constexpr int NOD = 3;                          // rekker maten kortere enn så mange dager, holder familiene barna hjemme til arbeid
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
	bool operator==(const Skolegang&) const = default;
};

struct En
{
	int id = 0; std::string navn; person::Person* hvem = nullptr; Skolegang* skole = nullptr;
	int alder = 0; bool barn = false;
	bool kan = true;                             // frisk nok til skole, undervisning eller arbeid i dag
	int mor = -1, far = -1;                      // id, eller -1. Trenger ikke bo her lenger
	Fag arbeid = Fag::Ingen;                     // det en voksen gjør i dag
	std::vector<Fag> naer;                       // arbeid barnet kan se der det leker. Bare dette kan bli til lek
};
enum class Gjor : int { Ingenting, Leker, Skole, Hjelper };
struct Plan { int id = 0; Gjor gjor = Gjor::Ingenting; int hos = -1; }; // hos er læreren, eller den voksne barnet hjelper

struct Hendelse
{
	enum Slag : int { Begynte /* a begynte hos læreren b */, Fullt /* det er ikke plass til a */, Hjemme /* tall barn holdes hjemme fordi det er lite mat */, Talent /* a oppdaget faget på skolen eller i lek */, Ferdig /* a er voksen etter tall dager hos b */, Antall } slag = Begynte;
	int a = -1, b = -1, tall = 0; Fag fag = Fag::Ingen;
	bool operator==(const Hendelse&) const = default;
};

// ------------------------------------------------ dagen
int Laererevne(const person::Person& p, const Skolegang& s, bool gammel); // prosent, der 100 er en vanlig voksen. Gamle og de som kan mange fag, passer godt
int BesteLaerer(const std::vector<En>& alle);    // id, eller -1. Et forslag til spilleren. Den som er best til noe annet, blir helst der
// Hver morgen. laerere er de som er satt til å undervise, én for hver skole. matdager er hvor lenge maten rekker. Barna i planen har ingen annen jobb
std::vector<Plan> Morgen(std::vector<En>& alle, const std::vector<int>& laerere, int matdager, std::vector<Hendelse>& nytt);
// Når dagen er over, med den samme planen. Barna får det de har lært. Den som er borte, hoppes over
void Kveld(std::vector<En>& alle, const std::vector<Plan>& plan, int dag, uint32_t slump, std::vector<Hendelse>& nytt);
int Hjelp(int alder);                            // prosent som legges til farten til den voksne barnet hjelper. Høyst ett barn teller for hver voksen, og Morgen sørger for det
Hendelse BlirVoksen(En& ny, En* laerer, int dag); // kalles den dagen barnet blir voksent. Er slaget Antall, er det ingenting å fortelle

// ------------------------------------------------ livet etterpå
int Skolering(const Skolegang& s);               // prosent av full skolegang
int Tak(const Skolegang& s);                     // så flink kan personen bli
person::Nytt Ov(person::Person& p, Skolegang& s, Fag f, int dag); // bruk denne i stedet for person::Ov. Full skolegang gir dobbelt så rask øvelse

std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b); // det spilleren ser
std::string Tekst(const Skolegang& s, bool barn); // til personkortet. Tom når det ikke er noe å si
void Skriv(std::ostream& o, const Skolegang& s); bool Les(std::istream& i, Skolegang& s); // false når noe er galt
}
