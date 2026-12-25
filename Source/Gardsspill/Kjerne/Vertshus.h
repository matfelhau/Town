#pragma once
// Kroa: hva som skjer på én kveld, og det som huskes fra den. Kjenner ikke bygda: den får gjestene og ett tall fra Slump(), og svarer med plassen i den listen. Koblingen står i Kro.cpp
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace gard::vertshus
{
// ------------------------------------------------ tallene
constexpr int KRO_VED = 24, KRO_STEIN = 10, ARBEID_KRO = 90000; // det den koster, omtrent som skolen
constexpr int PLASSER = 12, REISENDE = 4;       // gjester på en kveld, og så mange av plassene som reisende kan ta
constexpr int MATDAGER = 5;                     // den serverer bare av det bygda har ut over så mange dager
constexpr int GLAD = 5, GLAD_DAGER = 1;         // poeng i humøret, og så mange dager etterpå det varer
constexpr int MANGE = 1000;                     // flere kroer enn dette er en ødelagt lagring

struct Gjest { int id = -1; bool reisende = false, sulten = false; bool operator==(const Gjest&) const = default; }; // reisende har egne numre

// Alle tallene er plasser i listen over gjester
struct Utfall
{
	std::vector<int> inne, spiser, overnatter;  // i rekkefølgen rundt bordet. Hver i spiser får nøyaktig ett måltid
	std::vector<std::pair<int, int>> kjent;     // de som satt ved siden av hverandre
	std::vector<int> gladere;                   // de som fikk mat eller selskap
	int forteller = -1, historie = -1;          // en av de reisende, og hvilken fortelling
	bool operator==(const Utfall&) const = default;
};
Utfall Kveld(const std::vector<Gjest>& gjester, int mat, int plasser, uint32_t slump);
int Historier();
const char* Historie(int nr);                   // engelsk, eller tom

// Det som huskes. dag er -1 til den første kvelden med gjester
struct Sist { int dag = -1, gjester = 0, reisende = 0, maaltider = 0, historie = -1; std::string forteller, fra; bool operator==(const Sist&) const = default; };
struct Hus { std::vector<int> gjester; Sist sist; bool operator==(const Hus&) const = default; }; // de herfra som har vært innom i kveld, i den rekkefølgen de kom
struct Kroer
{
	std::map<int, Hus> hus;                     // etter id-en til bygningen. Den kommer med når den første gjesten gjør det
	std::map<int, int> glad;                    // hvem som hadde en god kveld, og dagen
	bool Tom() const { return hus.empty() && glad.empty(); }
	bool operator==(const Kroer&) const = default;
};
void Skriv(std::ostream& o, const Kroer& k);
bool Les(std::istream& i, Kroer& k);            // false når noe er galt, og da er k som før
}
