#pragma once
// Sjeldne steder langt ute: en frossen skute, knoklene etter et enormt dyr, varme kilder og mer. Også drivgods etter uvær, og boken der utforskerne tegner dyr og planter.
// Kjenner ikke Bygd: får vite hvor folk er og hva de ser, og svarer med funn og nyheter. Stedene følger av landet, så samme land har alltid de samme stedene.
// Å se etter ett sted koster like mye som å lage ett felt. Derfor gjør Steg høyst det i hvert kall, så ingen tikk blir tunge.
#include "Kart.h"
#include <cstdint>
#include <iosfwd>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace gard::steder
{
enum class Slag : int { Bier, Vrak, Skute, Knokler, Kilde, Krystaller, Drivgods }; // nye legges alltid til sist
constexpr int SLAG = 7;
enum Sjelden : int { Honning, Skjell, Verktoy, Bein, Krystall, SJELDNE };          // varer bygda ikke har ennå. Den som kobler inn, bestemmer hva de brukes til
constexpr int CELLE = 4;                        // stedene ligger høyst ett i hver celle på så mange felt hver vei
constexpr int FORSOK = 3;                       // så mange felt i cellen prøves før den regnes som tom
constexpr int TOMME = 30;                       // prosent av cellene som aldri har noe, uansett land
constexpr int NAERMEST = 2;                     // felt utenfor startområdet før det første stedet
constexpr int VEKKER = 260;                     // så nær må noen være før stedet blir til, målt i ruter
constexpr int KARTLETER = 4;                    // så mange celler unna kan et gammelt kart vise
constexpr int DRIVER = 3;                       // dager drivgodset ligger før havet tar det igjen
constexpr int HONNING_IGJEN = 24;               // dager før biene har laget ny honning
constexpr int HVILE = 6;                        // dager før en varm kilde hjelper den samme personen igjen
constexpr int SIDER = 5;                        // tegninger som må til før boken om et biom er full

struct Sted { Slag slag = Slag::Bier; int x = 0, y = 0; Biom biom = Biom::Skog; }; // øverste venstre rute, i startkartets egne tall
int Synes(Slag s);                               // master, ribbein og damp synes over trærne, så mange ruter lenger enn vanlig land
void Storrelse(Slag s, int& b, int& h);          // hvor mange ruter det dekker
const char* Navn(Slag s); const char* Om(Slag s); const char* Funnet(Slag s); // Funnet passer etter «found»
const char* Navn(Sjelden s); // på engelsk, slik spilleren ser det
const char* Tegning(Biom b, int side);          // dyret eller planten på en side i boken

using Celle = std::pair<int, int>;
bool Mulig(int cx, int cy);                      // langt nok fra start til å ha et sted
std::optional<Sted> Proov(const Kart& start, int cx, int cy, int forsok); // ett av feltene i cellen. Koster ett LagFelt
std::optional<Sted> StedI(const Kart& start, int cx, int cy);             // hele svaret for cellen, med det samme

struct Post
{
	Sted sted; int sett = -1, rykte = -1, undersokt = -1, borte = -1; // dagen det skjedde, eller -1. borte: dagen drivgodset forsvinner
	std::map<int, int> hvilt;                    // hvem som har badet her, og når
	bool Kjent() const { return sett >= 0 || rykte >= 0; }
};
struct Funn { bool noe = false; int ved = 0, stein = 0, sjeldne[SJELDNE] = {}; bool frisk = false, kart = false; }; // frisk: den som var der, blir uthvilt og bedre om hen er syk
struct Nyhet { enum Slag : int { Sett, Rykte, Undersokt, Tegnet, FullBok, Drivgods } slag; int sted = 0; Biom biom = Biom::Skog; int side = 0, folk = -1; };

struct Verden
{
	uint32_t fro = 0; int neste = 1;
	std::map<int, Post> poster;                  // nummeret på et sted endres aldri
	std::map<Celle, int> celler;                 // cellene som er sett etter: nummeret på stedet, eller 0 når det ikke er noe der
	std::vector<Celle> ko; int forsok = 0;       // cellene som venter, og hvor langt den første er kommet
	std::vector<Celle> leter;                    // et gammelt kart leter etter det nærmeste ukjente stedet i disse, nærmest først
	static constexpr int BOKBIOMER = 11; // biomene som lagres sammen med stedene. De som er kommet siden, lagres for seg, se ORKEN i Bygd.cpp
	uint32_t bok[ALLE_BIOMER] = {}; int tegnet[ALLE_BIOMER] = {}; // én bit for hver side, og dagen det sist ble tegnet noe
	std::vector<Nyhet> nyheter;                  // tømmes av den som viser dem, og lagres ikke

	void Vekk(int x, int y);                     // noen er her. Billig nok til å kalles ofte
	bool Steg(const Kart& start, int dag);       // gjør litt av arbeidet som venter. false når det ikke er noe
	void Se(int x, int y, int syn, int dag, int hvem = -1); // hen ser så langt, og store ting enda lenger
	int Paa(int x, int y) const;                 // stedet som dekker ruten, eller 0
	bool Nytt(int nr, int dag, int hvem) const;  // er det noe å hente der for hen nå?
	void Finnes(int nr, bool finnes);            // false når landet ikke har plass til stedet likevel, som i verdener lagret før stedene kom
	void Let(int x, int y);                      // et gammelt kart: Steg gir et rykte om det nærmeste stedet ingen vet om
	Funn Undersok(int nr, int dag, int hvem);    // hen har gått dit og sett nøye etter. Det samme stedet gir ikke det samme to ganger
	void Tegn(Biom b, int dag, uint32_t kast, int hvem); // en utforsker har vært en dag i biomet
	bool Trygg(Biom b) const;                    // boken er full: bygda vet hva som er trygt å spise der
	void Uvaer(const std::vector<Kart::Punkt>& strand, int dag, uint32_t kast); // etter en storm ligger det ting på én av rutene, som skal være kjent strand
	void Morgen(int dag);                        // havet tar tilbake det ingen hentet
	void Skriv(std::ostream& o) const; bool Les(std::istream& i);
};
}
