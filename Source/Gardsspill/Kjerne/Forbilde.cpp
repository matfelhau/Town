#include "Forbilde.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::forbilde
{
static bool Faglig(Fag f) { return f > Fag::Ingen && f < Fag::Antall; }

void Dode(Ungdom& u, int id)
{
	if (id >= 0 && id == u.forbilde) u.savnet = true;
}

Dag Morgen(Ungdom& u, std::span<const Voksen> voksne, const Fagliste& interesse, uint32_t slump)
{
	if (u.yrke != Fag::Ingen) return {};
	std::array<const Voksen*, person::FAG> hos{};
	const Voksen* best = nullptr;
	const auto bedre = [](const Voksen& a, const Voksen* b) {
		return !b || a.tillit > b->tillit || (a.tillit == b->tillit && a.id < b->id);
	};
	for (const auto& v : voksne)
	{
		if (v.id < 0 || !Faglig(v.fag) || (u.savnet && v.id == u.forbilde)) continue;
		if (v.tillit > 0 && bedre(v, best)) best = &v;
		auto& her = hos[int(v.fag)];
		if (v.id == u.forbilde || ((!her || her->id != u.forbilde) && bedre(v, her))) her = &v;
	}
	if (u.forbilde < 0 && best) { u.forbilde = best->id; u.laert = best->fag; }

	const auto poeng = [&](int n) {
		return INTERESSE * std::clamp(interesse[n], -1, 1) + (n == int(u.laert) ? SER_OPP_TIL : 0);
	};
	// Fullfør de første dagene i samme fag, og velg deretter et mindre prøvd fag.
	int fag = 0;
	for (int j = 0; j < person::FAG - 1; ++j)
	{
		int n = 1 + int((slump % (person::FAG - 1) + j) % (person::FAG - 1));
		if (!hos[n]) continue;
		if (n == int(u.sist) && u.provd[n] < PER_FAG) { fag = n; break; }
		if (!fag || u.provd[n] < u.provd[fag] || (u.provd[n] == u.provd[fag] && poeng(n) > poeng(fag))) fag = n;
	}
	Dag d;
	u.sist = Fag(fag);
	if (const auto* v = hos[fag])
	{
		++u.provd[fag];
		d.prover = u.sist; d.hos = v->id;
		if (v->id == u.forbilde) d.hermer = std::clamp(v->flid, -1, 1);
	}
	if (++u.dager == DAGER)
	{
		// Manglet alle praksisplasser, kan ungdommen fortsatt ønske seg et vanlig startyrke.
		const bool erfart = std::any_of(u.provd.begin(), u.provd.end(), [](int n) { return n > 0; });
		int valg = 0;
		const int fagvalg = (erfart ? person::FAG : person::FAG_START) - 1;
		for (int j = 0; j < fagvalg; ++j)
		{
			int n = 1 + int((slump / (person::FAG - 1) + j) % fagvalg);
			if (erfart && !u.provd[n]) continue;
			if (!valg || poeng(n) + PROVD * u.provd[n] > poeng(valg) + PROVD * u.provd[valg]) valg = n;
		}
		d.valgt = u.yrke = Fag(valg);
	}
	return d;
}

void Skriv(std::ostream& o, const Ungdom& u)
{
	o << VERSJON << ' ' << u.dager << ' ' << u.forbilde << ' ' << int(u.laert) << ' ' << int(u.sist) << ' '
		<< int(u.yrke) << ' ' << int(u.savnet) << ' ';
	for (int n : u.provd) o << n << ' ';
}
bool Les(std::istream& i, Ungdom& u)
{
	Ungdom ny;
	int v, laert, sist, yrke, savnet;
	if (!(i >> v >> ny.dager >> ny.forbilde >> laert >> sist >> yrke >> savnet) || v != VERSJON ||
		ny.dager < 0 || ny.dager > DAGER || ny.forbilde < -1 || savnet < 0 || savnet > 1) return false;
	ny.laert = Fag(laert); ny.sist = Fag(sist); ny.yrke = Fag(yrke); ny.savnet = savnet != 0;
	if ((ny.forbilde < 0 ? laert != 0 || ny.savnet : !Faglig(ny.laert)) ||
		(sist && !Faglig(ny.sist)) || (ny.dager == DAGER ? !Faglig(ny.yrke) : yrke != 0)) return false;
	int sum = 0;
	for (int& n : ny.provd)
	{
		if (!(i >> n) || n < 0 || n > ny.dager) return false;
		sum += n;
	}
	if (sum > ny.dager || ny.provd[0] || (sist && !ny.provd[sist])) return false;
	u = ny;
	return true;
}
}
