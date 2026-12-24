#include "Vertshus.h"
#include <algorithm>
#include <iomanip>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::vertshus
{
static constexpr const char* HISTORIER[] = {
	"I once saw a fox cross a frozen lake with a loaf of bread",
	"We found a pear tree growing on the roof of an old mill",
	"A potter gave me a cup that whistles when the tea is hot",
	"I followed a trail of wool and found the whole flock asleep",
	"We camped by a stream that glowed green after dark",
	"A ferryman once took a bag of apples as his fare",
	"At the coast I saw a whale as long as three fishing boats",
	"I know a baker who cuts a slice for every traveller who comes by",
	"We lost our way in the fog and followed a cowbell home",
	"A crow dropped a silver button into my bowl of soup",
	"One spring the river rose high enough to float a boat through the market",
	"I met a shepherd who could tell every lamb by its bleat",
	"We slept in a hayloft and woke to a nest of kittens",
	"A girl showed me how to make a flute from a hollow reed",
	"High in the hills there is a well that never freezes",
	"We saw the first snow fall while the apple trees were still in bloom",
	"I traded my boots for a boat and walked home barefoot",
	"A family of otters took over the old ferry landing",
	"I spent a winter carving wooden birds for a toy shop",
	"At dawn the far hills turned the colour of ripe plums",
	"The inn by the sea has a ship's bell instead of a door knocker",
	"We shared our last cabbage with a hungry goat",
	"A swarm of bees settled in the sleeve of my coat",
	"A farmer let me ride home in a cart full of pumpkins",
	"I saw a bridge of living roots deep in the woods",
	"We counted seven waterfalls on the way to the pass",
	"The oldest house in my village was once a boat",
	"I saw a wolf asleep in the shade of a scarecrow",
	"On the longest day we ate supper in the light of the sun",
	"I found a tiny oak growing inside a cracked clay pot",
	"A fisherman taught me to read the weather in the clouds",
	"We sailed all night and reached the island at sunrise"
};
static_assert(std::size(HISTORIER) >= 30);

int Historier() { return int(std::size(HISTORIER)); }
const char* Historie(int nr) { return nr >= 0 && nr < Historier() ? HISTORIER[nr] : ""; }

struct Terning
{
	uint32_t s;
	size_t Kast(size_t n)
	{
		s += 0x9E3779B9u; uint32_t z = s;
		z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u;
		return (z ^ (z >> 16)) % n;
	}
};

Utfall Kveld(const std::vector<Gjest>& gjester, int mat, int plasser, uint32_t slump)
{
	Utfall u; if (plasser <= 0) return u;
	std::vector<int> ko; const auto samme = [&](int a, int b) { return gjester[size_t(a)].id == gjester[size_t(b)].id && gjester[size_t(a)].reisende == gjester[size_t(b)].reisende; };
	for (int g = 0; g < int(gjester.size()); ++g) if (gjester[size_t(g)].id >= 0 && std::none_of(ko.begin(), ko.end(), [&](int a) { return samme(a, g); })) ko.push_back(g);
	Terning t{slump}; const size_t n = std::min(ko.size(), size_t(plasser));
	for (size_t j = 0; j < n; ++j)
	{
		std::swap(ko[j], ko[j + t.Kast(ko.size() - j)]); const int g = ko[j]; const Gjest& q = gjester[size_t(g)];
		u.inne.push_back(g); if (q.reisende) u.overnatter.push_back(g);
		const bool spiser = q.sulten && int(u.spiser.size()) < mat; if (spiser) u.spiser.push_back(g);
		if (spiser || n > 1) u.gladere.push_back(g);
		if (j % 2 || (j && j + 1 == n)) u.kjent.emplace_back(ko[j - 1], g); // den siste ved et bord med oddetall blir med i forrige par
	}
	if (!u.overnatter.empty()) { u.forteller = u.overnatter[t.Kast(u.overnatter.size())]; u.historie = int(t.Kast(size_t(Historier()))); }
	return u;
}

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Kroer& k)
{
	o << k.hus.size();
	for (const auto& [id, h] : k.hus)
	{
		o << ' ' << id << ' ' << h.gjester.size(); for (const int g : h.gjester) o << ' ' << g;
		o << ' ' << h.sist.dag << ' ' << h.sist.gjester << ' ' << h.sist.reisende << ' ' << h.sist.maaltider << ' ' << h.sist.historie << ' ' << std::quoted(h.sist.forteller) << ' ' << std::quoted(h.sist.fra);
	}
	o << ' ' << k.glad.size(); for (const auto& [id, dag] : k.glad) o << ' ' << id << ' ' << dag;
}

bool Les(std::istream& i, Kroer& k)
{
	Kroer ny; int n = 0; if (!(i >> n) || n < 0 || n > MANGE) return false;
	while (n--)
	{
		int id = 0, m = 0; Hus h; if (!(i >> id >> m) || id <= 0 || m < 0 || m > PLASSER) return false;
		while (m--) { int g = 0; if (!(i >> g) || g < 0 || std::find(h.gjester.begin(), h.gjester.end(), g) != h.gjester.end()) return false; h.gjester.push_back(g); }
		Sist& s = h.sist; if (!(i >> s.dag >> s.gjester >> s.reisende >> s.maaltider >> s.historie >> std::quoted(s.forteller) >> std::quoted(s.fra))) return false;
		if (s.dag < -1 || s.gjester < 0 || s.gjester > PLASSER || s.reisende < 0 || s.reisende > s.gjester || s.maaltider < 0 || s.maaltider > s.gjester || s.historie < -1 || s.historie >= Historier()) return false;
		if (!ny.hus.emplace(id, std::move(h)).second) return false;
	}
	if (!(i >> n) || n < 0 || n > 100000) return false;
	while (n--) { int id = 0, dag = 0; if (!(i >> id >> dag) || id < 0 || dag < 0 || !ny.glad.emplace(id, dag).second) return false; }
	k = std::move(ny); return true;
}
}
