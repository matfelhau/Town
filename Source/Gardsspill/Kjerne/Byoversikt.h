#pragma once
// Det byoversikten viser: sakene som venter på et valg, folkene og humøret, forrådet fram til våren, det som kunne vært bedre, og naboene.
// Regner bare ut, og endrer ingenting. Skjermen tegner det i Byflate.cpp. All tekst er på engelsk. En ny sak eller et nytt råd er én funksjon i Byoversikt.cpp
#include "Bygd.h"
#include "Saker.h"

namespace gard::byoversikt
{
// Hva et klikk skal gjøre. Skjermen har én gren for hver
enum class Trykk : int { Ingen, Svar /* til den andre byen */, Hogg, Fisk /* de ledige får jobben */, Bygg, Folk, Person, Byer };

// Hvor lenge forrådet varer. Reglene for det står på skjermen fra før (ASkog::Forraad), så de sendes inn
struct Forraad { bool vinter = false; int dager = 0 /* så lenge det skal vare */, tilVinter = 0, mat = 0, ved = 0, matPerDag = 1, vedPerNatt = 1, manglerMat = 0, manglerVed = 0; };

struct Kort { Trykk gjor = Trykk::Ingen; int antall = 0 /* så mange av de ledige som skal få jobben */; byskjerm::Ark ark = byskjerm::Ark::Lukket; int by = -1; bool fare = false; std::string tittel, frist, tekst, knapp /* tom når det ikke er noe å trykke på */, ikon /* tom når det er fare */; };
struct Raad { Trykk gjor = Trykk::Ingen; int folk = -1; std::string tittel, linje, ikon; }; // folk er den som vises med ansikt, eller -1
struct Hode { int id = 0, humor = 1; };          // humor er 0 misfornøyd, 1 helt greit og 2 glad
struct Gruppe { const char* navn = ""; std::vector<Hode> folk; };
struct Lagerlinje { int klarer = 0, av = 0; bool nok = false; std::string tekst, kort; }; // klarer så mange av de dagene eller nettene det skal vare. kort er det som mangler, der hele teksten ikke får plass
struct Naboby { int by = -1; uint32_t farge = 0; std::string navn, sett, forhold; };
struct Oversikt
{
	std::string tid; int folk = 0, paaReise = 0, hus = 0, senger = 0, humor[3] = {};
	std::vector<Kort> kort; Gruppe grupper[3]; Forraad forraad; Lagerlinje mat, ved; std::vector<Raad> raad; std::vector<Naboby> naboer; bool byer = false; // byer er false når verden ikke har andre byer
};
constexpr int KORT = 3, RAAD = 3;                // høyst så mange av hver
constexpr int VED_PER_DAG = 40, FISK_PER_DAG = 18, FISK_PER_VINTERDAG = 14; // omtrent det én person skaffer på en dag, målt i vanlige bygder. Rådene regner med dette
constexpr int GLAD = 60, GREIT = 40;             // humøret som skal til, som i person::Humornavn

int Humortrinn(int humor);                            // 0, 1 eller 2
Oversikt Lag(const Bygd& b, const Forraad& f, bool liste); // liste er om skjermen har en folkeliste å åpne. I en liten bygd står alle nederst
}
