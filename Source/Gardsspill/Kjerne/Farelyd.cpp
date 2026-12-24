#include "Farelyd.h"

#include "Bygd.h"

#include <algorithm>
#include <cmath>

namespace klang
{
using gard::DOGN; using gard::NATT; using gard::vinterfare::ROYK; using gard::vinterfare::SKJER;
static constexpr double REKKER = 16.0;                       // ruter fra midten av kameraet til lageret ikke høres lenger
static constexpr float GNAG_MIN = 7.0f, GNAG_MAKS = 16.0f;   // sekunder mellom hver gang rottene høres om natten
static constexpr float PIP = 0.3f;                           // så ofte er det et pip og ikke gnaging
static constexpr float BOETTE_MIN = 3.5f, BOETTE_MAKS = 8.0f; // sekunder mellom hvert bøttekast
static constexpr int FLAMMER = ROYK + 480, SLUKT = SKJER + 400; // tikk i døgnet da ilden synes i Lagerbrann.cpp, og da de slutter å slukke
static constexpr float STORM = 0.42f, KAST = 0.13f;          // hvor sterk vinterstormen er, og hvor mye den svinger
static constexpr int OPP = 500;                              // tikk den bruker på å blåse opp og legge seg

void Farelyd::Folg(const gard::Bygd& b, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser)
{
	using Fare = gard::vinterfare::Slag; const int dag = b.Dag(), t = b.tikk % DOGN, foer = begynt && b.tikk >= sist && b.tikk - sist < DOGN / 2 ? sist : b.tikk;
	const auto naer = [&](int id) { const auto i = b.ting.find(id); return i == b.ting.end() ? 0.0f : std::clamp(float(1.0 - std::hypot(i->second.x + i->second.b * 0.5 - kx, i->second.y + i->second.h * 0.5 - ky) / REKKER), 0.0f, 1.0f); };
	const auto si = [&](Effekt e, float styrke) { if (styrke > 0.03f) hendelser.push_back({e, styrke}); };
	tid += dt;

	// rottene: gnaging og et pip av og til i det nærmeste lageret, bare om natten
	if (tid >= gnag)
	{
		if (t >= NATT && gard::vinterfare::Naa(b.farer, Fare::Rotter, dag)) { float n = 0.0f; for (const int id : b.Alle(gard::Slag::Lager)) n = std::max(n, naer(id)); const bool pip = r.Null1() < PIP; si(pip ? Effekt::Rotte : Effekt::Gnag, n * (pip ? 0.45f : 0.7f)); }
		gnag = tid + double(r.Mellom(GNAG_MIN, GNAG_MAKS));
	}

	// brannen: ilden tar tak én gang, og så bøttene så lenge noen slukker. Knitringen kommer fra Lagerbrann
	if (gard::vinterfare::Naa(b.farer, Fare::Brann, dag) && t >= FLAMMER)
	{
		if (hvor < 0 && t < SKJER) hvor = b.Brannlager(); // etterpå er varene borte, og da peker den kanskje på et annet lager
		if (t < SKJER) slukker = b.Farehjelp(Fare::Brann);
		if (foer < b.tikk - t + FLAMMER) { si(Effekt::Tent, 0.6f * naer(hvor)); boette = tid + 2.0; }
		if (tid >= boette) { if (slukker && t < SLUKT) si(Effekt::Boette, 0.6f * naer(hvor)); boette = tid + double(r.Mellom(BOETTE_MIN, BOETTE_MAKS)); }
	}
	else { hvor = -1; slukker = 0; }

	// vinterstormen: blåser opp om morgenen og legger seg før midnatt, men ikke mellom to stormdager. Den når ikke landene langt ute
	const auto stormer = [&](int d) { return gard::vinterfare::Naa(b.farer, Fare::Storm, d); };
	storm = 0.0f; if (const gard::Biom her = b.BiomPaa(int(std::floor(kx)), int(std::floor(ky))); stormer(dag) && her != gard::Biom::Orken && her != gard::Biom::Regnskog && her != gard::Biom::Kilder && her != gard::Biom::Salt)
	{
		const float inn = stormer(dag - 1) ? 1.0f : std::min(1.0f, float(t) / OPP), ut = stormer(dag + 1) ? 1.0f : std::min(1.0f, float(DOGN - t) / OPP);
		storm = std::min(inn, ut) * (STORM + KAST * float(0.6 * std::sin(tid * 0.23) + 0.4 * std::sin(tid * 0.61 + 1.0)));
	}

	// allierte som er framme for å verne byen. Luren høres i hele bygda, én gang for hver flokk
	std::set<int> na; bool nye = false; for (const gard::nabo::Flokk& f : b.utland.flokker) if (f.aerend == gard::nabo::Aerend::Vern && f.til == gard::nabo::VI && f.vist && !f.hjem) { na.insert(f.id); nye |= !framme.count(f.id); }
	if (begynt && nye) si(Effekt::Hjelpere, 0.7f);
	framme = std::move(na); sist = b.tikk; begynt = true;
}
}
