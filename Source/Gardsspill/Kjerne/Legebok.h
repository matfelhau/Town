#pragma once
// Legeboka i bygda og det hver hjelper kan selv. Oppdiktede plager og urter.
// Kall Natt én gang per pasient om kvelden. Bygda eier lageret og trekker bare det svaret sier er brukt.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <vector>

namespace gard::legebok
{
enum class Plage : int { Maaneuro, Tussefrys, Skyggedrom, Antall };
enum class Urt : int { Solfjol, Stjernedun, Lysblad, Antall };
enum class Rolle : int { Lege, Laerling, Nabo, Antall }; // rekkefølge på vakta
constexpr int PLAGER = int(Plage::Antall), URTER = int(Urt::Antall), VERSJON = 1;
constexpr int OEVET = 4, MED_BOK = 2, UTEN_BOK = 1, PER_TRINN = 10, MED_NOTAT = 20;
constexpr int PROSENT = 100, EKSTRA_TIMER = 2, MAKS_NOTATER = 9999, INGEN = -1;
struct Rad { const char* navn; Urt hjelper; };
inline constexpr Rad PLAGE[] = {
	{"Moon jitters", Urt::Stjernedun},
	{"Sprite chills", Urt::Lysblad},
	{"Shadow dreams", Urt::Solfjol}
};
inline constexpr const char* URT[] = {"Sun frill", "Star down", "Glowleaf"};
inline constexpr int TREFF[] = {60, 40, 20}; // prosent for den som er ny

struct Side
{
	int antall = 0, skrev = INGEN, pasient = INGEN; // siste vellykkede notat om denne plagen
	bool operator==(const Side&) const = default;
};
struct Bok
{
	std::array<Side, PLAGER> sider{};
	bool operator==(const Bok&) const = default;
};
struct Erfaring
{
	std::array<int, PLAGER> trinn{};
	bool operator==(const Erfaring&) const = default;
};
struct Hjelper
{
	int id = INGEN;
	Rolle rolle = Rolle::Lege;
	bool syk = false, vil = true;
	Erfaring kan{};
	bool operator==(const Hjelper&) const = default;
};
struct Besok
{
	int pasient = INGEN;
	Plage plage = Plage::Antall;
	std::array<int, URTER> lager{};
	bool harBok = true; // uten boka kan en verken lese eller skrive
};
struct Svar
{
	int hjelper = INGEN;
	Urt urt = Urt::Antall;
	int brukt = 0, ekstraTimer = 0;
	bool leste = false, hjalp = false, skrev = false;
	bool operator==(const Svar&) const = default;
};

// Vakta inneholder én rad per person. Ved lik rolle velges mest øvd på plagen, så laveste id.
// Bare erfaringen til den som faktisk steller pasienten, endres.
Svar Natt(Bok& bok, std::vector<Hjelper>& vakt, const Besok& b, uint32_t slump);
void Skriv(std::ostream& o, const Bok& bok);
bool Les(std::istream& i, Bok& bok);
void Skriv(std::ostream& o, const Erfaring& e);
bool Les(std::istream& i, Erfaring& e);
}
