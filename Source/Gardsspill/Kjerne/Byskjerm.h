#pragma once
// Panelene for andre byer: listen over dem, forholdet til dem, handel, gaver, fred og angrep, kortene når noen kommer, og nyhetene.
// Regner ut hva som skal stå hvor, og hva et klikk gjør. Skjermen tegner bare Skjerm::deler og sender musa hit, så alt kan prøves uten Unreal.
// Viser bare det spilleren vet: Vet, nyhetene og flokker som er sett. All tekst er på engelsk. Høyden på flaten er alltid 540, som ellers på skjermen.
#include "Byhandel.h"
#include "Reisende.h"
#include <functional>

namespace gard::byskjerm
{
using namespace nabo;

struct Del
{
	enum Slag : int { Panel, Flate, Tekst, Ikon, Ansikt } slag = Flate;
	double x = 0, y = 0, b = 0, h = 0;           // Tekst og Ikon bruker bare x og y. Ikon står midt i punktet
	uint32_t farge = 0xffffff; float dekning = 1; double str = 1, just = 0 /* 0 venstre, 0.5 midt, 1 høyre */;
	std::string ord; Innbygger hvem;             // teksten, eller navnet på bildet
};
struct Knapp { int nr = 0; double x = 0, y = 0, b = 0, h = 0; bool kan = true; std::string hvorfor; bool Har(double mx, double my) const { return mx >= x && my >= y && mx < x + b && my < y + h; } }; // hvorfor er grunnen til at den ikke kan brukes, og står også i panelet
struct Skjerm { std::vector<Del> deler; std::vector<Knapp> knapper; double x = 0, y = 0, b = 0, h = 0; struct { int by = -1; double x = 0, y = 0, b = 0, h = 0; } bilde /* ledig plass til et bilde av byen. by er -1 når det ikke er noe */; bool Har(double mx, double my) const { return b > 0 && mx >= x && my >= y && mx < x + b && my < y + h; } };

enum class Ark : int { Lukket, Byer, Nytt, Handel, Gave, Fred, Angrep, Besok, Krav, Allianse, Fast /* handel hver årstid */, Reisende /* en reisende som vil noe. by er reisende::Sak::nr */, Hjelp /* en alliert ber om hjelp */, Krig /* gå til krig: hva vi vil, hvem som går, og hva de voksne mener */, Skatt /* en by som betaler skatt til oss */ };
struct Valg // det spilleren holder på med. Lagres ikke
{
	Ark side = Ark::Lukket; int by = -1, rull = 0, stemme = 0 /* den første av de voksne som vises på siden om en allianse eller fast handel */; int gods[GODS] = {}, folk = 0, vakter = 0; Gods vil = Mat; bool skaan = true, tomme = false; int maal = 0 /* det vi vil med krigen, Krigsside::maal */; // tomme: linjen med tomme steder er åpnet
	byhandel::Vilkaar fast;                      // det spilleren vil foreslå
};
// Alt siden om en allianse viser. Bygda fyller den ut, se Forbund.cpp, og bare med det den vet
struct Paktside
{
	struct Stemme { std::string navn; bool ja = false; int poeng = 0; std::string hvorfor; };
	bool kjenner = false, alliert = false, tilbud = false /* de har spurt oss */, underveis = false; int siden = 0, frist = 0, krever = VENN, bytter = 0, byttegrense = 0; // bytter er dem vi har gjort med fiendene deres
	std::string vaar, deres; std::vector<std::string> uvenner; // de to vennene, og byene de ligger i strid med
	std::vector<Stemme> stemmer; int ja = 0, nei = 0; std::string hvorfor; // hvorfor det ikke går nå. Tomt når det går
	int sluttom = -1; std::string blir, styrer; // for en alliert: dager til vi avgjør om den skal sies opp (-1 når ingen har tatt det opp), hvorfor den ikke kan sies opp nå, og hvem som bestemmer hos dem
};
// Det samme for en fast handel, se Fasthandel.cpp. v er avtalen når det finnes en, ellers forslaget med prisen regnet ut
struct Handelsside
{
	byhandel::Vilkaar v; bool avtale = false, slutt = false, venter = false /* de er her, og vi har ikke det vi lovet */, kan = false /* vi har det nå */; int siden = 0, neste = 0, handler = 0, uteblitt = 0; byhandel::Mangel vet;
	std::vector<Paktside::Stemme> stemmer; int ja = 0, nei = 0; std::string hvorfor; // hvorfor det ikke går nå. Tomt når det går
};
// En alliert som ber om hjelp, se Bistand.cpp
struct Hjelpside
{
	bool venter = false, truet = false /* vi har fienden på vei hit selv */, siste = false /* sier vi nei nå, er alliansen over */; std::string mot; int angrep = 0, frist = 0 /* dager igjen */, reise = 1, koster = 0;
	std::vector<std::string> gaar; std::vector<Paktside::Stemme> stemmer; int ja = 0, nei = 0; // de som går hvis det blir avgjort nå, og hva hver mener
};
// Å gå til krig mot en by. Bygda fyller den ut, og bare med det den vet
struct Krigsside
{
	int maal = 0 /* 0 ta mat og varer, 1 skatt */, folk = 0, krigere = 0 /* slik det var sist vi hørte */, alder = 0 /* dager siden */, reise = 1; bool venner = false; std::vector<std::string> urett, gaar; // urett er det de har gjort mot oss
	std::vector<Paktside::Stemme> stemmer; int ja = 0, nei = 0; int frist = -1 /* innbyggerne har foreslått det selv, og går om så mange dager */; std::string hvorfor; // hvorfor det ikke går nå
};
// En by som betaler skatt. uro er 0 til 100, slik det var sist noen var der
struct Skatteside
{
	struct Grunn { std::string ord; bool opp = false; }; int trinn = 1 /* 0 lite, 1 vanlig, 2 mye */, neste = 0, uro = 0, alder = 0; int gods[GODS] = {}; std::vector<Grunn> grunner; bool betaler = false, sluttet = false /* de gir ingenting nå */; bool kan[3] = {true, true, true}; // trinnene de voksne her er med på
	std::vector<Paktside::Stemme> stemmer; int ja = 0, nei = 0;
};
struct Byvenn { Innbygger hvem; std::string vaar; }; // en der som er venn med en her
struct Omgivelser { bool folkene = false; /* folkene bestemmer over handelen, så spilleren kan bare se */ double bredde = 960; double musx = -1, musy = -1; int utstyr = 0; int rom[GODS] = {1 << 30, 1 << 30, 1 << 30} /* ledig plass i lagrene */; std::function<double(const std::string&)> maal; std::function<std::string(const Innbygger&)> navn; std::function<Paktside(int)> pakt; std::function<std::vector<Byvenn>(int)> venner; std::function<Hjelpside(int)> hjelp; std::function<Krigsside(int, int)> krig /* byen og målet */; std::function<Skatteside(int)> skatt; std::function<Handelsside(int, const byhandel::Vilkaar&, bool)> handel /* med stemmene, eller uten */; std::function<std::vector<reisende::Side>()> reisende; }; // maal er bredden på en tekst, og navn kommer fra Folkelag

// Nyhetene spilleren har fått, nyeste sist. Bygda lagrer dem
struct Linje { int dag = 0, hendte = 0, by = -1; Nyhet::Slag slag = Nyhet::Funnet; std::string ord; bool operator==(const Linje&) const = default; };
struct Dagbok { std::vector<Linje> linjer; void Legg(const Verden& v, const Nyhet& n, int dag); void Legg(const Linje& l); void Skriv(std::ostream& o) const; bool Les(std::istream& i); };
constexpr int HUSKER = 60;

uint32_t Tone(Nyhet::Slag s);                    // fargen på beskjeden
bool Gjelder(const Verden& v, const Linje& l);   // om det beskjeden sier, fortsatt er slik. Et tilbud, et krav eller en flokk på vei er over når de har gått eller er kommet fram
bool Haster(Nyhet::Slag s);                      // skal vises før de andre, og i rødt
bool Vant(const Linje& l);                       // et angrep bygda slo tilbake
bool Godt(const Linje& l);                       // og ingen døde: gode nyheter, også når noen ble såret
uint32_t Tone(const Linje& l); bool Haster(const Linje& l); // som over, men vet hvordan angrepet gikk

struct Forhold { const char* navn; uint32_t farge; };
Forhold Forholdet(const Verden& v, int by);      // hva de synes om bygda
std::vector<int> Kjente(const Verden& v, const Bygda& vi); // byene spilleren har hørt om, den nærmeste først

// Radene i listen til venstre: de som venter på svar, så fiender, allierte (også når handelsfolkene deres er her), venner, forsiktige og dem som ikke kjenner oss. Tomme steder ligger i én linje nederst som kan åpnes. Den nærmeste først i hver gruppe
struct Listerad { enum Slag : int { Tittel, By, Tomme } slag = By; int by = -1, antall = 0; const char* navn = ""; uint32_t farge = 0; double Hoyde() const { return slag == Tittel ? 18 : 24; } };
std::vector<Listerad> Byliste(const Verden& v, const Bygda& vi, const Valg& q);

Skjerm Lag(const Verden& v, const Bygda& vi, const Dagbok& d, const Valg& q, const Omgivelser& o);
void Apne(const Verden& v, const Bygda& vi, Valg& q, Ark s, int by = -1); // by -1 er den som er valgt, eller den nærmeste

// Hva klikket gjorde. tar er varene bygda skal ta ut av lageret nå, og faar er det den får. De er alt ført i Verden
struct Svar
{
	enum Hva : int { Ingen, Klikk, Lukket, Sendt /* folk går fra bygda med flokken */, Byttet, Betalt, Nektet, Enig /* sa ja til alliansen de spurte om */, Skatt /* folk er det nye trinnet, eller -1 når de slipper fri */, Siopp /* alliansen */, Avslutt /* det neste byttet i den faste handelen skal være det siste, eller likevel ikke */, Vis /* flytt kameraet til x, y */, Reisende /* svaret til en reisende: by er saken, og folk er svaret */, Tegn /* åpne tegnene, for den som vil påvirke dem som skal gå */, Krig /* gå til krig: folk er målet */ } hva = Ingen;
	int by = -1, flokk = -1, folk = 0, vakter = 0, tar[GODS] = {}, faar[GODS] = {}, x = 0, y = 0; bool fast = false; byhandel::Vilkaar v; // fast: den som ble sendt, spør om handel hver årstid
};
Svar Klikk(Verden& v, const Bygda& vi, const Dagbok& d, Valg& q, const Omgivelser& o); // der musa er nå
void Rull(const Verden& v, const Bygda& vi, const Dagbok& d, Valg& q, int linjer, const Omgivelser& o = {}); // o trengs bare for å rulle i det de voksne sier
}
