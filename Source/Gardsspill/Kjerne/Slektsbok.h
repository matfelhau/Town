#pragma once
// Slektsboken: alle som har bodd i bygda, hvem de er i slekt med, og livshistorien deres. Den beholdes når noen dør eller drar.
// Leser bare: Folg kalles etter hvert Bygd::Tikk, som Statistikk, og reglene vet ikke om den. Minnene skrives av reglene i Person, og kopieres herfra før de glemmes.
// En ny slags hendelse er én verdi i Linje::Slag, ett tall i Vekt og én setning i Tekst.
#include "Bygd.h"
#include <string_view>

namespace gard::slekt
{
constexpr int LINJER = 40;           // så mye huskes for hver person. Det minst viktige glemmes først
constexpr int GAMLE = 300, LINJER_GAMLE = 12; // er det flere enn GAMLE som er borte, huskes bare det viktigste om dem som har vært borte lengst
constexpr int FAST_JOBB = 1;         // så mange dager må man ha en jobb før den kommer i livshistorien

struct Linje
{
	// Først kommer alle fra person::Minne::Slag, med samme tall. Så kommer de bare boken har
	enum Slag : int { Jobb = 100, Land /* fant et nytt biom */, Laget, Felt, Plantet, Levert, Dro /* flyttet herfra */, Slutt };
	int slag = 0, dag = 0, til = -1;  // til er dagen en jobb tok slutt, eller -1
	int hvem = -1, tall = -1; std::string navn; // den andre. hvem er -1 når det ikke er noen, eller når personen ikke står i boken. tall er som i Minne, og ellers jobben, biomet eller antallet
	bool operator==(const Linje&) const = default;
};

enum class Skjebne : int { Her, Dod, Dro };
struct Blad
{
	std::string navn, figur; utseende::Utseende utseende; bool kvinne = false, barn = false, gammel = false;
	int fodt = 1;                    // dagen man ble født. Kan være før dag 1
	int kom = 1;                     // dagen man kom til bygda eller ble født der
	int mor = -1, far = -1; std::vector<int> partnere; // de man har vært gift med, den siste sist
	Skjebne skjebne = Skjebne::Her; int slutt = 0, av = -1; // dagen man døde eller dro, og person::Dodsfall
	std::vector<Linje> liv;
	int Alder(int dag) const { return std::max(0, (skjebne == Skjebne::Her ? dag : slutt) - fodt); } // i dager
	bool operator==(const Blad&) const = default;
};

// Slekten til én person, i ledd. Innenfor hvert ledd står de eldste først, og bare de som står i boken, er med
struct Tre
{
	int hvem = -1; std::vector<int> besteforeldre /* mors før fars */, foreldre /* mor først */, sosken /* også halvsøsken */, partnere /* den siste først */, barn, barnebarn /* i samme rekkefølge som foreldrene */;
	bool Alene() const { return besteforeldre.empty() && foreldre.empty() && sosken.empty() && partnere.empty() && barn.empty(); }
};
enum class Baand : int { Ingen, Selv, Besteforelder, Forelder, Sosken, Halvsosken, Partner, Barn, Barnebarn };

// Hele slekten etter én person, én rad for hvert ledd, slik den tegnes. x er midten av hvert kort, i hundredeler av bredden på et kort
struct Dynasti
{
	static constexpr int KORT = 100, PAR = 108, SOSKEN = 122, FAMILIER = 150; // bredden på et kort, og fra midten av ett til midten av det neste: hos et par, mellom søsken, og mellom to familier i samme ledd
	struct Plass { int id = -1, ledd = 0, x = 0, gren = 0; /* 0 er stamfaren, ellers grenen fra den første som fikk flere barn, talt fra 1 */ int make = -1; /* plassen til den man er giftet inn hos, eller -1 for dem som er født i slekten */ };
	struct Strek { int fra = 0, til = 0, med = -1; }; // plasser: forelderen som er født i slekten, barnet, og den andre forelderen eller -1
	int stamfar = -1, ledd = 0, venstre = 0, hoyre = 0; std::vector<Plass> folk; std::vector<Strek> barn; // venstre og hoyre er kantene
	int Finn(int id) const { for (size_t i = 0; i < folk.size(); ++i) if (folk[i].id == id) return int(i); return -1; }
};
// Våpenskjoldet til en slekt. Bestemmes av stamfaren alene, så det er likt hver gang og aldri endres
struct Skjold { enum Deling : int { Loddrett, Vannrett, Skraa, Kors, DELINGER }; enum Tegnet : int { Fisk, Tre, Oks, Hammer, Aks, Sol, Maane, Fjell, TEGN }; static constexpr int FARGER = 8; int deling = 0, farge[2] = {}, tegn[2] = {}; bool topp = false; /* huset øverst, for dem som grunnla bygda */ bool operator==(const Skjold&) const = default; };
Skjold Vaapen(const Blad& stamfar);
inline bool Grunnla(const Blad& a) { return a.kom <= 1 && a.fodt < 1; } // var her fra den første dagen

// Alle som hører til her: de hjemme, og så de som er ute og reiser. De siste er ikke med i Bygd::folk så lenge
std::vector<const Folk*> Bosatte(const Bygd& b);

class Bok
{
public:
	void Start(const Bygd& b);       // glemmer alt, og skriver det bygda fortsatt vet
	void Folg(const Bygd& b);        // etter hvert Tikk
	void Gjort(int id, int slag, long long antall); // det statistikken teller. Blir en linje når antallet passerer en av grensene
	std::string Lagre() const; bool Last(std::string_view fil, const Bygd& b); // hele filen. Uten bok, eller når den ikke kan leses, begynner den på nytt og svarer false

	const Blad* Finn(int id) const { const auto i = blad.find(id); return i == blad.end() ? nullptr : &i->second; }
	const std::map<int, Blad>& Alle() const { return blad; }
	Tre Slekten(int id) const;
	int Stamfar(int id) const;       // den eldste i den lengste linjen bakover. Den som er giftet inn og ikke har noen slekt selv, hører til hos den man er gift med
	Dynasti Slekta(int stamfar) const;
	Baand Hva(int fra, int til) const; // hva til er for fra
	std::vector<Linje> Bragder(int id) const; // det man er kjent for, det viktigste først. Bare det bygda vet
	struct Etter { int slag = 0; std::vector<int> hvem; }; std::vector<Etter> Siden(int id) const; // hva som skjedde med de andre etter at noen ble borte: Dode for dem som mistet hen, Mistet når hen dro, Sverget og Hevnet
	std::vector<int> Borte() const;  // de som er døde eller har dratt, den siste først

private:
	struct Naa { int jobb = 0, fra = 1; size_t antall = 0; person::Minne sist; bool operator==(const Naa&) const = default; }; // jobben, dagen den begynte, og hvor langt i minnene boken har lest
	void Minnene(const Bygd& b, int id, const person::Person& p, const std::vector<person::Minne>& h, int fra); void Skriv(Blad& a, Linje l); void Ny(const Bygd& b, const Folk& f); void Vekk(const Bygd& b, int id); void Funnet(const Bygd& b); int Hvem(int selv, const person::Person* p, const person::Minne& m) const; void Spar();
	std::map<int, Blad> blad; std::map<int, Naa> naa; size_t lest = 0; /* hendelser i bygda */ size_t graver = 0; /* så mange graver boken har sett. Lagres ikke, da ser den på alle en gang til */ int borte = 0, sistDag = 1;
};

bool Kjent(const Blad& a, const Linje& l); // et drap er en hemmelighet til bygda har dømt for det
std::string Tekst(const Linje& l);   // engelsk: "Fell in love with Bo". Tomt når slaget er ukjent
std::string Skjebnen(const Blad& a, int aar); // "Died of old age, year 5", "Moved away, year 3", og tomt for dem som bor her
const char* Slektsnavn(Baand b, bool kvinne);
}
