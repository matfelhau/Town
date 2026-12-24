#pragma once
// Én post per bolighus. Bygda bestemmer hvem som bor der. Lageret får aldri en post.
#include <iosfwd>
#include <set>
#include <vector>

namespace gard::eie
{
struct Hus
{
	int id = 0;
	std::vector<int> eiere; // én oppføring per medeier, i nummerorden. Tomt betyr felles.
	int siden = 0;          // dagen dagens eiere overtok
	bool operator==(const Hus&) const = default;
};
struct Slekt { int person = -1; std::vector<int> partner, barn, foreldre, sosken; };

bool EierAv(const Hus& h, int person);
bool Flytt(Hus& h, std::vector<int> husstand, int dag); // overfør til ny husstand, eventuelt tilbake til fellesskapet
// Kall for hvert hus ved dødsfall eller utflytting. Her er id-ene til alle som fortsatt er i bygda,
// også barn. Slektslisten kan inneholde personer som for lengst er borte. Svarer om eierlisten endret seg.
bool Dod(Hus& h, const Slekt& s, const std::set<int>& her, int dag);
bool Dro(Hus& h, const Slekt& s, const std::set<int>& her, int dag);

void Skriv(std::ostream& o, const Hus& h);
bool Les(std::istream& i, Hus& h);
}
