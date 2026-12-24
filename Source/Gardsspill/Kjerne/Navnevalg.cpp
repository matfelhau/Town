#include "Navnevalg.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <set>
#include <vector>

namespace gard::navnevalg
{
static bool KanPasse(const Nabo& n) { return n.id >= 0 && n.lever && n.voksen && !n.forelder; }

static int VelgFadder(std::span<const Nabo> naboer)
{
	int best = -1, poeng = -1;
	for (const auto& n : naboer)
	{
		if (!KanPasse(n) || std::max(n.vennA, n.vennB) < person::VENN) continue;
		int sum = std::clamp(n.vennA, 0, MAKS_VENNSKAP) + std::clamp(n.vennB, 0, MAKS_VENNSKAP);
		if (sum > poeng || (sum == poeng && n.id < best)) { best = n.id; poeng = sum; }
	}
	return best;
}

Valg Velg(std::span<const Slekt> familie, const std::string& forslag, std::span<const Nabo> naboer, uint32_t slump)
{
	std::set<std::string> tatt;
	for (const auto& s : familie) if (s.lever) tatt.insert(s.navn);
	std::vector<std::string> savnet, foreslaatt;
	for (const auto& s : familie)
		if (!s.lever && !s.navn.empty() && !tatt.contains(s.navn))
			(s.foreslaatt ? foreslaatt : savnet).push_back(s.navn);

	const auto& minner = foreslaatt.empty() ? savnet : foreslaatt;
	const std::string grunn = forslag.empty() ? RESERVE : forslag;
	std::string navn = grunn;
	if (!minner.empty() && (slump % PROSENT < MINNE || tatt.contains(grunn)))
		navn = minner[slump / PROSENT % minner.size()];
	else
		for (int nr = 2; tatt.contains(navn); ++nr) navn = grunn + std::to_string(nr);
	return {navn, {VelgFadder(naboer), NETTER}};
}

int Fadder(const Oppvekst& barn, std::span<const Nabo> naboer)
{
	for (const auto& n : naboer) if (n.id == barn.fadder && KanPasse(n)) return n.id;
	return -1;
}

Hvile Morgen(Oppvekst& barn, std::span<const Nabo> naboer)
{
	barn.fadder = Fadder(barn, naboer);
	if (barn.netter <= 0) return {};
	--barn.netter;
	for (const auto& n : naboer) if (KanPasse(n) && n.tarVakt) return {PROSENT, n.id};
	return {TROTT, -1};
}

void Skriv(std::ostream& o, const Oppvekst& barn) { o << VERSJON << ' ' << barn.fadder << ' ' << barn.netter << ' '; }
bool Les(std::istream& i, Oppvekst& barn)
{
	int v, fadder, netter;
	if (!(i >> v) || v != VERSJON || !(i >> fadder >> netter)) return false;
	barn = {std::max(-1, fadder), std::clamp(netter, 0, NETTER)};
	return true;
}
}
