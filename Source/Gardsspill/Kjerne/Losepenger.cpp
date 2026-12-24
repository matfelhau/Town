#include "Losepenger.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>
#include <utility>

namespace gard::losepenger
{
constexpr int UTGAVE = 1, VENN = 40, NAER = 75, VANLIG = 1, EKSTRA = 2;

static bool Krever(const fangebytte::Sak& s)
{
	return s.sted == fangebytte::Sted::Fanget && s.vare >= 0 && s.vare < fangebytte::SLAG && s.krav > 0 && s.krav <= fangebytte::KRAV[s.vare].antall;
}

bool Start(Innsamling& p, const fangebytte::Register& r, fangebytte::Hvem hvem)
{
	const auto i = r.find(hvem);
	if (p.vare >= 0 || hvem.nr < 0 || i == r.end() || i->second.hos == hvem.fro || !Krever(i->second)) return false;
	p = {hvem, i->second.hos, i->second.vare, -1, {}}; return true;
}

int Antall(const Innsamling& p)
{
	int n = 0; for (const auto& [id, gitt] : p.gitt) n += gitt; return n;
}

// Ved mindre krav beholder vi bidragene i samme rekkefølge som husene fikk gi. Resten går tilbake.
static void Avslutt(Innsamling& p, Hus& hus, Svar& svar)
{
	int brukt = svar.betalt.antall;
	for (const auto& [id, gitt] : p.gitt)
	{
		const int n = std::min(brukt, gitt), rest = gitt - n; brukt -= n; svar.tilbake += rest;
		const auto h = hus.find(id);
		if (h == hus.end() || h->second.lager[p.vare] < 0) { svar.felles += rest; continue; }
		int& lager = h->second.lager[p.vare]; const int plass = std::min(rest, std::numeric_limits<int>::max() - lager);
		lager += plass; svar.felles += rest - plass;
	}
	p = {};
}

Svar Morgen(Innsamling& p, int dag, fangebytte::Register& r, Hus& hus)
{
	Svar svar;
	if (p.vare < 0 || p.vare >= fangebytte::SLAG || dag < 0 || dag < p.sist) return svar;
	auto i = r.find(p.fange); svar.vare = p.vare;
	if (i == r.end() || !Krever(i->second) || i->second.hos != p.hos || i->second.vare != p.vare)
	{
		Avslutt(p, hus, svar); return svar;
	}
	auto& sak = i->second; int mangler = sak.krav - Antall(p);
	if (dag > p.sist) for (auto& [id, h] : hus)
	{
		if (mangler <= 0) break;
		if (id < 0 || (!h.familie && h.tillit < VENN)) continue;
		int& lager = h.lager[p.vare]; const int behold = h.trenger[p.vare];
		if (behold < 0 || lager <= behold) continue;
		const int vil = h.familie || h.tillit >= NAER ? EKSTRA : VANLIG;
		const int n = std::min({vil, lager - behold, mangler});
		lager -= n; p.gitt[id] += n; svar.samlet += n; mangler -= n;
	}
	p.sist = dag;
	if (mangler <= 0)
	{
		svar.betalt = fangebytte::Betal(sak, p.vare, Antall(p));
		Avslutt(p, hus, svar);
	}
	return svar;
}

void Skriv(std::ostream& o, const Innsamling& p)
{
	o << UTGAVE << ' ' << p.fange.fro << ' ' << p.fange.nr << ' ' << p.hos << ' ' << p.vare << ' ' << p.sist << ' ' << p.gitt.size() << ' ';
	for (const auto& [id, n] : p.gitt) o << id << ' ' << n << ' ';
}

bool Les(std::istream& i, Innsamling& p)
{
	int v, n; Innsamling q; long long fro, hos;
	if (!(i >> v >> fro >> q.fange.nr >> hos >> q.vare >> q.sist >> n) || v != UTGAVE || n < 0 || q.sist < -1) return false;
	if (fro < 0 || hos < 0 || fro > std::numeric_limits<uint32_t>::max() || hos > std::numeric_limits<uint32_t>::max()) return false;
	q.fange.fro = uint32_t(fro); q.hos = uint32_t(hos);
	if (q.vare == -1) { if (n || q != Innsamling{}) return false; p = q; return true; }
	if (q.fange.nr < 0 || q.fange.fro == q.hos || q.vare < 0 || q.vare >= fangebytte::SLAG || (q.sist < 0 && n)) return false;
	int igjen = fangebytte::KRAV[q.vare].antall;
	if (n >= igjen) return false;
	while (n--)
	{
		int id, antall;
		if (!(i >> id >> antall) || id < 0 || antall <= 0 || antall >= igjen || !q.gitt.emplace(id, antall).second) return false;
		igjen -= antall;
	}
	p = std::move(q); return true;
}
}
