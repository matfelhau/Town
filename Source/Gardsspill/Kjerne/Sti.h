#pragma once
#include <iosfwd>
#include <map>
#include <set>
#include <utility>

namespace gard::sti
{
constexpr int VERSJON = 1, MAKS_RUTER = 20000, MAKS_SLITASJE = 120, TILBAKE = 1;
enum class Nivaa { Ingen, Trakk, Sti, Vei };
struct Grense { int fra, prosent; };
inline constexpr Grense grenser[] = {{0,100}, {4,105}, {16,110}, {48,120}};
using Rute = std::pair<int,int>;
class Kart
{
	struct Spor { int slitasje = 0; bool brukt = false; };
	std::map<Rute, Spor> spor;
	std::set<Rute> nye; // bare dagens nye ruter kan vike når kartet er fullt
	friend void Skriv(std::ostream&, const Kart&);
	friend bool Les(std::istream&, Kart&);
public:
	void Gikk(int x, int y);
	void Morgen();
	Nivaa Trinn(int x, int y) const;
	int Antall() const { return int(spor.size()); }
	template <class F> void Hver(F f) const { for (const auto& [r, s] : spor) f(r.first, r.second, Trinn(r.first, r.second)); } // til skjermen
};
int Fart(Nivaa trinn);
void Skriv(std::ostream& ut, const Kart& k);
bool Les(std::istream& inn, Kart& k);
}
