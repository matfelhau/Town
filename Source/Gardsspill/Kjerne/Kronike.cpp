#include "Kronike.h"
#include "Tall.h"
#include <algorithm>
#include <istream>
#include <ostream>
#include <tuple>
#include <utility>

namespace gard::kronike
{
static constexpr int UTGAVE = 1, SAMLE = 3, NAVNELENGDE = 512, AAR = 4 * tall::AARSDAGER;
static constexpr const char* TALL[] = {"Zero","One","Two","Three","Four","Five","Six","Seven","Eight","Nine","Ten","Eleven","Twelve"};
static constexpr const char* SKILLE = ". ";
struct Mal
{
	bool vern;
	const char* ukjent;
	const char* forst[2];
	const char* etter[2];
	const char* sted;
	const char* mange[2];
};

// Hvem står mellom de to delene av setningen. Stedsnavnet er valgfritt.
static constexpr Mal TEKST[] = {
	{true, "our settlement", {"We founded ","We established "}, {"",""}, " at ", {" settlements were founded"," settlements were established"}},
	{false, "A child", {"",""}, {" was born"," came into the world"}, " in ", {" children were born"," children came into the world"}},
	{false, "A couple", {"",""}, {" got married"," married"}, " in ", {" couples got married"," weddings took place"}},
	{false, "someone", {"We lost ","We mourned "}, {"",""}, " in ", {" people died"," lives were lost"}},
	{false, "", {"It was a harsh winter","Winter was hard"}, {"",""}, " in ", {" winters were hard"," harsh winters came"}},
	{true, "our neighbours", {"We went to war with ","War broke out with "}, {"",""}, " at ", {" wars broke out"," wars began"}},
	{false, "a building", {"We built ","We finished building "}, {"",""}, " in ", {" buildings went up"," buildings were completed"}},
	{false, "a new stage", {"We reached ","We grew to "}, {"",""}, " in ", {" new stages were reached"," milestones were reached"}},
};
static_assert(sizeof(TEKST)/sizeof(*TEKST) == Antall);

static auto Rang(const Hendelse& h) { return std::tuple{TEKST[h.slag].vern, h.viktighet, h.dag}; }

bool Kronike::Legg(Hendelse h)
{
	if (h.slag < 0 || h.slag >= Antall || h.dag < 1 || h.viktighet < 0 || h.hvem.size() > NAVNELENGDE || h.hvor.size() > NAVNELENGDE) return false;
	if (bok.size() == MAKS)
	{
		auto minst = std::min_element(bok.begin(), bok.end(), [](const auto& a, const auto& b){ return Rang(a) < Rang(b); });
		if (Rang(h) < Rang(*minst)) return false;
		bok.erase(minst);
	}
	auto plass = std::upper_bound(bok.begin(), bok.end(), h.dag, [](int dag, const Hendelse& e){ return dag < e.dag; });
	bok.insert(plass, std::move(h));
	return true;
}

std::string Kronike::Side(int aar) const
{
	const auto samme = [aar](const Hendelse& h){ return (h.dag - 1)/AAR + 1 == aar; };
	int n[Antall] = {};
	for (const auto& h : bok) if (samme(h)) ++n[h.slag];
	std::string side;
	for (const auto& h : bok)
	{
		if (!samme(h) || !n[h.slag]) continue;
		const Mal& m = TEKST[h.slag];
		const int valg = (h.dag % 2 + h.slag) % 2;
		if (!side.empty()) side += SKILLE;
		const int antall = n[h.slag];
		if (antall >= SAMLE)
		{
			side += antall < int(sizeof(TALL)/sizeof(*TALL)) ? TALL[antall] : std::to_string(antall);
			side += m.mange[valg]; n[h.slag] = 0;
			continue;
		}
		side += m.forst[valg];
		if (*m.ukjent) side += h.hvem.empty() ? m.ukjent : h.hvem;
		side += m.etter[valg];
		if (!h.hvor.empty()) { side += m.sted; side += h.hvor; }
	}
	return side;
}

void Skriv(std::ostream& o, const Kronike& k)
{
	o << UTGAVE << ' ' << k.Alle().size() << ' ';
	for (const auto& h : k.Alle()) o << h.slag << ' ' << h.dag << ' ' << h.viktighet << ' '
		<< h.hvem.size() << ' ' << h.hvem << ' ' << h.hvor.size() << ' ' << h.hvor << ' ';
}

static bool LesNavn(std::istream& i, std::string& s)
{
	int n;
	if (!(i >> n) || n < 0 || n > NAVNELENGDE || i.get() != ' ') return false;
	s.resize(size_t(n));
	return i.read(s.data(), n) && i.get() == ' ';
}

bool Les(std::istream& i, Kronike& k)
{
	Kronike ny; int utgave, antall;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> antall) || antall < 0 || antall > MAKS) return false;
	for (int j=0; j<antall; ++j)
	{
		Hendelse h;
		if (!(i >> h.slag >> h.dag >> h.viktighet) || !LesNavn(i, h.hvem) || !LesNavn(i, h.hvor) || !ny.Legg(std::move(h))) return false;
	}
	k = std::move(ny);
	return true;
}
}
