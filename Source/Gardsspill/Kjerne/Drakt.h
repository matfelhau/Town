#pragma once
// Setter en figur sammen av løse lag: kropp, ansikt, hår, klær og redskap man har på seg. Lagene kommer fra Content/Bilder/deler.bin, som Verktoy/deler.js lager.
// Kjenner verken bygda eller Unreal: en Drakt og en stilling inn, et ferdig bilde ut. Skjermen tegner hvert bilde én gang og tar vare på det.
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace gard::drakt
{
// Plassene i lagene som får farge først når figuren settes sammen. Samme rekkefølge som PLASS i deler.js
enum class Plass : int { Hud, Haar, Topp, Arm, Lag, Bunn, Sko, Hatt, Skjerf, Haand, Pynt, HudX, Oye, Leppe, HaarX, Ekstra /* arbeidstøyet */, Antall };
constexpr int PLASSER = int(Plass::Antall);
// Stoffene, i samme rekkefølge som TOY i deler.js. Nye legges til sist, for tallene lagres
enum Toy : int { Rod, Korall, Oransje, Sennep, Gul, Gronn, Gront, Bla, Marine, Lilla, Vin, Rosa, Lin, Hvit, Graatre, Bark, Laer, Svart, Messing, Lov, TOYER };
enum class Haarfarge : int { Svart, Morkebrun, Brun, Kastanje, Rod, Blond, Lys, Hvit, Graa };
enum class Monster : int { Ingen, Rute, Strikk, Stripe, Prikk, Islender };
enum class Stilling : int { Vanlig, Blunk, Snakk, Gaa1, Gaa2, Frem, Opp, Sitt, Doser, Skvett, Antall };
constexpr int STILLINGER = int(Stilling::Antall);
Stilling FraEndelse(const std::string& e);           // "_b" og de andre endelsene på figurbildene. Ukjent blir Vanlig

struct Plagg { std::string navn; bool ekstra = false; bool operator==(const Plagg&) const = default; }; // ekstra: tegnes med fargen til arbeidstøyet

// Alt som bestemmer hvordan en person ser ut akkurat nå. Navnene er navn på lag, og tomt betyr ingenting
struct Drakt
{
	char kropp = 'm';                                // k, l slank og f fyldig kvinne. m, t slank, b bred og r rund mann. c barn
	int hud = 0;                                     // 0 er lysest, 100 mørkest
	Haarfarge haar = Haarfarge::Brun; uint32_t iris = 0x5a3a22, leppe = 0xc8404e;
	std::string bak, foran, skjegg, hatt;            // hår bak og foran, skjegg og hatt
	int ansikt = 0, oye = 0, bryn = 0, nese = 0, munn = 0; // utgavene i ansiktsdeler.js. Samme nummer er samme trekk hos kvinner, menn og barn
	bool fregner = false, foflekk = false, smilehull = false, gammel = false, tenner = false;
	int vekst = 1;                                   // barn: 0 liten, 1 vanlig, 2 stor. Voksen: 0 er nesten voksen, og litt kortere. Kroppen blir lengre, og ansiktet er det samme
	int graa = 0, rynker = 0;                        // voksne: hvor grått håret er i prosent, og 1 for de første rynkene. gammel har hvitt hår og alle rynkene
	char erme = 'l'; std::string venstre = "ned", hoyre = "ned"; // l lang, k kort, t tykk. Hvor armene er når de hviler
	std::vector<Plagg> liv;                          // over overkroppen, innerst først
	std::string bein = "bukse"; std::string sko = "sko"; // bukse, kne, kort eller lang. De to siste er skjørt
	std::vector<Plagg> nede;                         // over beina: skjot, tunika, forklened og bord
	bool kappe = false;                              // i fargen til arbeidstøyet
	std::string rygg;                                // skjold, kogger, sekk eller staver, bak kroppen
	std::vector<std::string> hals, pynt;             // skjerf og sjal, og småting helt ytterst
	int farge[PLASSER] = {};                         // Toy. Brukes av Topp, Arm, Lag, Bunn, Sko, Hatt, Skjerf, Pynt og Ekstra
	int hansker = -1;                                // Toy, eller -1 for bare hender
	Monster monster = Monster::Ingen, monsterBunn = Monster::Ingen;
	bool operator==(const Drakt&) const = default;
	std::string Nokkel() const;                      // lik tekst betyr likt bilde
};

bool LangtSkjegg(const std::string& skjegg);         // dekker halsen, så det ikke er plass til skjerf

int Lengde(const Drakt& d);                          // så mange piksler høyere figuren er enn de ferdige bildene av barn og voksne
struct Bilde { int b = 0, h = 0, fotx = 0, foty = 0; std::vector<uint8_t> rgba; }; // foten er der personen står, målt fra hjørnet

class Lager
{
public:
	bool Les(const uint8_t* data, size_t n);         // hele filen
	Bilde Tegn(const Drakt& d, Stilling s) const;
	Bilde Omriss(const Bilde& b) const;              // hvit strek én piksel utenfor figuren, som _k i skog.js
	bool Har(const std::string& navn) const { return deler.count(navn) != 0; }
	std::vector<std::string> Lag(const Drakt& d, Stilling s) const; // navnene på lagene som trengs, til prøven

private:
	struct Rgb { uint8_t r = 0, g = 0, b = 0; };
	struct Rampe { Rgb t[7]; };
	struct Del { int x = 0, y = 0, b = 0, h = 0; std::vector<uint8_t> p; };
	struct Steg { std::string navn; bool ekstra = false; int ned = 0; }; // ned: så mange piksler lavere, og klippet over bakken
	std::vector<Steg> Rekke(const Drakt& d, Stilling s) const;
	static Rgb Bland(Rgb a, Rgb b, double t);
	Rampe Hud(int v) const;
	Rampe Graanet(const Drakt& d) const;             // hårfargen i den alderen
	std::vector<Rampe> grunn, toy; std::vector<Rgb> fast; std::unordered_map<std::string, Del> deler;
};
}
