#include "Eie.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <utility>

namespace gard::eie
{
static constexpr int UTGAVE = 1;
static constexpr std::vector<int> Slekt::* REKKE[] = {&Slekt::partner, &Slekt::barn, &Slekt::foreldre, &Slekt::sosken};

bool EierAv(const Hus& h, int person) { return std::binary_search(h.eiere.begin(), h.eiere.end(), person); }

bool Flytt(Hus& h, std::vector<int> husstand, int dag)
{
	if (dag < h.siden) return false;
	std::sort(husstand.begin(), husstand.end());
	husstand.erase(husstand.begin(), std::lower_bound(husstand.begin(), husstand.end(), 0));
	husstand.erase(std::unique(husstand.begin(), husstand.end()), husstand.end());
	if (h.eiere == husstand) return false;
	h.eiere = std::move(husstand); h.siden = dag;
	return true;
}

static bool Arv(Hus& h, const Slekt& s, const std::set<int>& her, int dag)
{
	if (!EierAv(h, s.person)) return false;
	std::vector<int> eiere = h.eiere;
	std::erase(eiere, s.person);
	// Behold andre medeieres rett. En arving som alt eier, stenger også for neste slektsledd.
	for (auto ledd : REKKE)
	{
		const size_t foer = eiere.size();
		for (int id : s.*ledd) if (id >= 0 && id != s.person && her.contains(id)) eiere.push_back(id);
		if (eiere.size() > foer) break;
	}
	return Flytt(h, std::move(eiere), dag);
}

bool Dod(Hus& h, const Slekt& s, const std::set<int>& her, int dag) { return Arv(h, s, her, dag); }
bool Dro(Hus& h, const Slekt& s, const std::set<int>& her, int dag) { return Arv(h, s, her, dag); }

void Skriv(std::ostream& o, const Hus& h)
{
	o << UTGAVE << ' ' << h.id << ' ' << h.siden << ' ' << h.eiere.size() << ' ';
	for (int id : h.eiere) o << id << ' ';
}

bool Les(std::istream& i, Hus& h)
{
	Hus ny; int utgave, antall;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.id >> ny.siden >> antall) || ny.id < 0 || ny.siden < 0 || antall < 0) return false;
	for (int j = 0; j < antall; ++j)
	{
		int id; if (!(i >> id) || id < 0 || (!ny.eiere.empty() && id <= ny.eiere.back())) return false;
		ny.eiere.push_back(id);
	}
	h = std::move(ny);
	return true;
}
}
