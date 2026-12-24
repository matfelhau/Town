#include "Vertshus.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <set>

namespace gard::vertshus
{
static constexpr int UTGAVE = 1;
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
	Utfall u;
	if (plasser <= 0) return u;
	std::vector<Gjest> ko; std::set<int> sett;
	for (const Gjest& g : gjester) if (g.id >= 0 && sett.insert(g.id).second) ko.push_back(g);
	Terning t{slump};
	const size_t n = std::min(ko.size(), size_t(plasser));
	for (size_t j = 0; j < n; ++j)
	{
		std::swap(ko[j], ko[j + t.Kast(ko.size() - j)]);
		const Gjest& g = ko[j];
		u.inne.push_back(g.id);
		if (g.reisende) u.overnatter.push_back(g.id);
		const bool spist = u.brukt < mat;
		if (spist) ++u.brukt;
		// Et måltid eller en samtale hjelper. Den siste ved et oddetallsbord blir med i forrige par.
		if (g.humor < BEST && (spist || n > 1)) u.gladere.push_back(g.id);
		if (j % 2 || (j && j + 1 == n)) u.kjent.emplace_back(ko[j-1].id, g.id);
	}
	if (!u.overnatter.empty())
	{
		u.forteller = u.overnatter[t.Kast(u.overnatter.size())];
		u.historie = HISTORIER[t.Kast(std::size(HISTORIER))];
	}
	return u;
}

void Skriv(std::ostream& o, const Vertshus& v)
{
	o << UTGAVE << ' ' << v.mat << ' ' << v.plasser << ' ' << v.slump << ' ' << v.gjester.size() << ' ';
	for (const auto& g : v.gjester) o << g.id << ' ' << int(g.reisende) << ' ' << g.humor << ' ';
}

bool Les(std::istream& i, Vertshus& v)
{
	Vertshus ny; int utgave, n; long long slump;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.mat >> ny.plasser >> slump >> n)) return false;
	if (ny.mat < 0 || ny.plasser < 0 || slump < 0 || slump > UINT32_MAX || n < 0) return false;
	ny.slump = uint32_t(slump);
	for (int j = 0; j < n; ++j)
	{
		Gjest g; int reisende;
		if (!(i >> g.id >> reisende >> g.humor) || g.id < 0 || reisende < 0 || reisende > 1 || g.humor < 0 || g.humor > BEST) return false;
		g.reisende = reisende != 0; ny.gjester.push_back(g);
	}
	v = std::move(ny);
	return true;
}
}
