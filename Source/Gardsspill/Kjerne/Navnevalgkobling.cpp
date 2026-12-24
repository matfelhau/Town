#include "Navnevalgkobling.h"
#include "Bygd.h"
#include <iomanip>
#include <istream>
#include <ostream>

namespace gard::navnevalgkobling
{
static int Forhold(const Bygd& g, int forelder, int id)
{
	for (const Folk& f : g.folk) if (f.id == forelder)
	{
		auto i = f.person.kjente.find(id);
		if (i != f.person.kjente.end()) return i->second.tall;
	}
	return 0;
}

static navnevalg::Valg Forslag(const Bygd& g, const Bok& bok, const Folk& k, uint32_t fro)
{
	familie::Folkeliste alle;
	for (const Folk& f : g.folk)
		alle.push_back({f.id, f.navn, f.figur, f.kvinne, f.gammel, f.barn, f.alder, f.partner, f.mor, f.far});
	const auto foer = g.Foer();
	std::vector<navnevalg::Slekt> slekt;
	std::vector<navnevalg::Nabo> naboer;
	auto navn = [&](int id, const std::string& vanlig) {
		auto i = bok.barn.find(id);
		return i == bok.barn.end() ? vanlig : i->second.navn;
	};
	for (const Folk& f : g.folk) if (f.id != k.id)
	{
		if (familie::Slekt(alle, k.id, f.id, foer)) slekt.push_back({navn(f.id, f.navn), true});
		naboer.push_back({f.id, true, !f.barn, f.id == k.mor || f.id == k.far,
			Forhold(g, k.mor, f.id), Forhold(g, k.far, f.id)});
	}
	// Bare kjente dødsfall. De som flyttet eller er savnet kan ikke gi et minnenavn.
	for (const auto& grav : g.graver)
		if (familie::Slekt(alle, k.id, grav.hvem.id, foer))
			slekt.push_back({navn(grav.hvem.id, grav.hvem.navn), false});
	return navnevalg::Velg(slekt, k.navn, naboer, fro);
}

std::vector<int> Fodte(const Bygd& g, Bok& bok, uint32_t fro)
{
	std::vector<int> nye;
	for (const Folk& k : g.folk)
		if (k.barn && k.alder == 0 && (k.mor >= 0 || k.far >= 0) && !bok.barn.contains(k.id))
		{
			bok.barn.emplace(k.id, Forslag(g, bok, k, fro ^ (uint32_t(k.id) * 2654435761u)));
			nye.push_back(k.id);
		}
	return nye;
}

void Skriv(std::ostream& o, const Bok& bok)
{
	o << VERSJON << ' ' << bok.barn.size() << ' ';
	for (const auto& [id, v] : bok.barn)
	{
		o << id << ' ' << std::quoted(v.navn) << ' ';
		navnevalg::Skriv(o, v.barn);
	}
}
bool Les(std::istream& i, Bok& bok)
{
	int v, n;
	if (!(i >> v >> n) || v != VERSJON || n < 0 || n > MAKS_BARN) return false;
	Bok lest;
	while (n--)
	{
		int id; navnevalg::Valg valg;
		if (!(i >> id >> std::quoted(valg.navn)) || id < 0 || valg.navn.empty() || valg.navn.size() > MAKS_NAVN ||
			!navnevalg::Les(i, valg.barn) || !lest.barn.emplace(id, std::move(valg)).second) return false;
	}
	bok = std::move(lest);
	return true;
}
}
