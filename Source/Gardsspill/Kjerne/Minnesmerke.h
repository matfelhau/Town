#pragma once
// Minnesmerket etter sykdom. Bygda melder bare tap fra utbruddet og forteller hvem som går forbi.
#include <cstdint>
#include <iosfwd>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace gard::minnesmerke
{
constexpr int VERSJON = 1, ROLIGE_DAGER = 3, PROSENT = 100;
constexpr int MAKS_NAVN = 96, MAKS_TAP = 100000, MAKS_FORBI = 10000;
enum class Baand : int { Kjent, Venn, Familie, Antall };
inline constexpr int STANSER[] = {20, 55, 85}; // prosent når personen har tid
struct Tap { int id; std::string navn; bool bekreftet; };
struct Rad
{
	std::string navn;
	int dag = 0; // 0 mens navnet venter, ellers dagen det ble hogd inn
	bool operator==(const Rad&) const = default;
};
struct Merke
{
	int dag = 0, rolig = 0, reist = 0; // reist er dagen for den første innskriften
	std::map<int,Rad> rader;
	std::set<int> passert; // også den som gikk videre, velger bare én gang i dag
	bool operator==(const Merke&) const = default;
};
struct Nytt
{
	bool reist = false;
	std::vector<int> navn; // bare de nye, i rekkefølge etter id
	bool operator==(const Nytt&) const = default;
};
struct Minne { int id; Baand baand; };

// Kall hver morgen med dagens status og kjente tap. Gamle oppføringer kan sendes igjen.
// Et nytt utbrudd utsetter nye navn, men ingen navn tas ned. Ingen varer flyttes.
Nytt Morgen(Merke& m, int dag, bool utbrudd, const std::vector<Tap>& tap);
const Rad* Innskrift(const Merke& m, int id); // bare synlige navn
// På første passering om dagen, med den forbipasserendes egne minner og ett tall fra Slump().
// Gir id til den som blir husket, eller -1 når personen går videre uten å stanse.
int Forbi(Merke& m, int hvem, bool tid, const std::vector<Minne>& minner, uint32_t slump);
void Skriv(std::ostream& o, const Merke& m);
bool Les(std::istream& i, Merke& m);
}
