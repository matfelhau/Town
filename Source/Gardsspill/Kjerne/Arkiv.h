#pragma once
// Lagringsfilene: hva som står i dem, og hvordan de skrives så ingenting går tapt om spillet krasjer midt i. Uten noe fra Unreal og uten Bygd.h.
// En fil er et hode med linjer på formen navn=verdi, og så en eller flere deler. Hver del har navn, lengde og sum, så nye deler (landet, de andre byene)
// kan legges til uten at de gamle endres. Innholdet i en del er bare bytes, så den kan være tekst eller tall. Bygda ligger i delen «bygd», slik Bygd::Lagre skriver den.
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace gard::arkiv
{
constexpr int FORMAT = 1;                    // økes bare når en eldre utgave av spillet ikke lenger kan lese filen riktig

enum class Svar { Hel, Reserve /* den nyeste er ødelagt, men en eldre utgave av samme fil er hel */, Odelagt, Nyere /* laget av en nyere utgave av spillet */, Mangler };

struct Hode
{
	std::string navn, by, linje;             // navnet på lagringen, navnet på bygda, og hvilket spill den hører til
	bool selv = false;                       // lagret av spillet selv
	int dag = 1, aar = 1, tid = 0, folk = 0; // tid er årstiden, 0 til 3
	long long naar = 0;                      // sekunder siden 1970, UTC
};
struct Fil { Hode hode; std::map<std::string, std::string> deler; };

std::string Pakk(const Fil& f);
Svar Pakkut(const std::string& s, Fil& ut);  // Hel, Nyere eller Odelagt. Hodet fylles ut når det kan leses, også når resten ikke kan det

// Mappen lagringene ligger i. Spillet har en ekte, og prøvene en som slutter å virke midt i
struct Disk
{
	virtual ~Disk() = default;
	virtual bool Les(const std::string& navn, std::string& ut) = 0;
	virtual bool Skriv(const std::string& navn, const std::string& s) = 0; // sann først når alt ligger på disken
	virtual bool Flytt(const std::string& fra, const std::string& til) = 0; // helt eller ikke i det hele tatt. til må være ledig
	virtual bool Slett(const std::string& navn) = 0;                        // sann når filen er borte
	virtual bool Finnes(const std::string& navn) = 0;
	virtual std::vector<std::string> Alle() = 0;
};

// «navn» er uten endelse. Hver lagring er navn.town, og forrige utgave av den ligger i navn.town.old
bool Lagre(Disk& d, const std::string& navn, const Fil& f); // false: ingenting er endret for den som skal laste
// godta får se innholdet i en hel fil. Sier den nei, regnes filen som ødelagt, og da brukes reserven når den finnes
Svar Hent(Disk& d, const std::string& navn, Fil& ut, const std::function<bool(const Fil&)>& godta = {});
bool Slett(Disk& d, const std::string& navn);
// Eldre kopier av den automatiske lagringen, for den som trenger å gå flere dager tilbake. Det tas én for hver bolk på KOPIDAGER, og de KOPIER siste beholdes
constexpr int KOPIDAGER = 5, KOPIER = 3;
std::string Kopinavn(const std::string& linje, int dag);
bool Kopier(Disk& d, const Fil& f);          // sann også når bolken alt har en kopi, eller bygda er for ung
std::vector<std::string> Navnene(Disk& d);   // alle lagringene, også dem som ble avbrutt
}
