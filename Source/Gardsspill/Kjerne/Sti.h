#pragma once
// Stiene folk tråkker. Hver rute husker omtrent hvor mange som går der om dagen, så bare de faste rutene blir stier, uansett hvor gammel bygda er.
#include <algorithm>
#include <iosfwd>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace gard::sti
{
constexpr int VERSJON = 2, MAKS_RUTER = 20000;
constexpr int SKRITT = 100;                      // ett skritt om dagen, i målet slitasjen lagres i
constexpr int MEST = 32, TREGT = 5;              // mer enn MEST skritt om dagen sliter ikke mer. Slitasjen går 1/TREGT mot det som ble gått, hver morgen
constexpr int MAKS_SLITASJE = MEST * SKRITT, MAKS_IDAG = 9999;
constexpr int GAMMEL = 20;                       // ett skritt i lagringer fra versjon 1, som bare ble lagt sammen
enum class Nivaa { Ingen, Trakk, Sti, Vei };
struct Grense { int fra, prosent; };             // fra: skritt om dagen
// Målt i 24 bygder med 10, 40 og 100 folk. En sti som er slitt helt ned og ikke brukes mer, er borte på omtrent et år
inline constexpr Grense grenser[] = {{0,100}, {4,105}, {10,110}, {24,120}};
using Rute = std::pair<int,int>;
class Kart
{
	struct Spor { int slitasje = 0, idag = 0; };
	std::map<Rute, Spor> spor;
	std::set<Rute> nye; // bare dagens nye ruter kan vike når kartet er fullt
	friend void Skriv(std::ostream&, const Kart&);
	friend bool Les(std::istream&, Kart&);
public:
	void Gikk(int x, int y);
	void Morgen(bool vinter = false);            // om vinteren gror ingenting igjen
	void Sett(int x, int y, int slitasje) { if (slitasje > 0 && (Antall() < MAKS_RUTER || spor.count({x, y}))) spor[{x, y}].slitasje = std::min(MAKS_SLITASJE, slitasje); }
	void Glem(int x, int y) { if (spor.erase({x, y})) nye.erase({x, y}); } // noe er bygget eller lagt på ruten
	template <class F> void Rydd(F borte) { std::erase_if(spor, [&](const auto& p) { return borte(p.first.first, p.first.second); }); std::erase_if(nye, [&](const Rute& r) { return !spor.count(r); }); }
	Nivaa Trinn(int x, int y) const;
	int Slitt(int x, int y) const { const auto i = spor.find({x, y}); return i == spor.end() ? 0 : i->second.slitasje; } // i SKRITT, opp til MAKS_SLITASJE
	int Antall() const { return int(spor.size()); }
	template <class F> void Hver(F f) const { for (const auto& [r, s] : spor) f(r.first, r.second, Nivaaet(s.slitasje)); }
	template <class F> void HverSlitt(F f) const { for (const auto& [r, s] : spor) f(r.first, r.second, s.slitasje); } // til skjermen
	static Nivaa Nivaaet(int slitasje);
};
int Fart(Nivaa trinn);
// Rutene en sti skal synes på: bare de mest brukte, én rute bredt, men uten brudd. Der mange går i en liten bygd, er nesten alt slitt, og uten dette blir det én stor jordflate.
// Til skjermen. Reglene og farten bruker hele kartet. fast er ruter som alltid er bar jord, som foran ei dør: stiene får gå inn til dem
struct Sted { Rute rute; int slitasje; };
std::vector<Sted> Smale(const Kart& k, const std::set<Rute>& fast = {});
void Skriv(std::ostream& ut, const Kart& k);
bool Les(std::istream& inn, Kart& k);
}
