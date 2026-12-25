#pragma once
// Et angrep som skjer på kartet, tikk for tikk: de kommer gående, slår seg gjennom muren, slåss, tenner på hus, bærer ut det som er på lageret og stikker av med det.
// De som bor der, berger barna, kjemper, slukker, bærer inn sårede eller gjemmer seg, hver etter hva de tør. Brukes både når bygda blir angrepet og når bygda angriper en by.
// Kjenner verken Bygd eller Nabo: får et utsnitt av kartet og folkene, og sier etterpå hvem som lever, hva som er stjålet og hva som er brent.
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::herjing
{
constexpr int SLAG = 8;                         // så mange slags varer kan det være. Den som bruker modulen, bestemmer hva de er
constexpr int BAERER = 8;                       // så mye bærer hver. Som i Nabo.h
constexpr int GANG = 4;                         // tikk per rute. Den som bærer mye eller er såret, bruker det dobbelte
constexpr int TENNE = 40;                       // tikk det tar å få fyr på et hus
constexpr int BRYTE = 40;                       // og på å bryte seg inn
constexpr int NEDBRENT = 900;                   // så langt må brannen komme før huset er tapt. Den vokser med ett i tikket, og fortere når den har tatt tak
constexpr int BLOR = 900;                       // tikk fra noen faller til det er for sent. Å forbinde tar HJELP
constexpr int HJELP = 40;
constexpr int NOK = 25;
constexpr int TOR = 55, TOR_VARSLET = 40;        // så modig må en vanlig voksen være for å slåss av seg selv. Flere tør når de har fått tid til å samle seg
constexpr int VERN = 170;                        // prosent av styrken til den som står i ly av muren
constexpr int UVILLIG = 60;                      // prosent av styrken til den som bare slåss fordi hen er blitt bedt om det. Hen blir også lettere såret
constexpr int KREVER = 3, FIKK = 4, KRAV = 150; // de som krever at byen gir seg, må stå så mange tikk ved lageret uten at noen går imot dem. De tenner ikke på og tar ingenting
constexpr int LENGST = 3600;                    // etter så mange tikk drar de uansett hjem

constexpr int GJEST = 1 << 24;                   // fra dette nummeret er en som forsvarer bygda, fra en annen by. Regnes aldri med når det telles hvor mange bygda har igjen

enum class Flate : uint8_t { Fri, Stengt, Mur, Port /* åpen for dem som bor der */ };
enum class Rolle : uint8_t { Vakt, Voksen, Gammel, Barn };   // gamle og barn slåss aldri, men kan bli rammet. Ingen leter etter dem
enum class Ordre : uint8_t { Selv /* hver gjør som den tør */, Kjemp, Slukk, Gjem, GiOpp /* legg ned våpnene og la dem ta maten */ };
enum class Stand : uint8_t { Oppe, Nede /* såret, og dør hvis ingen hjelper */, Reddet /* såret, men forbundet */, Dod, Ute /* gikk ut av kartet */ };
enum class Gjor : uint8_t { Staar, Gaar, Slaass, River, Bryter, Tenner, Plyndrer, Slukker, Hjelper, Berger /* følger et barn eller en gammel i sikkerhet */, Gjemt, Flykter, Drar };

struct Kar                                      // en person i kampen, på en av sidene
{
	int id = 0; bool angriper = false; Rolle rolle = Rolle::Voksen; int x = 0, y = 0;
	int styrke = 100, mot = 50;                 // styrke er våpen, skjold og øvelse i prosent. mot er 0 til 100, og avgjør hvem som slåss, slukker eller gjemmer seg
	int grusom = 0;                             // angripere: 0 til 100. Hvor lett de går løs på barn og gamle som står i veien. De under NOK drar hjem når noen på deres side har gjort det
	bool nekter = false;                        // vil ikke slåss, uansett ordre. En angriper som nekter, går hjem
	int av = -1;                                // den som felte personen, på den andre siden
	int hjem = -1;                              // huset personen bor i
	int liv = 100; Stand stand = Stand::Oppe; Gjor gjor = Gjor::Staar;
	int vil = 0;                                // angripere: 0 slåss, 1 tenner på, 2 plyndrer, 3 krever at byen gir seg (KREVER), 4 har fått ja (FIKK)
	int mot2 = -1;                              // den, huset eller lageret det gjelder nå
	int vent = 0, tid = 0, nede = 0, inne = -1, sistX = 0, sistY = 0; // vent: tikk til neste skritt eller slag. inne: huset man gjemmer seg i. sist er der man kom fra, så skjermen kan vise gangen
	int gods[SLAG] = {}; int Baerer() const { int n = 0; for (int g : gods) n += g; return n; }
	std::vector<int> bane;                      // rutene som er igjen, nærmeste sist
};
struct Hus { int id = 0, x = 0, y = 0, b = 1, h = 1; int brann = 0, verst = 0; bool brenner = false, nede = false, brutt = false /* de har brutt seg inn, så ingen er trygge der */; }; // verst er hvor langt brannen kom, så skaden kan repareres
struct Lager { int id = 0, x = 0, y = 0, b = 1, h = 1; int gods[SLAG] = {}; };
struct Haug { int x = 0, y = 0, gods[SLAG] = {}; };                 // det noen mistet

// Skjermen viser aldri at et barn blir rammet: figuren blir borte, og beskjeden, sorgen og graven forteller det. Det gjelder også Falt
struct Hendelse                                  // for lyd, bilder og beskjeder. Skjermen tømmer listen. Lagres ikke
{
	enum Slag : int { Alarm, Tent, Slukket, Brent, Falt, Reddet, Dod, Plyndret, Gjennom /* muren er brutt */, Brutt /* de brøt seg inn i et hus */, Snur, Slutt, Antall } slag;
	int hvem = -1, x = 0, y = 0;                // en person, eller et hus når det er Tent, Slukket, Brent eller Brutt
};

struct Slag
{
	uint32_t rng = 1; int B = 0, H = 0, tikk = 0;
	std::vector<Flate> flate; std::vector<int> mur; // murlivet for hver rute, 0 der det ikke er mur
	std::vector<Kar> folk; std::vector<Hus> hus; std::vector<Lager> lager; std::vector<Haug> hauger;
	int slukk = 100;                             // hvor godt de slukker, i prosent: nær en brønn, og øvd på det
	int ovd = 0;                                 // 0 til 100: hvor godt barna har øvd på å finne gjemmestedet. Da er de ikke tregere enn de voksne
	int minst = 0;                               // så mange voksne av dem som bor der, dør aldri. De blir hardt såret i stedet
	int faller = 0;                              // angripere som er falt
	bool varslet = false;                        // bygda fikk tid til å væpne seg og samle seg ved lageret
	bool skaan = false;                          // angriperne har fått beskjed om å la barn og gamle være
	Ordre ordre = Ordre::Selv; bool alarm = false, snur = false, ferdig = false;
	std::vector<Hendelse> hendelser;
	std::vector<uint8_t> tatt;                   // ruter der noen står. Regnes ut, og lagres ikke
	Kar* Finn(int id, bool angriper); bool Inne(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H; }
};

Slag NyttSlag(int B, int H, uint32_t fro);       // tomt land. Den som kaller, legger inn folk, hus, lager og mur, og kaller Start
void Mur(Slag& s, int x, int y, bool port, int liv = 300); // én rute mur eller port
void Start(Slag& s, bool varslet);               // stenger rutene der det står hus, og gir angriperne hver sin oppgave. varslet: noen har sett dem komme
void Tikk(Slag& s);                              // ingenting skjer etter at slaget er ferdig

struct Drap { int offer = 0, av = -1; bool angriper = false /* offeret var en av dem */, uskyldig = false /* barn eller gammel */; }; // av er -1 når ingen gjorde det
struct Utfall { bool vant = false; /* angriperne kom inn og fikk med seg noe, eller ingen var igjen til å stå imot */ std::vector<int> doedeA, saaredeA /* kom seg unna */, fanger, doedeB, saaredeB, brent /* hus */; int stjaalet[SLAG] = {}; std::vector<Drap> drap /* alle døde, og hvem som gjorde det. Bygda og byene husker det */; };
Utfall Resultat(const Slag& s);                  // når slaget er ferdig
void Skriv(std::ostream& o, const Slag& s); bool Les(std::istream& i, Slag& s);
const char* Tekst(Gjor g); const char* Tekst(Ordre o); // det spilleren ser
}
