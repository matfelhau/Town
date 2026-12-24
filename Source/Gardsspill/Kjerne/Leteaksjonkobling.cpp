#include "Leteaksjonkobling.h"
#include "Bygd.h"
#include <algorithm>
#include <map>
#include <utility>

namespace gard::leteaksjon
{
constexpr int SOKERUTER = 24;

static const Folk* Finn(const Bygd& g, int id)
{
	for (const auto& f : g.folk) if (f.id == id) return &f;
	return nullptr;
}

bool Start(Sok& s, const Bygd& g, int barn, uint32_t slump)
{
	const Folk* f = Finn(g, barn);
	if (s.barn >= 0 || !f || !f->barn || !g.Fri(f->x, f->y)) return false;
	// Gå ut fra siste kjente rute. Ikke kryss vann eller sperringer.
	std::vector<int> steder;
	auto leggTil = [&](int x, int y)
	{
		if (steder.size() >= SOKERUTER || !g.Fri(x, y) || !g.Kjent(x, y) || g.Vann(x, y)) return;
		int r = y * g.B + x;
		if (std::find(steder.begin(), steder.end(), r) == steder.end()) steder.push_back(r);
	};
	leggTil(f->x, f->y);
	for (size_t i = 0; i < steder.size() && steder.size() < SOKERUTER; ++i)
	{
		int x = steder[i] % g.B, y = steder[i] / g.B;
		leggTil(x - 1, y); leggTil(x + 1, y); leggTil(x, y - 1); leggTil(x, y + 1);
	}
	return Start(s, barn, std::move(steder), slump);
}

Runde Steg(Sok& s, const Bygd& g, bool hund, bool plagg)
{
	Runde r;
	if (s.barn < 0) return r;
	const Folk* barn = Finn(g, s.barn);
	if (!barn || !barn->barn) { s = {}; r.avbrutt = true; return r; }

	std::vector<Nabo> naboer;
	std::map<int, Fravaer> oppgaver;
	for (const auto& f : g.folk)
	{
		if (f.barn || g.Sengeliggende(f)) continue;
		bool forelder = f.id == barn->mor || f.id == barn->far;
		bool kjenner = f.person.kjente.contains(barn->id) || f.pratet.contains(barn->id);
		// Å dele mat med andre er det synlige tegnet på omsorg her.
		const auto& p = f.plan;
		oppgaver[f.id] = {f.id, forelder, kjenner, p.gjor, p.jobb, p.begynt};
		naboer.push_back({f.id, true, f.plan.gjor == Gjor::Ingenting, forelder, kjenner, int(f.person.deler)});
	}
	r.rapport = Steg(s, naboer, g.Natt(), hund, plagg);
	for (int id : r.rapport.leter) r.borte.push_back(oppgaver.at(id));
	return r;
}
}
