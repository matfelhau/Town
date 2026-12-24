#include "Byraad.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::byraad
{
static constexpr int UTGAVE = 1, TAK = 100, FULLT = 6, SENGER = 4, MIN_VAKTER = 2;
static constexpr int VENN = 40, FIENDE = -30, REDD = 60, HUSK = 12, LANGT = 30, BYTTER = 10;
static constexpr int NEI = -1000;
static constexpr const char* VENT = " is waiting for conditions to change";
struct Regel
{
	Grunn grunn; bool nabo;
	const char* tekst;
	int (*vekt)(const By&, const Forhold&);
};
static bool Sterkere(const By& b, const Forhold& f) { return b.vakter >= MIN_VAKTER && b.vakter > f.styrke; }
static constexpr Regel planer[] = {
	{Grunn::Plass, false, " wants more homes because space is tight", [](const By& b, const Forhold&) { return b.folk >= SENGER * 1LL * b.hus && b.matdager > SULT ? 80 + b.lynne.troskap / 4 : NEI; }},
	{Grunn::Mat, false, " is gathering food for the days ahead", [](const By& b, const Forhold&) { return 20 + (FULLT - b.matdager) * 14 + b.lynne.forsiktighet / 5; }},
	{Grunn::Bytte, true, " wants to trade for supplies", [](const By& b, const Forhold& f) { return f.tillit < 0 ? NEI : 36 + b.lynne.graadighet / 3 + 2 * f.handler + f.tillit / 4 - f.avstand; }},
	{Grunn::Venn, true, " seeks an alliance with a trusted neighbour", [](const By& b, const Forhold& f) { return f.tillit < VENN ? NEI : 25 + b.lynne.troskap / 2 + f.tillit / 2 - f.avstand; }},
	{Grunn::Frykt, true, " is arming because they fear a neighbour", [](const By& b, const Forhold& f) { return f.frykt < REDD || !b.voksne ? NEI : 12 + f.frykt / 2 + b.lynne.forsiktighet / 3 - f.avstand / 2; }},
	{Grunn::Overtak, true, " is demanding goods from a weaker neighbour", [](const By& b, const Forhold& f) { return !Sterkere(b,f) || f.tillit >= 0 || b.matdager <= SULT ? NEI : 22 + b.lynne.graadighet / 2 + b.lynne.stolthet / 3 - f.avstand; }},
	{Grunn::Urett, true, " is planning an attack over a recent wrong", [](const By& b, const Forhold& f) { return !Sterkere(b,f) || b.matdager <= SULT || f.tillit > FIENDE || f.sisteUrett <= 0 || f.sisteUrett > b.dag || b.dag - f.sisteUrett >= HUSK ? NEI : 64 + b.lynne.stolthet / 2 - b.lynne.forsiktighet / 3 - f.tillit / 3 - f.avstand; }},
	{Grunn::Sult, true, " is asking for help because food is scarce", [](const By& b, const Forhold& f) { return b.matdager > SULT || f.tillit < VENN ? NEI : 85 + f.tillit / 2 + b.lynne.troskap / 4 - b.lynne.stolthet / 4 - f.avstand; }}
};
static_assert(std::size(planer) == int(Valg::Antall));
static int Prosent(int x) { return std::clamp(x, 0, TAK); }

Plan Tenk(By b, const std::vector<Forhold>& forhold, Plan gammel, uint32_t slump)
{
	if (b.folk <= 0 || b.dag <= 0) return {};
	b.voksne = std::clamp(b.voksne, 0, b.folk); b.vakter = std::clamp(b.vakter, 0, b.voksne);
	b.hus = std::max(0,b.hus); b.matdager = std::clamp(b.matdager,0,FULLT);
	auto& l = b.lynne; l = {Prosent(l.stolthet), Prosent(l.forsiktighet), Prosent(l.graadighet), Prosent(l.troskap)};
	int best = NEI, naa = NEI; Plan ny;
	const bool har = gammel.hva != Valg::Antall && gammel.siden > 0 && gammel.siden <= b.dag;
	// Ved lik vekt velger trekningen hvilken plan som prøves først. Laveste bynummer avgjør resten.
	for (size_t i = 0; i < std::size(planer); ++i)
	{
		const size_t n = (slump % std::size(planer) + i) % std::size(planer);
		const Regel& r = planer[n];
		const auto vurder = [&](Forhold f)
		{
			f.tillit = std::clamp(f.tillit,-TAK,TAK); f.frykt = Prosent(f.frykt);
			f.avstand = std::clamp(f.avstand,0,LANGT); f.handler = std::clamp(f.handler,0,BYTTER); f.styrke = std::max(0,f.styrke);
			const int v = r.vekt(b,f); if (v == NEI) return;
			if (har && gammel.hva == Valg(n) && gammel.mot == f.by) { naa = v; gammel.hvorfor = r.grunn; }
			if (v > best || (v == best && ny.hva == Valg(n) && f.by < ny.mot)) { ny = {Valg(n), f.by, b.dag, r.grunn}; best = v; }
		};
		if (!r.nabo) vurder({INGEN});
		else for (const auto& f : forhold) if (f.by >= SPILLER) vurder(f);
	}
	if (har && b.dag - gammel.siden < MINSTE_TID)
	{
		if (naa == NEI) gammel.hvorfor = Grunn::Vent;
		return gammel;
	}
	return naa != NEI && best < naa + MARGIN ? gammel : ny;
}

bool KanUtfore(Plan p) { return p.hva != Valg::Antall && p.hvorfor != Grunn::Vent; }
std::string Hvorfor(Plan p, const std::string& navn) { return navn + (KanUtfore(p) ? planer[int(p.hva)].tekst : VENT); }
void Skriv(std::ostream& ut, Plan p) { ut << UTGAVE << ' ' << int(p.hva) << ' ' << p.mot << ' ' << p.siden << ' ' << int(p.hvorfor) << '\n'; }
bool Les(std::istream& inn, Plan& p)
{
	int v, n, g; Plan a;
	if (!(inn >> v >> n >> a.mot >> a.siden >> g) || v != UTGAVE || n < 0 || n > int(Valg::Antall) || g < 0 || g >= int(Grunn::Antall)) return false;
	a.hva = Valg(n); a.hvorfor = Grunn(g);
	if (a.hva == Valg::Antall) { if (a != Plan{}) return false; }
	else if (a.siden <= 0 || (planer[n].nabo ? a.mot < SPILLER : a.mot != INGEN) || (a.hvorfor != Grunn::Vent && a.hvorfor != planer[n].grunn)) return false;
	p = a; return true;
}
}
