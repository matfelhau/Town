#include "Samling.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::samling
{
constexpr int UTGAVE = 1; constexpr size_t FLEST = 1 << 16; // så mange kan stå i en lagring
static constexpr Regel REGLER[] = { // tidene overlapper ikke, så ingen kan være på to samlinger samtidig
	{55, 70, 4, "Saying goodbye"}, // Begravelse
	{25, 45, 4, "At the market"}, // Marked
	{3, 16, 4, "Saying goodbye"},  // Avreise. Følget går når den er over
	{16, 25, 4, "Welcoming them home"} // Hjemkomst
};
static_assert(sizeof(REGLER) / sizeof(REGLER[0]) == size_t(Slag::Antall));
constexpr bool Overlapper() { for (const Regel& a : REGLER) for (const Regel& b : REGLER) if (&a != &b && a.fra < b.til && b.fra < a.til) return true; return false; }
static_assert(!Overlapper());

const Regel& Regelen(Slag s) { return REGLER[int(s)]; }
const char* Gjoremaal(Slag s) { return Regelen(s).gjor; }
bool Naa(Slag s, int klokke) { return klokke >= Regelen(s).fra && klokke < Regelen(s).til; }

const Samling* Finn(const Tilstand& t, int id, int klokke)
{
	for (const Samling& s : t.liste) if (Naa(s.slag, klokke) && std::binary_search(s.kommer.begin(), s.kommer.end(), id)) return &s;
	return nullptr;
}

bool Inne(const Samling& s, int x, int y) { const int d = std::max(std::abs(x - s.x), std::abs(y - s.y)); return d > 0 && d <= Regelen(s.slag).bredde; }

static void Tall(std::ostream& o, const std::vector<int>& l) { o << l.size() << ' '; for (const int n : l) o << n << ' '; }
static bool Tall(std::istream& i, std::vector<int>& l)
{
	size_t n = 0; if (!(i >> n) || n > FLEST) return false;
	while (n--) { int id = -1; if (!(i >> id) || id < 0 || (!l.empty() && id <= l.back())) return false; l.push_back(id); }
	return true;
}

void Skriv(std::ostream& o, const Tilstand& t)
{
	o << UTGAVE << ' ' << t.sett << ' ' << t.liste.size() << ' ';
	for (const Samling& s : t.liste) { o << int(s.slag) << ' ' << s.x << ' ' << s.y << ' ' << s.meldt << ' '; Tall(o, s.hvem); Tall(o, s.kommer); }
}

bool Les(std::istream& i, Tilstand& t)
{
	int utgave = 0; size_t n = 0; Tilstand ny; if (!(i >> utgave >> ny.sett >> n) || utgave != UTGAVE || ny.sett < 0 || n > size_t(Slag::Antall)) return false; // høyst én av hvert slag om dagen
	while (n--)
	{
		Samling s; int slag = -1, meldt = -1; if (!(i >> slag >> s.x >> s.y >> meldt) || slag < 0 || slag >= int(Slag::Antall) || meldt < 0 || meldt > 1 || !Tall(i, s.hvem) || !Tall(i, s.kommer)) return false;
		s.slag = Slag(slag); s.meldt = meldt != 0; if (s.slag == Slag::Begravelse && s.hvem.empty()) return false; // en begravelse er alltid for noen
		for (const Samling& a : ny.liste) if (a.slag == s.slag) return false;
		ny.liste.push_back(std::move(s));
	}
	t = std::move(ny); return true;
}
}
