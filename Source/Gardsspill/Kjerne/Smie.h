#pragma once
// Gruven og smien: stein, jern, kull og krystaller fra nivåer i fjellet, og verktøy og våpen av jern. Verktøy har kvalitet, blir sløvt, brekker, lappes og går i arv. Kjenner ikke bygda: tar inn enkle verdier, og et tall fra Slump der noe er tilfeldig.
// Ingenting blir borte uten å bli talt: alt som er hakket ut, er like mye mindre i fjellet, og alt jern som går inn i smien, ligger i verktøy, i skrap eller i tapt.
#include "Person.h"

namespace gard::smie
{
using person::Fag;
enum class Stoff : int { Stein, Jern, Kull, Krystall, Antall }; // nye legges alltid til sist, for tallene lagres
constexpr int STOFFER = int(Stoff::Antall);

// ------------------------------------------------ tallene for gruven
constexpr int DYPEST = 6, NIVAA_STOFF = 400;    // nivåer, og varer i hvert av dem før det er tomt
constexpr int ARBEID_HAKK = 20000, DYPERE = 15; // arbeid for GIR_HAKK varer på det første nivået, og prosent mer for hvert nivå ned
constexpr int GIR_HAKK = 2, ARBEID_NIVAA = 40000; // å lage stige og sette opp bjelker til det første nivået. Dobbelt til det andre, og så videre
constexpr int VED_BJELKER = 6, VED_BJELKER_DYPERE = 4; // ved til bjelkene i det første nivået, og så mye mer for hvert nivå ned
constexpr int LYS = 12, LYS_DYPERE = 2;         // så mange hakk varer én ved til fakler øverst, og så mange færre for hvert nivå ned
constexpr int JERN = 4, JERN_DYPERE = 1;         // prosent av det første nivået som er jern, omtrent, og så mye mer for hvert nivå ned. Jernet skal ikke rekke til alt, så spilleren må velge mellom verktøy og våpen
constexpr int ONSKE = 3;                        // så mange ganger oftere finner de det spilleren har bedt om

// ------------------------------------------------ tallene for smien
constexpr int UTEN_KULL = 45;                   // bedre enn dette blir ingenting når ilden bare er av ved
constexpr int VED_ILD = 2;                      // ved i stedet for ett kull
constexpr int MISLYKKET = 20, STOE_HENDER = 5000; // prosent som sprekker for en helt ny smed, og ferdigheten der det ikke skjer mer
constexpr int LIV = 600, LIV_KVALITET = 12;     // øvelser et verktøy varer, og mer for hvert poeng kvalitet. En øvelse er person::OVE_TIKK tikk med arbeid, omtrent 100 om dagen
constexpr int SLIT = 10, SLIT_ARV = 8;          // slitasje per øvelse, i tideler. Den som har arvet et verktøy, passer bedre på det
constexpr int SLOVT_ETTER = 300;                // øvelser fra det er nyslipt til det er helt sløvt
constexpr int GAMMELT = 20, BREKKER = 1;        // under så mange prosent av levetiden kan det brekke, og sjansen i prosent for hver øvelse
constexpr int FART_LITE = 8, FART_MYE = 35;     // prosent raskere arbeid med det dårligste og det beste verktøyet, når det er skarpt
constexpr int PASSER = 5;                       // prosent ekstra for den det er laget til, og like mye mindre for andre
constexpr int LAPPER = 4, LAPP_FORSTE = 80, LAPP_TAP = 15; // hvor ofte det kan lappes, og prosent av levetiden det får tilbake: 80, så 65, så 50 og 35
constexpr int SPYD_STYRKE = 45, SKJOLD_STYRKE = 25; // prosent ekstra styrke i kamp med de beste
constexpr int HEMMELIG_KVALITET = 10, HEMMELIG_SJANSE = 5; // bedre kvalitet, og prosent per dag for at en mester finner på sin egen måte
constexpr int LAERETID = person::AAR, LAERLING = 4000; // dager ved siden av mesteren, og ferdigheten som trengs, før hemmeligheten blir fortalt
constexpr int MESTER_DAGER = person::AAR;       // ledige dager en mester bruker på mesterstykket sitt
constexpr int MESTER_JERN = 10;

constexpr int ARBEID_LAPP = 20000, ARBEID_SLIP = 4000, ARBEID_SMELT = 6000, LAPP_JERN = 2, LAPP_VED = 1;

// ------------------------------------------------ gruven
struct Nivaa { int igjen[STOFFER] = {}; int Sum() const { int n = 0; for (int v : igjen) n += v; return n; } bool operator==(const Nivaa&) const = default; };
struct Gruve
{
	std::vector<Nivaa> fjell;                    // alle nivåene fra begynnelsen av, også dem ingen har sett. Vis bare de som er mindre enn dybde
	int dybde = 0, lys = 0, jern = 0;            // nivåer som er åpnet, hakk før neste ved til faklene, og hvor godt jernet er: -1, 0 eller 1
	int onske = -1;                              // Stoff spilleren helst vil ha, eller -1
	bool operator==(const Gruve&) const = default;
};
enum class Steg : int { Hakk, Aapne /* et nytt nivå */, Tom };
struct Neste { Steg steg = Steg::Tom; int ved = 0, arbeid = 0; }; // det som skal gjøres nå, og veden som må være der før noen begynner
struct Funn { Stoff stoff = Stoff::Stein; int antall = 0, ved = 0; bool aapnet = false; }; // antall kommer opp, og ved er brukt

Gruve NyGruve(uint32_t slump);                   // samme tall gir samme fjell
Neste Nest(const Gruve& g);
Funn Ferdig(Gruve& g, int ved, uint32_t slump);  // arbeidet fra Nest er gjort. Er det for lite ved der, skjer ingenting
int Fakler(const Gruve& g);                      // hvor mange fakler og bjelker skjermen skal vise
const char* Jernnavn(int jern);

// ------------------------------------------------ verktøy og våpen
enum class Slag : int { Oks, Hakke, Hammer, Ljaa, Spyd, Skjold, Antall }; // nye legges alltid til sist
struct Oppskrift { Slag slag; const char* navn; int jern, ved, arbeid; bool kull; }; // kull: kan ikke lages med bare ved i ilden
const Oppskrift& Lages(Slag s);
bool Vaapen(Slag s);
bool Til(Slag s, Fag f);                         // hjelper det i dette arbeidet?

struct Redskap
{
	int id = 0; Slag slag = Slag::Oks; int kvalitet = 50, jern = 0; // 1 til 100, og jernet det er laget av
	int liv = 0, helt = 0, sloev = 0, lapper = 0; // liv og helt i tideler av en øvelse. sloev går fra 0 til SLOVT_ETTER
	int eier = -1, passer = -1;                  // hvem som har det, og hvem det er laget til. -1 er ingen
	int dag = 0; std::string smed; bool mester = false, arv = false; // når og av hvem, om det er et mesterstykke, og om det er arvet
	std::vector<std::string> eiere;              // alle som har hatt det, den første først
	bool Brukket() const { return liv <= 0; }
	bool operator==(const Redskap&) const = default;
};

struct Bestilling { enum Hva : int { Smi, Lapp, Slip, Smelt } hva = Smi; Slag slag = Slag::Oks; int til = -1, redskap = -1; bool operator==(const Bestilling&) const = default; }; // til er den det lages til, eller -1. redskap gjelder de tre siste
struct Smed { int id = 0; std::string navn; int ferdighet = 0, godt = 0; }; // Person::ferdighet for Fag::Smi, og poeng ekstra i kvalitet
struct Raad { int jern = 0, kull = 0, ved = 0, godt = 0; }; // det som ligger i smien, og hvor godt jernet er. Skrapet står i Smie
struct Kost { int jern = 0, skrap = 0, kull = 0, ved = 0; bool nok = false; }; // jern og skrap er til sammen det som trengs. Skrapet brukes først

struct Hendelse
{
	enum Slag : int { Laget, Sprakk, Lappet, Slipt, Smeltet, Brakk, Hemmelighet /* fant på den */, Laerte /* b av a */, Glemt /* døde med den siste */, Mester, Arvet, Antall } slag = Laget;
	int a = -1, b = -1, redskap = -1;
};

struct Laere { int mester = 0, laerling = 0, dager = 0; bool operator==(const Laere&) const = default; };
struct Smie                                      // alt dette må lagres. Én for hele bygda, også når det står flere smier der
{
	std::vector<Redskap> ting; std::vector<Bestilling> ko; int neste = 1, skrap = 0;
	int inn = 0, tapt = 0;                       // alt jern som noen gang er tatt inn, og det som er borte for godt
	std::vector<int> vet; bool funnet = false;   // de som kan hemmeligheten, høyst to, og om noen noen gang har funnet på den
	std::vector<Laere> laere; std::map<int, int> mesterverk; // dager hver mester har brukt på mesterstykket, og -1 når det er laget
	Redskap* Finn(int id); const Redskap* Finn(int id) const;
	bool operator==(const Smie&) const = default;
};

Kost Koster(const Smie& s, const Bestilling& b, const Raad& r); // nok er sann når alt er der, og bestillingen går an
int Arbeid(const Bestilling& b);
int Velg(const Smie& s, const Raad& r);          // den første bestillingen det er nok til, eller -1
struct Utfall { Kost brukt; int redskap = -1; Hendelse hendelse; bool gjort = false; };
Utfall Smi(Smie& s, const Smed& hvem, int nr, const Raad& r, int dag, uint32_t slump); // bestilling nummer nr er gjort og tas ut av køen. Bygda trekker brukt fra det som ligger i smien
bool Bestill(Smie& s, const Bestilling& b);      // false når den ikke går an, eller står der fra før

struct Arbeider { int id = 0; Fag fag = Fag::Ingen; };
std::vector<Bestilling> Forslag(const Smie& s, const std::vector<Arbeider>& folk); // det bygda har mest bruk for: verktøy til dem som mangler, og det som bør lappes eller slipes

// ------------------------------------------------ å bruke det
bool Gi(Smie& s, int redskap, int til, const std::string& navn); // spilleren velger hvem. til -1 legger det tilbake i smien. Den som alt har et av samme slag, legger det gamle fra seg
std::vector<Hendelse> Borte(Smie& s, int id, int arving, const std::string& navn); // noen døde, dro eller ble for gamle. arving -1 legger alt i smien
bool Mist(Smie& s, int redskap);                 // stjålet eller brent opp
const Redskap* Med(const Smie& s, int id, Fag f); // det beste personen har til arbeidet, eller nullptr
int Fart(const Smie& s, int id, Fag f);          // prosent, der 100 er uten verktøy fra smien
bool Bruk(Smie& s, int id, Fag f, uint32_t slump); // én øvelse, sammen med person::Ov. true når det brakk
int Styrke(const Smie& s, int id);               // prosent i kamp, der 100 er med bare nevene. Til Herjing
void Kjempet(Smie& s, int id);                     // et slag i kamp sliter på våpnene
int Utstyr(const Smie& s, const std::vector<int>& voksne); // prosent ekstra i snitt. Til Nabo

// Én gang hver morgen. smeder er de som arbeidet i smien i går, og ledig de av dem som ikke hadde noe å gjøre
std::vector<Hendelse> NyDag(Smie& s, const std::vector<Smed>& smeder, const std::vector<int>& ledig, int& jern, int dag, uint32_t slump); // jern er det som ligger i smien, og et mesterstykke kan ta av det
bool KanLappes(const Redskap& r);                // false når det er lappet for ofte, eller ikke er slitt nok til at det hjelper
bool Slipedag(int dag);                          // én gang i hver årstid slipes alt som er sløvt

void Skriv(std::ostream& o, const Gruve& g); bool Les(std::istream& i, Gruve& g);
void Skriv(std::ostream& o, const Smie& s); bool Les(std::istream& i, Smie& s);

// Tekst spilleren ser. a og b er navnene til dem i hendelsen
std::string Navn(const Redskap& r);              // «Fine axe»
std::string Om(const Redskap& r);                // hvem som laget det, og hvem som har hatt det
std::string Tekst(const Hendelse& h, const Smie& s, const std::string& a, const std::string& b = "");
std::string Sprukket(const Smie& s, const Bestilling& b, const Raad& r, const std::string& a); // emnet til b sprakk. Sier også hva som mangler før a kan prøve igjen
const char* Stoffnavn(Stoff s);
}
