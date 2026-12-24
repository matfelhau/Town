#pragma once
// Lager det store kartet: biomer, elver, innsjøer, trær, berg og startstedet. Uten noe fra Unreal og uten Bygd.h.
// Utenfor startområdet lages landet i felt, ett om gangen og i hvilken rekkefølge som helst.
// Samme tall og størrelse gir alltid nøyaktig samme kart, også på en annen maskin: alt regnes med heltall.
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace gard
{
enum class Biom : int { Skog, Eng, Fjell, Myr, Lauvskog, Kyst, Tundra, Blomst, Kloft, Aske, Kjempe, Orken, Regnskog, Kilder, Salt }; // nye legges alltid til sist
constexpr int BIOMER = 4;                    // de fire i startområdet. GARD5 lagrer biom og vadested med dette tallet, så det må aldri endres
constexpr int ALLE_BIOMER = 15;
constexpr int KARTB = 144, KARTH = 102;      // størrelsen på startområdet
constexpr int FELTB = 48, FELTH = 34;        // størrelsen på et felt. Startområdet er 3 x 3 felt

// Trær og berg tegnes større enn ruten sin: et berg er halvannen rute bredt, og en trekrone dekker flere rader bak treet. Derfor trenger de luft.
// Berg ligger samlet i knauser med åpent land mellom, og aldri inntil vann. Et tre står aldri på en av de åtte rutene rundt et berg eller på de tre foran dem.
// dx, dy: hvor treet står, regnet fra berget. Sør er foran
constexpr bool ForNaer(int dx, int dy) { return dx >= -1 && dx <= 1 && dy >= -1 && dy <= 2; }
// Røttene og skyggen til et tre går ut over ruten det står i, så et tre står aldri inntil vann eller et vadested, heller ikke på skrå.
// I ørkenen er sanden det meste. Det som er stort der, kaktuser, palmer og steiner, har alltid så mange ruter mellom seg, og palmene ved vannet litt færre. Tallene er lengste vei bort
constexpr int ORKENLUFT = 3, PALMELUFT = 2, OASE = 3; // OASE er hvor nær vannet det må være for at det skal stå palmer
// Trærne i regnskogen har brede kroner, og kaktuser og døde trær skal ikke stå oppå hverandre. Så mange ruter er det alltid mellom to trær
constexpr int JUNGELLUFT = 2;
// I ørkenen, kildelandet og på saltsletta står hvert berg for seg selv, og er en egen figur. Ellers ligger bergene i knauser
constexpr bool Enkeltberg(Biom b) { return b == Biom::Orken || b == Biom::Kilder || b == Biom::Salt; }
constexpr bool Harfisk(Biom b) { return b != Biom::Kilder && b != Biom::Salt; } // vannet i kildene er for varmt, og saltsjøen er for salt
constexpr int Treluft(Biom b) { return Enkeltberg(b) ? ORKENLUFT : b == Biom::Regnskog ? JUNGELLUFT : b == Biom::Kloft || b == Biom::Aske; }
// Kjempetrærne er over dobbelt så brede, og har to ruter fri til hver side. I regnskogen henger kronen i tillegg høyt over ruten til treet, og ville skjult en elv som går bak det.
// Der er det derfor fem ruter til vannet når det er nord for treet. vaat(dx, dy) sier om det er vann der, regnet fra treet
constexpr int KRONEHOYDE = 5;
template <class V> bool VedVann(Biom b, const V& vaat) { const int n = b == Biom::Kjempe || b == Biom::Regnskog ? 2 : 1, opp = b == Biom::Regnskog ? KRONEHOYDE : 1; for (int dy = -opp; dy <= 1; ++dy) for (int dx = -n; dx <= n; ++dx) if (vaat(dx, dy)) return true; return false; }

// Ved et vadested er det åpent i begge ender, så man ser hvor man kommer over. Gjelder når landet lages; siden kan det vokse til
template <class V> bool VedVad(const V& vad) { for (int dy = -1; dy <= 2; ++dy) for (int dx = -1; dx <= 1; ++dx) if (dx * dx + dy * dy < 5 && vad(dx, dy)) return true; return false; }

struct Kart
{
	struct Punkt { int x = 0, y = 0; };
	struct Sted { int x = 0, y = 0, biom = 0; };                             // midten av et område med ett biom
	struct Elv { std::vector<Punkt> punkter; int bred = 0, forste = 0; };    // forste: hvor på elven det første vadestedet ligger
	struct Sjo { int x = 0, y = 0, rx = 0, ry = 0; uint32_t lag = 0; };
	int B = 0, H = 0; uint32_t fro = 0;
	std::vector<uint8_t> biom;       // Biom per rute, også under vann
	std::vector<uint8_t> vann;       // 1 der ingen kan gå. Passer rett inn i Bygd::vann
	std::vector<uint8_t> vad;        // 1 på vadesteder: grunt vann man går over, så vann er 0 her
	std::vector<uint8_t> sti;        // 1 på dyretråkk fra start til hvert biom, til vannet og til alle fire kantene. Aldri trær eller berg
	std::vector<Punkt> traer, berg;  // én rute hver, aldri i vann, på vadested eller på hverandre
	int sx = 0, sy = 0;              // midten av lysningen, der bålet skal stå. Ellipsen i Lysning er alltid tom, unntatt de tre bergene øst for bålet
	std::vector<Sted> steder; std::vector<Elv> elver; std::vector<Sjo> sjoer; int loft = 0; // det feltene utenfor trenger for å passe til dette kartet

	std::array<int, ALLE_BIOMER> landfra{}; // så mange felt ut hvert av biomene fra og med ørkenen tidligst ligger. Bygder fra før et av dem kom, får det bare i land som er langt fra det som alt er laget

	Biom Paa(int x, int y) const { return Biom(biom[size_t(y) * B + x]); }
	bool Lysning(int x, int y) const { const int a = x - sx, b = y - sy; return a * a + 2 * b * b < 118; } // samme lysning som i NyDal
};

// Minste størrelse er 120 x 85. Mindre tall rundes opp dit
Kart LagKart(uint32_t fro, int b = KARTB, int h = KARTH);

// Ett felt på FELTB x FELTH ruter, med det samme innholdet som Kart. Trær og berg har plass regnet fra feltets hjørne
struct Felt
{
	int fx = 0, fy = 0;
	std::vector<uint8_t> biom, vann, vad, sti;
	std::vector<Kart::Punkt> traer, berg;
	Biom Paa(int x, int y) const { return Biom(biom[size_t(y) * FELTB + x]); }
};

// Felt 0, 0 er midt i startområdet, som går fra -1 til 1 begge veier. Feltets hjørne ligger på rute (fx + 1) * FELTB, (fy + 1) * FELTH
// i startområdets egne tall. start er LagKart(fro) i vanlig størrelse; ta vare på den når det skal lages flere felt.
Felt LagFelt(const Kart& start, int fx, int fy);
Felt LagFelt(uint32_t fro, int fx, int fy);

// Øyene i havet som har midten i dette feltet, i startområdets egne tall. r er omtrent hvor mange ruter det er fra midten til stranden
struct Oy { int x = 0, y = 0, r = 0; };
std::vector<Oy> LagOyer(const Kart& start, int fx, int fy);
// Midten av det nærmeste området med biomet, minst saaLangt ruter fra x, y og innenfor a til b. Alle tall er regnet fra hjørnet av startområdet. Lager ikke noe land. false når det ikke finnes så nær som det letes
bool FinnBiom(const Kart& start, Biom hva, int x, int y, int saaLangt, Kart::Punkt a, Kart::Punkt b, Kart::Punkt& ut);

// Hvor bred stranden er på dette stedet, i hundredels ruter fra vannet, eller 0 der det ikke er strand. Den finnes bare langs havet og store vann, og bare på noen strekninger.
// x og y er i startområdets egne tall. Trær og stein holder seg unna de tre innerste rutene når landet lages, og skogvokteren planter ikke der
int Strandbredde(uint32_t fro, int x, int y, Biom b);

// Hvilken vei vannet i elvene renner. Alt regnes ut fra startområdet, så ingenting av dette lagres. Til tegningen, reglene bruker det ikke
struct Elvelop
{
	explicit Elvelop(std::shared_ptr<const Kart> start);
	Kart::Punkt Ved(int x, int y) const; // retningen i tusendeler, i startområdets egne tall. Lengden er 1000, eller 0 der det ikke er noen elv
private:
	std::shared_ptr<const Kart> start; std::shared_ptr<const void> lag; std::vector<Kart::Elv> elver; // lag er støyen landet er laget av
};
}
