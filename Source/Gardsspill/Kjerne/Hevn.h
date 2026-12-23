#pragma once
// Det krig gjør med dem som er igjen: sinne mot en by og mot en bestemt fiende, barn som husker hvem som tok foreldrene, og folk som mister tilliten til sine egne når de går løs på forsvarsløse.
// Kjenner verken Bygd, Nabo eller Herjing. Sorgen over den døde er i Person (Dode), og her er bare sinnet. Ingenting er tilfeldig.
#include "Person.h"
#include <compare>

namespace gard::hevn
{
using person::Person;

constexpr int BARN = 20, GAMMEL = 10;           // så mye sintere blir alle når offeret var et barn eller gammel. Sinne går fra 0 til 100
constexpr int NAERMEST = 80, FAMILIE = 70, NAER_VENN = 50, VENN = 30, BYGD = 6; // partner, foreldre og barn, resten av familien, venner, og alle andre
constexpr int HUSKER = 40;                      // så sint må man bli for å huske hvem det var, og ikke bare hvilken by
constexpr int GLEMMER_BY = 1, GLEMMER_FIENDE = 2; // dager per poeng sinnet går ned. Mot en bestemt fiende varer det i mange år
constexpr int LOFTE = 50, SVERGET = 80;         // den som mistet en forelder som barn, blir aldri mindre sint enn LOFTE, og er minst så sint som SVERGET den dagen han blir voksen
constexpr int HEVN = 60;                        // fra dette vil man ha hevn: det tynger humøret, og man synes ikke synd på noen i den byen
constexpr int UFORSONLIG = 70;                  // så sint på en bestemt fiende at man ikke godtar freden
constexpr int ERKEFIENDE = 150;                 // så mye sinne til sammen gjør noen til hele bygdas erkefiende
constexpr int SKAM_BARN = 30, SKAM_GAMMEL = 20, SKAM_MAKS = 60; // tillit den mister som drepte noen forsvarsløse, og det meste etter ett slag
constexpr int MOT_BY = 10, MOT_FIENDE = 20;     // det meste sinnet legger til motet i kamp

// En i en annen by, som nabo::Innbygger. nr begynner på 1, og 0 betyr at ingen så hvem det var
struct Fremmed { uint32_t fro = 0; int nr = 0; auto operator<=>(const Fremmed&) const = default; };

struct En                                       // en som bor her
{
	int id = 0; std::string navn; Person* hvem = nullptr; bool voksen = true;
	int partner = -1; std::vector<int> foreldre, barn, familie; // familie er søsken og andre slektninger
};
struct Tap { int offer = 0; std::string navn; bool barn = false, gammel = false; Fremmed av; std::string avNavn; }; // en av våre som ble drept
struct Udaad { int hvem = 0; bool barn = false; };  // en av våre drepte et barn, ellers en gammel, i en annen by

struct Hendelse
{
	enum Slag : int { Husker /* a er et barn som så hvem som tok forelderen */, Sverget /* a er blitt voksen og vil hevne forelderen */, Erkefiende, Mistillit /* folk vender seg mot a */, Hevnet /* a er -1 når ingen av våre gjorde det */, Uforsonlig /* a godtar ikke freden */, Antall } slag = Husker;
	int a = -1, by = -1; Fremmed fiende; std::string offer, fiendeNavn;
};

struct Fiende
{
	Fremmed hvem; int by = -1; std::string navn; int sinne = 0;
	std::string offer; int tyngst = 0, dag = 0; // den man savner mest av dem fienden drepte
	bool lofte = false, sverget = false;        // mistet en forelder som barn, og har sagt det som voksen
	bool operator==(const Fiende&) const = default;
};
struct Sinne { std::map<int, int> by; std::vector<Fiende> fiender; bool operator==(const Sinne&) const = default; };
struct Hevner { std::map<int, Sinne> folk; Fremmed erkefiende; bool operator==(const Hevner&) const = default; }; // det bygda må lagre

// ------------------------------------------------ det bygda melder
// Etter et slag. Kall den før person::Dode, for den bruker vennskapet til de døde. De døde kan være med i alle, men føler ingenting
std::vector<Hendelse> EtterSlag(Hevner& h, std::vector<En>& alle, const std::vector<Tap>& tap, int by, int dag);
std::vector<Hendelse> Skam(Hevner& h, std::vector<En>& alle, const std::vector<Udaad>& gjort, int by, int dag);
std::vector<Hendelse> NyMorgen(Hevner& h, std::vector<En>& alle, int dag);
std::vector<Hendelse> Fred(Hevner& h, const std::vector<En>& alle, int by); // sinnet mot byen går ned, men ikke hos den som ikke kan tilgi
std::vector<Hendelse> FiendeDod(Hevner& h, std::vector<En>& alle, Fremmed fiende, int drapsmann, int dag); // drapsmann er en av våre, eller -1
void Borte(Hevner& h, int id);                  // den som døde eller flyttet

// ------------------------------------------------ det andre kan spørre om
int MotBy(const Hevner& h, int id, int by); int MotFiende(const Hevner& h, int id, Fremmed f); // 0 til 100
int Mot(const Hevner& h, int id, int by, const std::vector<Fremmed>& motstandere); // legges til herjing::Kar::mot
int Stemning(const Hevner& h, const std::vector<En>& alle, int by); // hvor sinte de voksne er på byen i snitt
struct Rival { Fremmed hvem; int by = -1; std::string navn; int sinne = 0, folk = 0; }; // folk er hvor mange som hater ham
Rival Erkefienden(const Hevner& h);             // folk er 0 når bygda ikke har noen
person::Grunn Humor(const Hevner& h, int id);   // legges til person::Grunner når poeng ikke er 0

void Skriv(std::ostream& o, const Hevner& h); bool Les(std::istream& i, Hevner& h);
std::string Tekst(const Hendelse& h, const std::string& a, const std::string& by); // spilltekst. a er navnet på personen
}
