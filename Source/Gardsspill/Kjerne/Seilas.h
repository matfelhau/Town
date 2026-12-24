#pragma once
// Båter og turer på havet: fiske langt ute og seilas til øyene. Mannskapet må ha mat og vann, båten kan lekke, og uvær kommer.
// Kjenner ikke Bygd: får vite været hver morgen, og svarer med nyheter og det båten har med hjem. Alt skjer om morgenen.
// Ingen dør uten at det er varslet minst én morgen før, høyst én dør på hver tur, og aldri når bygda sier at den trenger alle.
#include "Kart.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace gard::seilas
{
enum class Vaer : int { Stille, Vind, Storm };
enum class Maal : int { Fiske, Oy };
enum class Nei : int { Ok, Baaten, Ute, ForFaa, ForMange, Opptatt, ForLite, Storm, ForLangt, Besokt };
enum Skatt : int { Perler, Krydder, Egg, Klokke, SKATTER }; // det som bare finnes på øyene. Den som kobler inn, bestemmer hva de brukes til
constexpr int MINST = 2, MEST = 5;              // folk i en båt
constexpr int DAGSTUR = 220;                    // ruter en båt seiler på en dag i ukjent farvann
constexpr int LENGST = 6;                       // dager ut. Lenger seiler ingen
constexpr int PORSJON = 2;                      // mat per person om dagen. Vann er like mye
constexpr int EKSTRA = 2;                       // dager med mat ut over det turen skal ta
constexpr int LAST = 60;                        // fisk båten har plass til
constexpr int LEKK = 40, SKAL_UT = 50;          // under LEKK snur båten, og under SKAL_UT går den ikke ut
constexpr int FARVANN = 64, KJENT = 3;          // så store er rutene i sjøkartet, og så mange turer til en rute er helt tegnet
constexpr int SJOBEIN = 6;                      // turer til den sjøsyke har vent seg til det

struct Baat { int nr = 0; std::string navn; int stand = 100, turer = 0; bool ute = false; }; // stand går fra 0 til 100
struct Mann { int turer = 0; };                 // det en som har vært på sjøen, har lært
struct Deltaker { int id = 0; int mot = 50; bool operator==(const Deltaker&) const = default; }; // mot fra 0 til 100 bestemmer hva mannskapet gjør når hvalen kommer
struct Tur
{
	int nr = 0, baat = 0; Maal maal = Maal::Fiske; int hx = 0, hy = 0, x = 0, y = 0; // havnen og dit de skal
	std::vector<Deltaker> folk; int mat = 0, vann = 0, fisk = 0, skatt[SKATTER] = {}, ut = 0, ventet = 0, igjen = 0; // ut: dagen de dro. ventet: dagen de skal være hjemme. igjen: dager til neste sted
	bool hjem = false, varslet = false, sent = false;
};
struct Nyhet { enum Slag : int { Dro, Syk, Lekk, Uvaer, Hval, Oy, Snur, Sent, Hjem, Forlis, Druknet } slag; int tur = 0, folk = -1; int hva = 0; }; // Hval, hva: 0 lar den være, 1 følger etter, 2 jager den
struct Hjemkomst { Tur tur; std::vector<int> skadd; int druknet = -1; bool baat = true; }; // det som er i turen, skal bygda føre inn. baat er false når den gikk tapt

struct Flaate
{
	uint32_t fro = 0; int neste = 1;
	std::map<int, Baat> baater; std::map<int, Mann> menn; std::map<int, Tur> turer;
	std::map<std::pair<int, int>, int> sjokart;  // hvor mange ganger noen har seilt gjennom ruten, opp til KJENT
	std::set<std::pair<int, int>> besokt;        // øyene noen har gått i land på
	std::vector<Nyhet> nyheter;                  // tømmes av den som viser dem, og lagres ikke

	int NyBaat(const std::string& navn);         // båtbyggeriet er ferdig
	void Lapp(int baat, int hvor);               // noen reparerer
	bool Sjosyk(int id) const;                   // om hen blir syk på neste tur. Hver fjerde blir det, til hen har fått sjøbein
	int Dager(int hx, int hy, int x, int y) const; // fra havnen og ut. Kortere der farvannet er tegnet
	int Trengs(int folk, int dager) const { return folk * PORSJON * (dager + EKSTRA); } // mat for hele turen, og like mye vann
	int Tar(Maal m, int hx, int hy, int x, int y) const; // hele turen, fram og tilbake
	Nei Kan(int baat, Maal m, int hx, int hy, int x, int y, const std::vector<Deltaker>& folk, int mat, int vann, Vaer v) const;
	int LaUt(int baat, Maal m, int hx, int hy, int x, int y, const std::vector<Deltaker>& folk, int mat, int vann, int dag, Vaer v); // nummeret på turen, eller -1. Bygda har alt tatt maten ut av lageret
	std::vector<Hjemkomst> Morgen(int dag, Vaer v, uint32_t kast, const std::set<int>& vern); // vern: de bygda ikke kan miste
	int Paa(int id) const;                       // turen hen er med på, eller 0
	void Skriv(std::ostream& o) const; bool Les(std::istream& i);
private:
	void Seil(const Tur& t);
};
const char* Tekst(Nei n); const char* Navn(Skatt s); // på engelsk, slik spilleren ser det
Skatt Oyskatt(uint32_t fro, int x, int y);       // hver øy har én ting, og alltid den samme
}
