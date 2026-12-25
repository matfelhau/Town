#pragma once
// Andre byer med eget liv: de dyrker, føder, bygger, handler, slåss, deler seg og dør ut, også når ingen ser på.
// Kjenner ikke bygda: får vite det viktigste om den i Bygda, og svarer med nyheter. Alt skjer om morgenen, så en hel verden koster nesten ingenting.
// Verden er for stor til at alle byene kan lages med en gang. Landet er delt i store ruter med høyst én by i hver, og de blir til når noen fra bygda nærmer seg, med en fortid som alt er levd.
// Skiller mellom det som er sant (By) og det spilleren sist fikk vite (Vet). Skjermen skal bare vise Vet, nyhetene og flokker som er sett.
#include "Kart.h"
#include "Tall.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace gard::nabo
{
enum Gods : int { Mat, Ved, Stein, GODS };      // mat er fisk og kål under ett
constexpr int AAR = 4 * tall::AARSDAGER, SKATTDEL = 12; // den som betaler skatt, gir en tolvdel av lageret når bygda ikke sier noe annet
constexpr int BYRUTE = 600;                     // så store er rutene som har høyst én by, målt i kartets ruter
constexpr int NAERMEST = 300, NAERMEST_MAKS = 500; // den første byen ligger så langt fra bygda, så den kan finnes på en dagstur
constexpr int VEKKER = 1500;                    // byene blir til når noen fra bygda er så nær
constexpr int KANT = 8000;                      // så langt er det fra bygda til enden av verden. Rammen bestemmer, se NyeByer
constexpr int ALDRE = 145;                      // ingen blir eldre enn dette, i dager
constexpr int VOKSEN = 12, GAMMEL = 72;         // i andre byer tar oppveksten fortsatt ett år, for fred og krig er balansert etter det. Hos oss: Familie.h, og se Levd
constexpr int MAT_VOKSEN = 3;                   // måltider om dagen. Barn spiser halvparten
constexpr int BAERER = 8;                       // så mye bærer hver i en flokk
constexpr int DAGSREISE = 600;                  // ruter en flokk går på en dag
constexpr int FRIST = 2;                        // dager fra et krav kommer til noen kan gå til angrep
constexpr int FRED = AAR;                       // dager uten nye krav etter et angrep eller et krav som ble betalt
constexpr int ETTER_ANGREP = AAR;               // dager uten handelsfolk fra en by som har angrepet bygda, om ingen slutter fred før
constexpr int STILLE = AAR / 2;                 // så lenge uten nytt om en fiendtlig by, og de kan angripe uten å kreve noe først
constexpr int RO_START = AAR;                   // ingen truer bygda de første dagene
constexpr int VI = -1;                          // spillerens bygd, der det ellers står nummeret på en by
constexpr int RIVALER = 3;
constexpr int FORSTE = 2;                        // dagen de første handelsfolkene drar hit fra den nærmeste byen
constexpr int VENN = 40, UVENN = -30;           // tillit går fra -100 til 100
constexpr int PRIS = 115, VENNEPRIS = 100, PRIS_ALLIERT = 85; // hva handelsfolkene vil ha for varene sine, i prosent av verdien
constexpr int BYTTE = 90, BYTTE_ALLIERT = 110;  // og hva de gir for våre, når vi kommer til dem
constexpr int VERNET = 15, FIENDENS = 15;        // tillit bygda får hos en alliert den har slåss for, og mister hos dem den slåss mot. Se Bistand.h
constexpr int BLIR = 3;                         // så mange dager blir de som har gått for å hjelpe, når ingen angriper
constexpr int LAAN_DAGER = 2, LAAN_MAT = 6, LAAN_TILLIT = 8; // så lenge blir de som er lånt ut, maten hver av våre høster der om dagen, og hvor mye mer de stoler på oss etterpå
constexpr int BESOK = 150;                      // så sjelden kommer handelsfolk til bygda. Sjansen hver dag er handel og tillit delt på dette. Målt: med 300 gikk halve året med over 18 minutter mellom hvert valg
constexpr int OFTERE = 60;                      // så mye oftere kommer de allierte, i tillegg til handel og tillit. BESOK er hver dag
constexpr int HORER = 12;                       // en by som er nær nok, hører om bygda i snitt etter så mange dager, når det første halve året er over

// En innbygger er alltid den samme: fro er byen personen er født i, og nr er nummeret der. Navn, utseende og resten regnes ut av dem når noen skal vises
struct Innbygger { uint32_t fro = 0; int nr = 0, alder = 0; Biom biom = Biom::Skog; bool operator==(const Innbygger&) const = default; }; // alder i dager, biom er der personen er født
constexpr int Levd(int alder) { return alder < VOKSEN ? alder * 2 : alder + VOKSEN; } // alderen slik vi regner den hos oss, der oppveksten tar to år. Brukes når noen derfra skal ses eller flytte hit
using Folkeflokk = std::vector<Innbygger>;

struct By
{
	std::string navn; uint32_t fro = 0; int x = 0, y = 0;         // rute fra hjørnet av startområdet, som i LagFelt. Kan være negativ
	Biom biom = Biom::Skog;
	bool lever = false; int grunnlagt = 0, forlatt = -1; // dag. forlatt er -1 til den dør ut første gang
	Folkeflokk folk; int nesteNr = 1;           // de som er hjemme. Numre brukes aldri om igjen
	int hus = 0, lager[GODS] = {};
	int jord = 1000, avling = 100;              // hvor god jorda er, i tusendeler, og hvor godt året er, i prosent
	int sult = 0, kulde = 0, syk = 0;           // dårlige dager på rad, og dager igjen av en sykdom
	int stridslyst = 50, handel = 50;           // lynnet, 0 til 100. Endrer seg ikke så lenge byen lever
	int tillit = 0; bool kjenner = false;       // til bygda, og om de vet at den finnes
	int hat = 0;                                // 0 til 100. Kommer når bygda dreper barn og gamle der, og blekner over mange år. Tilliten kommer ikke tilbake så lenge det varer
	int fred = 0;                               // truer ikke bygda før denne dagen
	int angrep = 0;                             // dagen de sist angrep bygda, 0 når de ikke har gjort det eller det er sluttet fred
	bool Angrepnylig(int dag) const { return angrep > 0 && dag - angrep < ETTER_ANGREP; } // da kommer ingen for å handle
	int skatt = 0;                              // dagen de slutter å betale skatt til bygda
	int ute = 0;                                // voksne som er borte i en flokk. De er ikke med i folk
	bool alliert = false;                       // med bygda. Settes av allianse::Merk, og lagres ikke her
	std::vector<int> naboer;                    // byer som er nær nok til å handle og slåss med. Regnes ut av plassene, og lagres ikke
	int Barn() const, Voksne() const, Gamle() const, Folk() const;
	int MatPerDag() const;
	int Krigere() const { return Voksne() / 2; } // så mange kan de sende. Barn og gamle er aldri med i en kamp
};

// En navngitt fiende i en annen by: en som drepte noen i bygda og kom seg unna, eller en som mistet noen da bygda angrep. Barn vokser opp først
struct Rival
{
	enum Grunn : int { Drapsmann, Etterlatt, Antall } grunn = Drapsmann;
	Innbygger hvem; int by = -1, siden = 0, drap = 0, uskyldige = 0, besok = 0; // siden er dagen det begynte. drap og uskyldige er det personen har gjort mot bygda, og besok er angrep personen har vært med på
};

// Det spilleren sist fikk vite om en by
struct Vet
{
	int dag = -1; bool sett = false;            // -1: har aldri hørt om den. sett: noen fra bygda har vært der, ikke bare hørt om den
	bool lever = false; int folk = 0, hus = 0, krigere = 0, forraad = 0; // forraad: 0 sulter, 1 klarer seg, 2 har mye
	int tillit = 0, hat = 0; bool kjenner = false; // hva de syntes om bygda da. Det kan ha snudd siden
	bool alliert = false;                       // bygda tror de er allierte. Settes av allianse::Merk, og lagres ikke her
};

enum class Aerend : int { Handel, Angrep, Hjelp, Nybyggere, Fred, Bud /* spør om noe og kommer hjem med svaret, se Allianse.h og Byhandel.h */, Levering /* varene i en fast avtale, se Byhandel.h */, Vern /* allierte som slåss sammen med bygda, se Hjelpere.h. Når bygda selv sender dem, slåss de hos en alliert, se Bistand.h */, Laan /* folk som er lånt ut for å arbeide, begge veier. Se Reisende.h */, Antall };
struct Flokk
{
	int id = 0; Aerend aerend = Aerend::Handel; int fra = VI, til = VI; bool hjem = false;
	int folk = 0, vakter = 0, utstyr = 0, gods[GODS] = {}; // vakter er de av folk som kan slåss, og utstyr er våpen og klær i prosent ekstra styrke
	int gikk = 0, framme = 0;                   // dager
	Folkeflokk hvem;                            // hvem de er, når de kommer fra en by. Bygda holder selv styr på sine
	Gods vil = Mat;                             // det en handelsflokk helst vil ha igjen
	bool sett = false;                          // om spilleren vet om den. Egne flokker er alltid sett
	int doede = 0, skadde = 0, brent = 0, uskyldige = 0; bool vant = false; // etter et angrep, eller om freden ble godtatt. brent er hus de tente på
	bool skaan = true;                          // har fått beskjed om å la barn og gamle være
	bool vist = false;                          // handelsfolk som ikke fikk noe tilbud, men blir til neste morgen
	bool slaass = false;                        // framme, og slåss på kartet. Venter på Avgjort
	bool ranet = false;                         // en egen flokk som kom med varer til noen som var blitt fiender
	std::vector<std::pair<int, Vet>> nytt;      // det de så da de dro: egen by først, så byer de kjenner. Spilleren får vite det når de kommer fram
};

struct Krav { int by = -1, gods[GODS] = {}, frist = 0; bool svart = false; }; // by er -1 når ingen krever noe
struct Tilbud { int by = -1, faar = Mat, faarAntall = 0, gir = Ved, girAntall = 0, frist = 0; }; // bygda får faar og gir gir

// Noe spilleren får vite. dag er når det hendte, som kan være lenge før det blir kjent
struct Nyhet
{
	enum Slag : int { Funnet /* Se ga true */, Hort, Handler, Krever, Truer, Paavei /* SeFlokk ga true */, Angrepet, Hjelper, Hjem, Fred, Skatt, Flyktninger, Forlatt, Krig, Angriper /* slaget skal skje på kartet, se Avgjort */, Sverger /* en etterlatt er blitt voksen og vil ha hevn */, Hevner /* en rival er med i flokken som kommer */, Besok /* handelsfolk som ikke fant noe å bytte */, Alliert, Spor /* ber om en allianse */, Brutt, Varsler /* en alliert har sett noen på vei hit. Disse fire kommer fra Allianse, som har teksten */, Avtalt, Uteble, Brutt_avtale, Mangler /* og disse fra Byhandel */, Hosdem /* et slag i en alliert by, med annen som ble angrepet av by. flokk er dem fra bygda som var der, og doede og skadde er bygdas. Ingen her vet det ennå: Bistand tar vare på det til noen har vært der */, Antall } slag = Funnet;
	int by = -1, annen = -1, dag = 0, tall = 0, flokk = -1; // tall: folk eller dager. annen: den andre byen i en krig
	int gods[GODS] = {}; int doede = 0, skadde = 0, brent = 0, uskyldige = 0 /* barn og gamle blant de døde. I Hjem: dem bygda drepte */; bool vant = false, ranet = false; Folkeflokk hvem /* flyktningene, de som kom til bygda, eller fienden det gjelder. Lagres ikke */; // sett fra bygda. gods er det bygda får, eller mister når det er under 0
};

// Det byene trenger å vite om bygda denne morgenen. vern er mur, tårn og lys i prosent ekstra styrke, og varslet er om noen holdt utkikk
struct Bygda { int dag = 0, tid = 0; int folk = 0, voksne = 0, vakter = 0, vern = 0, x = 0, y = 0; bool varslet = false; int lager[GODS] = {}; int vinter = tall::AARSDAGER /* dager vinteren varer, Bygd::Vinterdager */; bool krig = true /* false: ingen krever noe eller går til angrep på bygda, og den kan ikke angripe */; bool angrep = true /* bygda kan selv gå til angrep */; bool kart = false /* bygda utkjemper slagene selv med Herjing, også når dens egne angriper */; std::map<int, int> skattdel; /* byene som betaler skatt, gir én av så mange av det de har. 0 gir ingenting, og den som ikke står her, gir SKATTDEL. Se Skatt.h */ };

struct Verden
{
	uint32_t rng = 1; int nesteFlokk = 1, sistTrussel = 0;
	std::vector<By> byer; std::vector<Vet> vet;  // like lange. Nummeret til en by endrer seg aldri
	std::map<std::pair<int, int>, int> vennskap; // mellom naboer, -100 til 100. Den med lavest nummer først
	uint32_t fro = 0; int kantX = KANT, kantY = KANT, hx = 0, hy = 0; std::set<std::pair<int, int>> vekket; // hx, hy er der bygda startet, og vekket er rutene som har fått det de skal ha
	std::vector<Rival> rivaler;                  // høyst RIVALER i hver by
	std::vector<Flokk> flokker; Krav krav; Tilbud tilbud;
	std::vector<Nyhet> rykter;                   // hendt, men ikke kjent i bygda
	long long laget[GODS] = {}, brukt[GODS] = {}, inn[GODS] = {}, ut[GODS] = {}; // inn og ut er det som kom fra bygda og gikk til den
	long long fodt = 0, doede = 0, kom = 0, dro = 0; // folk
	int& Venn(int a, int b) { return vennskap[{a < b ? a : b, a < b ? b : a}]; }
};

Verden NyeByer(const Kart& start, uint32_t fro, const Bygda& vi, int kantX = KANT, int kantY = KANT); // byene rundt bygda når spillet starter. kant er hvor mange ruter det er fra bygda til enden av verden
int Vekk(Verden& v, const Kart& start, const Bygda& vi, int x, int y, int hoyst = 1); // lager byene rundt x, y som ikke finnes ennå. Kall den hver morgen for den som er lengst ute. Gir hvor mange ruter som ble regnet ut, og 0 når alt er klart. Hver tar et par millisekunder
std::vector<Nyhet> NyMorgen(Verden& v, const Bygda& vi); // én gang hver morgen. Skjermen viser nyhetene, og bygda fører gods, døde og skadde i sitt eget regnskap

// Det spilleren kan gjøre. Alle gir false når det ikke går, og da er ingenting endret. Bygda tar varene ut av lageret først når svaret er true
bool Se(Verden& v, int by, int dag);             // noen fra bygda ser byen nå. true når den ble funnet
bool SeFlokk(Verden& v, int flokk);              // noen, eller et vakttårn, ser en flokk
bool Gave(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk);   // varene bæres dit. Samme flokk som handel, uten å be om noe igjen
bool Handle(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk, Gods vil);
bool Angrip(Verden& v, const Bygda& vi, int by, int folk, int vakter, int utstyr, bool skaan = true); // skaan: barn og gamle skal spares
bool SluttFred(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk); // tilbyr varer for ett år uten krav og angrep. Svaret kommer med dem som gikk
bool Bud(Verden& v, const Bygda& vi, int by);    // én går dit uten varer og spør om en allianse. Svaret kommer med hjem, se allianse::Svaret
int SendAvtalt(Verden& v, const Bygda& vi, int by, Gods g, int antall); // byen sender det den har lovet i en fast avtale. Gir nummeret på flokken, eller -1 når den ikke kan eller vil
bool Lever(Verden& v, const Bygda& vi, int flokk, Gods gir, int antall); // bytter det den flokken har med, mot det bygda har lovet
int SendLaan(Verden& v, const Bygda& vi, int by, int antall); // folk fra byen går hit og arbeider i LAAN_DAGER dager. Gir hvor mange som gikk
bool SendArbeid(Verden& v, const Bygda& vi, int by, int antall); // folk herfra går dit og gjør det samme. Byen får maten de høster, og stoler mer på oss
int SendVern(Verden& v, const Bygda& vi, int by, int antall); // folk fra byen går hit for å slåss sammen med bygda, og blir til ingen er på vei for å angripe. Gir hvor mange som gikk
void Opproer(Verden& v, const Bygda& vi, int by, std::vector<Nyhet>& ut); void Frigi(Verden& v, int by, int tillit); // en by som betaler skatt, reiser seg mot bygda, eller slipper fri
int SendMot(Verden& v, const Bygda& vi, int fra, int til); // en by går til angrep på en annen. Gir nummeret på flokken, eller -1 når den ikke kan likevel
int SendBistand(Verden& v, const Bygda& vi, int by, int antall); // folk fra bygda går til byen for å slåss sammen med den. De blir til de har slåss, eller i BLIR dager. Gir nummeret på flokken, eller -1
bool FaltHosOss(Verden& v, int by, const Innbygger& hvem); // en av dem falt
void Mistet(Verden& v, int by, int tillit);      // byen stoler mindre på bygda, og bygda merker det
bool TaImot(Verden& v, const Bygda& vi);         // sier ja til tilbudet
bool Betal(Verden& v, const Bygda& vi);          // gir det som kreves
bool Nekt(Verden& v);
std::optional<Innbygger> Flytt(Verden& v, int by, uint32_t slump, const Folkeflokk& bli); // en ung voksen flytter til bygda og er ute av byen. bli er de som ikke skal velges, og rivaler velges aldri
int TaMed(Verden& v, int by, Gods g, int n);   // det en som flytter hit, har med fra byens lager. Høyst en tidel av det som er der
void FlyttTilbake(Verden& v, int by, const Innbygger& hvem);
bool Unnskyld(Verden& v, const Bygda& vi, int by); // noen fra bygda har gått til en venn der og sagt unnskyld, se Krigsfolk.h. true når de godtar det: ett år uten krav og angrep, og et krav de har stilt, faller bort

// Slag på kartet. Når Bygda::kart er sann, gjør modulen ikke opp slag der bygda er med. Den sender nyheten Angriper og venter til bygda har utkjempet slaget og melder fra her
struct Gjerning { Innbygger hvem; int drap = 0, uskyldige = 0; };   // en fra den andre byen, og hvor mange i bygda personen drepte
struct Utfall
{
	bool vant = false;                          // angriperne
	Folkeflokk doede, fanger;                   // folk fra den andre byen. Fanger følger med bygda, og er ute av regnskapet her
	int vaare = 0, saarede = 0;                 // døde og sårede av bygdas egne
	std::vector<Gjerning> gjort;
	int brent = 0, gods[GODS] = {};             // hus og varer hos den som ble angrepet. Varene er det angriperne fikk med seg
};
void KallHjem(Verden& v, const Bygda& vi, int by); // handelsfolk og hjelp fra byen snur, og tar varene med seg. Kalles når den går til angrep
bool Avgjort(Verden& v, const Bygda& vi, int flokk, const Utfall& u); // false når flokken ikke venter, eller noe i utfallet ikke kan stemme. Da er ingenting endret

// Bare for testpanelet: folk fra byen er framme i bygda akkurat nå, uten å ha gått hele veien. false når byen ikke har nok folk, eller når noen alt er her for å handle
bool Besok(Verden& v, const Bygda& vi, int by, Aerend a, int folk, std::vector<Nyhet>& ut, bool underveis = false); // underveis: de går hjemmefra nå, og må gå hele veien

const Rival* ErRival(const Verden& v, const Innbygger& hvem);

int Reise(const Verden& v, int fra, int til, const Bygda& vi); // dager, minst én
int Verdi(const By& b, Gods g, int vinter = tall::AARSDAGER);                  // hva byen synes en vare er verdt. Mye av noe gjør det billig
int Vanlig(Gods g);                              // det samme når byen har passe mye. Spilleren kan regne med dette uten å vite hva de har
double Gaatt(const Flokk& f, const Bygda& vi, double dogn); // hvor stor del av veien flokken har gått, fra 0 til 1. Hvor det er, står i Bygd::Underveis, for bare bygda kjenner landet

// Et slag. Den som angriper, snur når en tredel er ute av kampen. Den som forsvarer seg, gir opp etter halvparten
struct Side { int folk = 0, vakter = 0, vern = 0 /* mur, tårn eller utstyr, i prosent */, tapbare = 1 << 20; }; // aldri flere døde enn tapbare
struct Kamp { bool vant = false; int doedeA = 0, skaddeA = 0, doedeB = 0, skaddeB = 0; }; // vant: angriperen
Kamp Slaass(const Side& a, const Side& b, uint32_t slump);

void Skriv(std::ostream& o, const Verden& v); bool Les(std::istream& i, Verden& v);
inline constexpr const char* SEIER = "We drove off the attack from "; // slik begynner nyheten når bygda vant, se byskjerm::Vant
inline constexpr const char* DOEDE = " died"; // og dette står i den når noen døde, se byskjerm::Godt
std::string Tekst(const Verden& v, const Nyhet& n); // det spilleren ser
std::string Tekst(const Verden& v, int by, int dag); // hva spilleren vet om en by, og hvor gammelt det er
const char* Tekst(Gods g);
}
