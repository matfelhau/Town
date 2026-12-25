#pragma once
// Krøniken om bygda: det viktigste som har hendt, år for år, det bygda er kjent for, og slektene som bor her.
// Lagrer ingenting og endrer ingenting. Alt leses fra det som alt huskes: slektsboken, årboken, boken om byene, og nyhetene derfra. Skjermen tegner det i Kronikeflate.cpp.
// En ny slags hendelse er én verdi i Slag, én linje i Slagene og de linjene i Lag som finner den. All tekst er på engelsk.
#include "Statistikk.h"

namespace gard::byhistorie
{
enum class Slag : int { Grunnlagt, Kom, Fodt, Par, Mester, Dod, Drept, Savnet, Dro, Dom, Land, By /* funnet eller hørt om */, Angrep, Krav, Vennlig /* fred, hjelp og allianser */, Uvennlig, Bygd, Vinter, Antall };
struct Hendelse { Slag slag = Slag::Kom; int dag = 1, tid = 0 /* årstiden, 0 er våren */, by = -1 /* byen et slag eller en nyhet gjelder */; std::string tekst; std::vector<int> hvem; /* nummer i slektsboken, i samme rekkefølge som i teksten */ bool operator==(const Hendelse&) const = default; };
struct Aar { int aar = 1; std::string tittel; std::vector<Hendelse> hendt; bool operator==(const Aar&) const = default; };
struct Kjent { Slag slag = Slag::Grunnlagt; std::string tekst; bool operator==(const Kjent&) const = default; };
struct Familie { int stamfar = -1; std::string navn; std::vector<int> her; /* de som bor her nå, den eldste først */ bool operator==(const Familie&) const = default; };
struct Krav { const char* navn = ""; int har = 0, av = 0; /* har er aldri mer enn av */ bool operator==(const Krav&) const = default; };
struct Historie { int trinn = 0; /* bytrinn::Trinn */ std::vector<Krav> neste; /* det som trengs for det neste, tomt for en storby */ int morgener = 0; /* så mange igjen når alt er på plass, ellers 0 */ int dager = 1; std::vector<Aar> aar; /* alle årene, det første først */ std::vector<Kjent> kjent; std::vector<Familie> familier; /* den største først */ slekt::Skjold vaapen; };

constexpr int LINJER_I_AARET = 9;    // er det flere, vises de viktigste
constexpr int KJENT = 3;             // høyst så mange ting er bygda kjent for
constexpr int NAVN = 3;              // så mange navn før det blir "and 4 others"
constexpr double MANGE_SULTNE = 1.0; // minst så mange, og en firedel av folkene, må være sultne eller kalde i snitt gjennom vinteren før den huskes for det

Historie Lag(const Bygd& b, const stat::Statistikk& s);
}
