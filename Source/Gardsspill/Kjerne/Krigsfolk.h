#pragma once
// Det krig gjør med folk ved siden av selve slaget: de som nekter, brevene hjem, minnene som ikke slipper, heltene, fangene, legen som hjelper begge sider, folk på flukt, øvelsen til barna, freden to venner får i stand, og steinen med navnene.
// Folk bestemmer selv. Kjenner verken Bygd, Nabo eller Herjing. Sinnet mot byer og fiender er i Hevn, og sorgen over den døde i Person. Varer flyttes aldri her.
#include "Hevn.h"
#include <functional>

namespace gard::krigsfolk
{
using hevn::En; using hevn::Fremmed; using hevn::Hevner; using person::Person;

constexpr int KRIG = person::AAR;               // så lenge etter siste slag er det fortsatt krig, hvis ingen slutter fred
constexpr int SKJULER = 10, FEIG = 12;          // vennen som skjuler en som nekter, blir likt mer. Den som nekter, får høre det av de modige
constexpr int RAAD = 45;                         // det sterkeste rådet et tegn kan gi. Det gjør sjansen for å nekte halvparten så stor, eller halvannen gang så stor, og aldri mer
constexpr int NOLER = 7;                        // fra så mange prosent regnes man blant dem som nøler med å forsvare bygda
constexpr int BREV = 2;                         // dager mellom brevene fra en flokk
constexpr int GLEDE = 2;                        // dager et godt brev varer
constexpr int VENN_FALT = 35, DREPTE = 15, USKYLDIG = 30, SAARET = 20, GJEMTE = 10; // så tungt sitter det, fra 0 til 100
constexpr int PLAGET = 25;                      // fra dette våkner man om natten og skvetter av høye lyder
constexpr int HELT = 3, HELT_DAGER = 3;         // så mange må man ha reddet for å bli feiret av alle
constexpr int LEGE_NEI = 60;                    // så sint på byen at man ikke vil hjelpe en såret derfra
constexpr int TRIVES = 60, ROMMER = 15;         // fra det første vil en fange bli boende, og under det andre stikker de av
constexpr int FANGEHELSE = 40;                  // en såret fange. Synker med FORVERRES om dagen til noen hjelper
constexpr int FORVERRES = 10;
constexpr int VENN_UTE = 40;                    // et vennskap på tvers av byene er sterkt nok til å få slutt på krigen
constexpr int OVE = 30;                         // én øvelse. Glemmes med ett poeng om dagen
constexpr int BARNEHAND = 40, GAMMELHAND = 60;  // prosent av arbeidet til en voksen, når mange er borte

struct Hendelse
{
	enum Slag : int
	{
		Nekter, Skjuler /* a skjuler b */, BrevLest /* a leser et brev fra b høyt */, BrevGjemt /* a gjemmer et brev med dårlig nytt om b */, Funnet /* b fant brevet a gjemte */,
		Hjelper /* a er lege og hjalp fangen */, VilIkke /* a er lege og sa nei */, Dode /* fangen */, Rommer, Blir, Hjem /* fangen gikk hjem */,
		Helt, StilleHelt /* a vil være i fred */, Bedre /* minnene har sluppet a */, Overtar /* barn og gamle gjør arbeidet */, Unnskyld /* a gikk til vennen sin i den andre byen og sa unnskyld */, Fred, Stein, Antall
	} slag = Nekter;
	int a = -1, b = -1, by = -1, tall = 0; std::string fremmed; // fremmed er fangen, eller vennen i den andre byen
};

struct Ute { int flokk = 0, by = -1, gikk = 0, framme = 0; std::vector<int> hvem; std::vector<int> falt; bool meldt = false; bool operator==(const Ute&) const = default; }; // falt: de som er døde der ute, og meldt: et brev om det er sendt
struct Post { int flokk = 0, fra = 0, til = 0, dag = 0; std::vector<int> falt; bool operator==(const Post&) const = default; }; // dag er når det kommer fram
struct Gjemt { int hvem = 0, falt = 0; bool operator==(const Gjemt&) const = default; };
struct Minne { int tyngde = 0, verst = 0; bool operator==(const Minne&) const = default; };
struct Ros { int til = 0; bool stille = false; bool operator==(const Ros&) const = default; }; // dagen feiringen er over
struct Fange { Fremmed hvem; int by = -1; std::string navn; int siden = 0, helse = 100, trives = 30, lege = -1; bool hjulpet = false; bool operator==(const Fange&) const = default; };
struct Venn { int hvem = 0; Fremmed til; int by = -1; std::string navn; int tall = 0; bool operator==(const Venn&) const = default; };
struct Navn { std::string navn; int by = -1, dag = 0; bool operator==(const Navn&) const = default; };

struct Krigsfolk                                // det bygda må lagre
{
	uint32_t rng = 1;
	std::map<int, int> krig;                     // by, og dagen det sist ble slåss
	std::vector<Ute> ute; std::vector<Post> post; std::vector<Gjemt> gjemt;
	std::map<int, int> glad;                     // hvem, og dagen gleden over brevet er over
	std::map<int, Minne> minner; std::map<int, Ros> ros;
	std::vector<Fange> fanger; std::vector<Venn> venner;
	std::vector<Navn> falne, stein;              // de som ikke står på steinen ennå, og de som gjør det
	int ovelse = 0; bool overtar = false;
	bool operator==(const Krigsfolk&) const = default;
};

// ------------------------------------------------ før de går
// Hvem som ikke vil være med. Den som selv vil ha hevn, nekter aldri, og få nekter når det er bygda selv som blir angrepet. Venner skjuler dem, og de modige kaller dem feige
// raad er det tegnene sier hver av dem, fra -RAAD (bli hjemme) til RAAD (bli med)
std::vector<Hendelse> Kalt(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, const std::vector<int>& hvem, int by, bool hjemme, int dag, std::vector<int>& nekter, const std::function<int(int)>& raad = {});
int Nektsjanse(const Krigsfolk& k, const Person& p, int id, const Hevner& h, int by, bool hjemme, int raad = 0); // prosent. 0 for den som vil ha hevn, og for den som ikke er redd i utgangspunktet, uansett råd
// ------------------------------------------------ mens de er ute
void Dro(Krigsfolk& k, int flokk, int by, const std::vector<int>& hvem, int dag, int reise);
void Falt(Krigsfolk& k, int flokk, int id, const std::string& navn, int by, int dag); // en av våre døde i krigen. flokk er -1 når det var hjemme. Navnet kommer på steinen
std::vector<Hendelse> KomHjem(Krigsfolk& k, std::vector<En>& alle, int flokk, int dag); // nå får alle vite hvem som falt, og hvem som visste det
bool Kjent(const Krigsfolk& k, int falt);       // om bygda har fått vite det. Kall person::Dode først da. Et gjemt brev er ikke kjent
bool Overtar(int hjemme, int ute);              // en tredel av de voksne er borte
int Hjelp(const Krigsfolk& k, bool barn, int alder); // prosent av arbeidet til en voksen. alder er i dager. De minste gjør ingenting, og ingen gjør noe når de voksne er hjemme
// ------------------------------------------------ etter et slag
struct Opplevd { int hvem = 0; int drepte = 0, uskyldige = 0, reddet = 0 /* sårede, barn og gamle personen fikk i sikkerhet */; bool saaret = false, gjemte = false; };
std::vector<Hendelse> EtterSlag(Krigsfolk& k, std::vector<En>& alle, const std::vector<Opplevd>& opplevd, const std::vector<int>& falt, int by, int dag);
bool Vaakner(Krigsfolk& k, int id);             // spørres én gang i løpet av natten
bool Skvetter(const Krigsfolk& k, int id);      // av torden, et tre som faller eller en alarm
int Tyngde(const Krigsfolk& k, int id);
// ------------------------------------------------ fanger og leger
void NyFange(Krigsfolk& k, Fremmed hvem, const std::string& navn, int by, bool saaret, int dag);
std::vector<Hendelse> Lege(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, Fremmed fange, int lege, int dag); // legen velger selv, og ikke alle liker svaret. En annen kan spørres etterpå
bool Behandle(Krigsfolk& k, Fremmed fange, bool mat, bool varme); // én gang om dagen for hver
// ------------------------------------------------ folk på flukt, og venner i andre byer
struct Stemmer { int ja = 0, nei = 0; bool Slippes() const { return ja > nei; } };
Stemmer Flukt(const std::vector<En>& alle, const Hevner& h, int by, int antall, int barn, int dagermat); // de voksne stemmer over om de skal slippe dem inn. dagermat er hvor lenge maten rekker
void Mottok(Krigsfolk& k, const std::vector<En>& alle, const Hevner& h, int by, const std::vector<std::pair<Fremmed, std::string>>& gjester); // handelsfolk på besøk, eller våre hos dem
bool Krig(const Krigsfolk& k, int by, int dag);
void Slaass(Krigsfolk& k, int by, int dag);     // et slag mellom bygda og byen
std::vector<Hendelse> Fred(Krigsfolk& k, std::vector<En>& alle, int by, int dag); // fanger går hjem eller blir, og navnene på de falne settes på steinen når det ikke er krig med noen
// ------------------------------------------------ hver dag
void Ov(Krigsfolk& k);                          // barna øver på å finne gjemmestedet. k.ovelse gis til herjing::Slag::ovd
std::vector<Hendelse> NyMorgen(Krigsfolk& k, std::vector<En>& alle, const Hevner& h, int dag); // Unnskyld: kall nabo::Unnskyld, og Fred når svaret er ja. Går det ikke, prøver de igjen senere
void Borte(Krigsfolk& k, int id);               // den som døde eller flyttet
person::Grunn Humor(const Krigsfolk& k, int id, int dag); // det som veier mest. Legges til person::Grunner når poeng ikke er 0

void Skriv(std::ostream& o, const Krigsfolk& k); bool Les(std::istream& i, Krigsfolk& k);
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& b, const std::string& by); // spilltekst. Tom når spilleren ikke får vite det, som når et brev blir gjemt
}
