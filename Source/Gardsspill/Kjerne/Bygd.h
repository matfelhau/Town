#pragma once
// Reglene for bygda, uten noe fra Unreal. Folk får en oppgave og løser den selv.
// Hva som er opptatt, regnes alltid ut fra planene folk har akkurat nå. Det lagres aldri for seg, så ingenting kan bli hengende opptatt.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace gard
{
constexpr int DOGN = 1800, NATT = 1400, TIKK = 10; // et døgn er 180 sekunder med 10 tikk i sekundet

enum Vare : int { VED, STEIN, FISK, KAAL, VARER };
enum class Slag : int { Tre, Spire /* stubbe */, Berg, Haug, Lager, Aaker, Tomt, Hus, Baal };
enum class Jobb : int { Ingen, Hogg, Gruve, Fiske, Dyrk, Bygg, Baer, Antall };
enum class Gjor : int { Ingenting, Arbeid, Hent, Lever, Spis, Sov, Gaa };
enum class Fritid : int { Staa, Rusle, Sitt, Prat, Egen /* noe bare denne personen gjør */ };
enum class Grunn : int { Ingen, TrengerOppgave, IngenTraer, IngenStein, IngenVann, IngenAaker, Vokser, IngenTomt, ManglerVed, ManglerStein, FulltLager, IngenLager, IngentingAaBaere, Opptatt };

struct Ting
{
	int id = 0; Slag slag = Slag::Tre; int x = 0, y = 0, b = 1, h = 1;
	int varer[VARER] = {};
	int mengde = 0;      // stein igjen i berget, eller hvor langt en plante har vokst
	int arbeid = 0;      // arbeid igjen på en tomt
	int saadd = 0, vaat = 0;
	Slag blir = Slag::Hus;
	int sum() const { int s = 0; for (int v : varer) s += v; return s; }
};

struct Plan
{
	Gjor gjor = Gjor::Ingenting; Jobb jobb = Jobb::Ingen;
	int maal = -1, rute = -1; // tingen det gjelder, og ruten man står på
	int vare = -1, antall = 0; // det man henter, eller det arbeidet kommer til å gi
	int igjen = 0; bool begynt = false;
};

struct Folk
{
	int id = 0; std::string navn;
	int x = 0, y = 0, tx = 0, ty = 0, steg = 0, stegAlt = 0; // går fra x,y til tx,ty når steg > 0
	Jobb jobb = Jobb::Ingen; int ox = 0, oy = 0; bool gaaDit = false;
	int vare = -1, antall = 0, tilTomt = -1;
	int sult = 9000, plass = 5, neste = 0;
	int evne[int(Jobb::Antall)] = {100, 100, 100, 100, 100, 100, 100}; // prosent fart, øker med øvelse
	Plan plan; Grunn grunn = Grunn::TrengerOppgave;
	Fritid fritid = Fritid::Staa; int friTid = 0, med = -1; // hva man finner på uten arbeid, hvor lenge, og hvem man prater med
	std::vector<int> bane;          // rutene som er igjen, nærmeste sist
	std::map<int, int> unngaa;      // mål som nettopp gikk galt, til hvilket tikk
};

class Bygd
{
public:
	int B = 0, H = 0, tikk = 0;
	std::vector<uint8_t> vann;
	std::map<int, Ting> ting;
	std::vector<Folk> folk;
	long long laget[VARER] = {}, brukt[VARER] = {};

	void Start(int b, int h);                 // tomt land
	void NyDal(uint32_t fro);                 // dag 1: fire folk, bål, et lite lager
	int NyTing(Slag s, int x, int y, int b = 1, int h = 1);
	int NyFolk(const std::string& navn, int x, int y);
	void GiVarer(int id, Vare v, int n);

	// Det spilleren kan gjøre
	Jobb JobbPaa(int x, int y) const;          // hva det betyr å slippe noen her
	bool GiOppgave(int folkId, int x, int y);
	bool GiJobb(int folkId, Jobb j);           // jobben alene: finner selv et sted i nærheten
	bool KanBygge(Slag s, int x, int y) const;
	int Bygg(Slag s, int x, int y);            // Lager, Hus eller Aaker
	bool Fjern(int id);                       // tomt eller åker

	void Tikk();
	bool Natt() const { return tikk % DOGN >= NATT; }
	int Dag() const { return tikk / DOGN + 1; }
	int Antall(Vare v) const;                  // det som ligger på lager
	Folk* Finn(int id);
	bool Fri(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H && !sperret[y * B + x]; }
	const Ting* Paa(int x, int y) const;
	std::string Lagre() const;
	bool Last(const std::string& s);

	static int Rom() { return 150; } // av hver vare, så ved og stein aldri kan stenge maten ute
	static int Senger() { return 4; }
	static void Storrelse(Slag s, int& b, int& h);
	static void Pris(Slag s, int& ved, int& stein);
	static int Moden() { return 2400; }
	static const char* Tekst(Grunn g);          // hvorfor noen ikke kommer videre
	static const char* Tekst(Jobb j);
	std::string Gjoremaal(const Folk& f) const; // hva noen gjør akkurat nå

private:
	std::vector<uint8_t> sperret; std::vector<int> oppslag; int nesteId = 1; uint32_t rng = 1;
	std::vector<int> avst, fra;
	void NyMorgen();
	int Slump(int n);
	void Oppdater();
	void Vandre(const Folk& f);                // avstand fra f til alle ruter
	int Naa(const Ting& t) const;              // beste rute å stå på ved t, eller -1
	bool Bane(Folk& f, int rute);
	bool Unngaas(const Folk& f, int id) const;
	bool Tatt(int id, const Folk& f) const;
	int Ledig(const Ting& lager, int vare, const Folk& f) const;
	int Plass(const Folk& f, int vare) const;  // plass til varen i lagre f kan nå, etter det andre allerede har planlagt
	int Mangler(const Ting& tomt, int vare, const Folk& f) const;
	void Velg(Folk& f); bool VelgJobb(Folk& f, Jobb j, bool mer); bool VelgBaer(Folk& f, bool bareHauger);
	bool Forsyn(Folk& f, int bareTomt); bool Sett(Folk& f, Plan p);
	bool Skritt(Folk& f, int rett, int skraa); void HaFri(Folk& f); int Leie(const Ting& baal, const Folk& f) const;
	void Utfor(Folk& f); void Avbryt(Folk& f, bool unngaa); void LeggNed(Folk& f);
	void Dropp(int x, int y, int vare, int n); int NaermesteFri(int x, int y, bool utenTing) const;
	static int Gir(Jobb j, int& vare);
};
}
