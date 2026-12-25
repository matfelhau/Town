#pragma once
// All lyd i spillet, regnet ut i ren C++ uten lydfiler og uten noe fra Unreal. Slik kan prøvene i Tester/lyd_test.cpp høre nøyaktig det spillet spiller.
// Lydeffekt lager én kort lyd, Lydbilde (i Lydbilde.cpp) er naturen og musikken som går hele tiden, og Lytter, Slaglytter og Flokk ser på bygda, et angrep og dyrene og sier hva som skal høres.
#include "Kart.h"
#include "Krigslyd.h"
#include "Landskap.h"
#include "Stemme.h"

#include <cstdint>
#include <functional>
#include <map>
#include <utility>
#include <vector>

namespace gard { class Bygd; namespace herjing { struct Slag; } }

namespace klang
{
constexpr int TAKT = 44100; // prøver i sekundet

enum class Effekt : int
{
	Klikk, Loft, Slipp, Kort, Feil,             // knapper og kort
	Hogg, Hakke, Hamre, Plask, Grav,            // slagene i arbeidet
	Knak, Trefall,                              // treet begynner å falle, og lander
	Plukk,                                      // noen fikk noe i hendene. Tonen stiger når det går tett
	Spis, Fottrinn,
	Maal, Ferdig, NyDag, Kveld, Velkommen,      // mål nådd, bygg ferdig, morgen, natt, ny innbygger
	Kurv, Planting, Gruvehakke, Ambolt, Blasebelg, // hyttene, gruven og smia
	Smidd, Brakk,                               // smeden kjøler ned et ferdig verktøy, og et som ryker
	Horn, Klinge, Stoet, Ramme, Gjennom, Falt, Trygt, // et angrep: alarm, slag, port som blir slått på, port som ryker, noen faller, faren er over
	Tent, Boette, Raser,                        // et hus tar fyr, blir slukket, faller sammen
	Farvel, Sorgklokke,                         // beskjeden om at noen er død, og begravelsen
	Ulvehyl, Knurr, Klynk, Varsko,              // ulvene: hylet, en som truer, og en som løper sin vei. Varsko er vakten som slår alarm for dem
	Torden, Lynnedslag,                         // langt borte, og rett ved
	Hone, Hane, Sau, Lam, Geit, Ku, Hest, Hov, Hund, Katt, Rotte, Gaas, Orn, Bjorn, // dyrene. Hov er ett skritt
	And, Frosk, Kvitter, Vinger, Rev,           // dyrene i naturen: småfugler som sitter, og en flokk som letter
	Snork, Gjesp, Skje, Vask, Doer, Vinsj, Uhell, // behovene: søvn, trøtt, suppe, vann, døra på utedoen, brønnen, og den som ikke rakk det
	Venner, Uvenner,                            // to er blitt nære venner, eller uvenner
	Klokker, Jubel, Frieri, Spedbarn,           // bryllupet, folk som jubler og klapper, et ja, og en nyfødt
	Handel, Vogn, Reisende,                     // varer bytter eier, en kjerre som ruller, og bjella til noen som kommer
	TegnFugl, TegnDrom, TegnIld, Tolket,        // tegnene fra ånden, og en som tror på det hen så. De tre første har den samme lille melodien
	Allianse, Brutt, Sendebud,                  // en by har sagt ja, løftet er brutt, og en som står og venter på svar
	PortOpp, PortIgjen, Murbrudd,               // porten åpnes, stenges, og et stykke av muren som gir etter. Gjennom er når porten ryker
	Morter, Frisk,                              // legen knuser urter, og en som er frisk igjen
	Skaal, Krus, Benk,                          // kroa: krus mot krus, ett som settes ned, og en benk som skraper mot gulvet
	SkrittStein, SkrittPlanke, Brostein,        // skritt på steinvei og på bru, og en stein som legges og bankes fast
	Gnag, Hjelpere,                             // rotter som gnager i lageret, og luren og skrittene til allierte som kommer
	Avmarsj,                                    // noen herfra drar i krig: rolige trommeslag som går sin vei, og en lav lur
	Skvulp, Baatklokke, Fortoyd, Seil,          // vannet mot stolpene under brygga, og handelsbåten: skipsklokka, treverk mot treverk, og seilet når den drar
	Avslag, Stillehjem,                         // løperen går uten hjelp, og de er hjemme igjen, men ikke alle
	Leder, Styreform, Stemt, Protest, Oppror,   // den som styrer byen: en ny, en ny måte å styre på, et valg som er avgjort, folk som står på torget, og et opprør
	Krigstale, Fjernkamp,                       // folk vil i krig: staver mot bakken, og en kamp så langt borte at bare trommene når hjem
	Antall
};
constexpr int PLUKKTRINN = 8;

/** Hvor mange utgaver lyden har. Lyder som gjentas, har flere, så de ikke høres ut som en maskin. */
int Utgaver(Effekt e);
/** Én ferdig lyd i mono, fra -1 til 1. */
std::vector<float> Lydeffekt(Effekt e, int utgave);

/** Hva som er rundt kameraet, alt fra 0 til 1. */
constexpr int BIOMSLAG = gard::ALLE_BIOMER;
struct Omgivelser { float skog = 0.0f, vann = 0.0f, baal = 0.0f, natt = 0.0f, vinter = 0.0f, brann = 0.0f, regn = 0.0f, storm = 0.0f, folkeliv = 0.0f; /* folkeliv er en annen by like ved. */ /* regn er fra yr til styrtregn */ float biom[BIOMSLAG] = {}; /* hvor stor del av landet rundt som er av hvert slag. Bare nuller er skog */ Omland land; /* se Landskap.h */ };

enum class Stykke : int { Dag, Natt, Forside, Sorg, Fare, Fest, Antall };

struct Tilfeldig
{
	uint32_t s;
	explicit Tilfeldig(uint32_t fro) : s(fro ? fro : 1u) {}
	float Null1() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s >> 8) / 16777216.0f; }
	float Mellom(float a, float b) { return a + (b - a) * Null1(); }
	float Stoy() { return Null1() * 2.0f - 1.0f; }
};

/** Bakgrunnen: naturen der kameraet er, og ett musikkstykke om gangen med stille pauser mellom. */
class Lydbilde
{
public:
	explicit Lydbilde(uint32_t fro = 1);
	/** Ønsket styrke fra 0 til 1. Alt glir mykt dit. */
	void Sett(const Omgivelser& o, float natur, float musikk, Stykke stykke);
	/** Lager neste bit i stereo: venstre, høyre, venstre, ... */
	void Fyll(float* ut, int antall);

private:
	struct Tone { double fase = 0.0, skritt = 0.0; float styrke = 0.0f, fall = 0.0f, side = 0.0f, alder = 0.0f, lengde = 0.0f, inn = 0.0f; int klang = 0; };
	struct Fugl { int slag = 0, stavelse = 0, antall = 0; float side = 0.0f, avstand = 0.0f, hz = 0.0f, t = 0.0f, lengde = 0.0f, pause = 0.0f; double fase = 0.0; };
	struct Knitter { float styrke = 0.0f, fall = 0.0f, side = 0.0f, b1 = 0.0f, b2 = 0.0f, a = 0.0f; };

	void Slaa(int midi, float styrke, float sekunder, int klang, float side);
	void Steget();
	void Musikken(float& v, float& h);
	void Naturen(float& v, float& h);

	enum Lag : int { VIND, HUL, BEKK, BOLGER, BAAL, BRANN, FUGLER, MAAKER, FROSK, INSEKT, RUMLE, SIRISS, UGLE, REGN, STORM, FOLKELIV, LAGENE };
	float maal[LAGENE] = {}, naa[LAGENE] = {};
	float maalNatur = 0.0f, maalMusikk = 0.0f, natur = 0.0f, musikk = 0.0f;
	Landskapslyd land;
	Stykke maalStykke = Stykke::Dag, stykke = Stykke::Dag;
	Tilfeldig r;
	Tone toner[28];
	int prove = 0, steg = 0, pause = 0; float toning = 1.0f;
	std::vector<float> ekkoV, ekkoH; int ekkoplass = 0; float ekkoMykV = 0.0f, ekkoMykH = 0.0f;
	float vindV = 0.0f, vindH = 0.0f, vindV2 = 0.0f, vindH2 = 0.0f, kast = 0.5f, kastMaal = 0.5f; int kastIgjen = 0;
	float bekkV = 0.0f, bekkH = 0.0f, bekkBunn = 0.0f; float boble = 0.0f, bobleHz = 0.0f, bobleSide = 0.0f; double bobleFase = 0.0;
	float glo = 0.0f, glo2 = 0.0f; Knitter knitter[4];
	Fugl fugler[3]; int fuglVent[3] = {}; double sirissFase[2] = {}; double sirissTid[2] = {};
	int ugleVent = 0; float ugleTid = -1.0f; double ugleFase = 0.0;
	float hulLav[2] = {}, hulBaand[2] = {}, hulHz = 420.0f, hulMaal = 420.0f; double bolgeTid = 0.0; float bolgeV = 0.0f, bolgeH = 0.0f, bolgeMyk = 0.0f;
	double froskTid[2] = {}, froskFase[2] = {}, bieFase = 0.0; float bieTid = 0.0f, bieSide = 0.0f, rumle = 0.0f, rumle2 = 0.0f, ild = 0.0f, ild2 = 0.0f;
	float regnV = 0.0f, regnH = 0.0f, regnBunn = 0.0f, stormLav[2] = {}, stormBaand[2] = {}; struct Draape { float styrke = 0.0f, skritt = 0.0f, fase = 0.0f, side = 0.0f; } draaper[6];
	struct Sorl { float hz = 0.0f, maalHz = 140.0f, fase = 0.0f, styrke = 0.0f, maal = 0.0f, lav[2] = {}, baand[2] = {}, a = 500.0f, b = 1300.0f; int igjen = 0; } sorl[5]; float dunk = 0.0f, dunkFase = 0.0f, dunkHz = 300.0f, dunkSide = 0.0f; int dunkVent = 0, dunkIgjen = 0;
};

/** Følger bygda fra bilde til bilde. Leser bare, og endrer aldri noe i reglene. */
class Lytter
{
public:
	struct Hendelse { Effekt lyd; float styrke; };
	struct Replikk { int folk; Stemme stemme; float sliten, styrke; uint32_t fro; float varme; };
	/** kx og ky er midten av kameraet i ruter. klokke er skjermens tid, som også styrer munnen til dem som prater. Hendelsene er det som skal høres akkurat nå. */
	void Folg(const gard::Bygd& b, double kx, double ky, double dt, double klokke, std::vector<Hendelse>& hendelser);
	/** Det som blir sagt akkurat nå, sterkest først. Aldri flere enn to stemmer om gangen. */
	const std::vector<Replikk>& Replikker() const { return replikker; }
	/** Sekunder hver får snakke før den andre svarer. Samme tall som i TegnFolk. */
	static constexpr double TUR = 2.4;
	const Omgivelser& Rundt() const { return rundt; }
	/** Hvor nær kameraet er en begravelse eller en avskjed som er i gang, fra 0 til 1. Da spilles den stille musikken. */
	float Avskjed() const { return avskjed; }
	/** Hva to id-er er for hverandre, fra -1 (uvenner) til 1 (nære venner). Bestemmer tonen når de prater. Uten den er alle nøytrale. */
	std::function<float(int, int)> forhold;
	/** Hva folk går på i en rute. Bestemmer lyden av skrittet. Uten den er alt mark. */
	enum class Underlag : int { Mark, Stein, Planke };
	std::function<Underlag(int, int)> underlag;

private:
	struct Sett { int x = 0, y = 0; bool spiser = false; double neste = 0.0, arbeid = 0.0, pust = 0.0; long long tur = -1; };
	void Se(const gard::Bygd& b, double kx, double ky);
	std::map<int, Sett> folk; long long sett = -1; // sett: hvor langt den har lest i endringene
	int sistTikk = -1; bool varNatt = false; double tid = 0.0, nesteSe = 0.0, nesteSnork = 0.0;
	Omgivelser rundt; std::vector<Replikk> replikker; bool ringt = false, jublet = false, ventet = false; float avskjed = 0.0f; Krigslyd krig; double nesteBytte = 0.0; // ringt: klokken har slått for denne begravelsen. jublet: de som kom hjem, er ønsket velkommen. ventet: noen skulle dra i krig, og hadde ikke gått ennå
};

/** Følger et angrep fra tikk til tikk, på samme måte. Leser bare. */
class Slaglytter
{
public:
	/** kx og ky er midten av kameraet, i rutene til utsnittet slaget skjer på. */
	/** ute: våre angriper en annen by. Da er ikke alarmen vår, og ingenting høres hjemme. */
	void Folg(const gard::herjing::Slag& s, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser, bool ute = false);
	float Brann() const { return brann; } // hvor mye det brenner nær kameraet, 0 til 1
	bool Fare() const { return fare; }    // fra alarmen går eller det første slaget faller, til de snur

private:
	struct Mann { int liv = 0; bool oppe = false; double neste = 0.0; }; struct Bygg { bool brenner = false, nede = false; };
	std::map<std::pair<int, bool>, Mann> folk; std::map<int, Bygg> hus;
	int sistTikk = -1, mur = -1; bool alarm = false, snur = false, ferdig = false, kjent = false, fare = false; float brann = 0.0f; double tid = 0.0, nesteMur = 0.0;
};

/** Bestemmer når hvert dyr sier noe, så en flokk høres levende ut uten at alle roper samtidig. */
class Flokk
{
public:
	struct Dyr { int id; Effekt lyd; double x, y; bool uro; /* redd, sulten eller varsler: roper mye oftere */ };
	/** dyr er alle som er i nærheten av kameraet. x, y, kx og ky er i ruter. Hanen galer når natten er over, og sover ellers til da. */
	void Folg(const std::vector<Dyr>& dyr, double kx, double ky, double dt, bool natt, std::vector<Lytter::Hendelse>& hendelser);

private:
	std::map<int, double> neste; Tilfeldig r{4711}; double tid = 0.0, stille = 0.0; bool varNatt = false, begynt = false;
};

/** Lydene fra dem som dekker et behov et bestemt sted. Bestemmer selv takten, og hva som høres når noen begynner og er ferdig. Søvn og vanlig spising hører Lytter av seg selv. */
class Hverdag
{
public:
	enum class Gjor : int { Spiser /* ved et bord */, Vasker, Do, Bronn };
	struct En { int id; Gjor gjor; double x, y; };
	/** alle er de som holder på akkurat nå. x, y, kx og ky er i ruter. */
	void Folg(const std::vector<En>& alle, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser);

private:
	struct Sett { Gjor gjor; double x, y, neste; }; std::map<int, Sett> folk; Tilfeldig r{991}; double tid = 0.0;
};
}
