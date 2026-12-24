#include "Forbildekobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>
#include <set>
#include <utility>

namespace gard::forbildekobling
{
constexpr int UTGAVE = 1, FLEST = 65536, FRA = familie::VOKSEN_ALDER - forbilde::DAGER;
static_assert(FRA == familie::NESTEN_VOKSEN);

static forbilde::Fagliste Interesse(const Folk& f)
{
	forbilde::Fagliste lyst{};
	for (int n = 1; n < person::FAG; ++n)
		lyst[n] = n == f.person.misliker ? -1 : (n == f.person.liker[0] || n == f.person.liker[1]);
	return lyst;
}

std::map<int, forbilde::Dag> Morgen(Bok& bok, const Bygd& g)
{
	std::map<int, forbilde::Dag> svar; if (g.Dag() <= bok.sist) return svar;
	bok.sist = g.Dag();
	std::vector<forbilde::Voksen> voksne; std::set<int> unge;
	for (const Folk& f : g.folk)
	{
		if (f.barn) { if (f.alder >= FRA && f.alder < familie::VOKSEN_ALDER) unge.insert(f.id); continue; }
		const auto fag = Bygd::Faget(f.jobb); const int flid = f.person.trekk[int(person::Akse::Flid)];
		if (fag > person::Fag::Ingen && fag < person::Fag::Antall && !f.kulde && sykdom::Arbeider(f.syk, g.sykvalg) && !lege::Ligger(f.saar, flid))
			voksne.push_back({f.id, fag, 0, flid});
	}
	std::erase_if(bok.unge, [&](const auto& p) { return !unge.count(p.first); });
	for (const Folk& f : g.folk) if (unge.count(f.id))
	{
		auto& u = bok.unge[f.id];
		// Eldre lagring: la dagene som er gått, stå uten praksis i stedet for å dikte opp møter.
		if (u.dager < f.alder - FRA) u.dager = f.alder - FRA;
		if (u.forbilde >= 0 && !u.savnet) for (const auto& grav : g.graver) forbilde::Dode(u, grav.hvem.id);
		for (auto& v : voksne)
		{
			const auto i = f.person.kjente.find(v.id); v.tillit = i == f.person.kjente.end() ? 0 : i->second.tall;
		}
		// Bare for å avgjøre mellom like fag. Ingen trekk fra bygdas tilfeldige tall.
		const uint32_t kast = f.person.saer ^ (uint32_t(f.id) * 7919u + uint32_t(g.Dag()));
		svar.emplace(f.id, forbilde::Morgen(u, voksne, Interesse(f), kast));
	}
	return svar;
}

void Skriv(std::ostream& o, const Bok& bok)
{
	o << UTGAVE << ' ' << bok.sist << ' ' << bok.unge.size() << ' ';
	for (const auto& [id, u] : bok.unge) { o << id << ' '; forbilde::Skriv(o, u); }
}

bool Les(std::istream& i, Bok& bok)
{
	Bok b; int versjon, n;
	if (!(i >> versjon >> b.sist >> n) || versjon != UTGAVE || b.sist < 0 || n < 0 || n > FLEST || (n && !b.sist)) return false;
	while (n--)
	{
		int id; forbilde::Ungdom u;
		if (!(i >> id) || id < 0 || !forbilde::Les(i, u) || !u.dager || u.forbilde == id || !b.unge.emplace(id, u).second) return false;
	}
	bok = std::move(b); return true;
}
}
