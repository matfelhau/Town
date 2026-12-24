#include "Fangeleir.h"
#include <algorithm>

namespace gard::fangeleir
{
using krigsfolk::Fange; using krigsfolk::Krigsfolk; using byplan::Gjor;

const Fange* Finn(const Krigsfolk& k, const nabo::Innbygger& q)
{
	const auto f = std::find_if(k.fanger.begin(), k.fanger.end(), [&](const Fange& x) { return x.hvem.fro == q.fro && x.hvem.nr == q.nr; }); return f == k.fanger.end() ? nullptr : &*f;
}

std::vector<byplan::Figur> Folk(const nabo::Folkeflokk& hvem, const Krigsfolk& k, double x, double y, bool natt)
{
	std::vector<byplan::Figur> ut; int nr = 0;
	for (const nabo::Innbygger& q : hvem)
	{
		const Fange* f = Finn(k, q); if (!f) continue; const int i = nr % RAD, rad = nr / RAD; ++nr;
		byplan::Figur g; g.hvem = q; g.x = x + (i - (RAD - 1) * 0.5) * BREDT + (rad % 2 ? 0.4 : 0.0); g.y = y + rad * DYPT; g.mot = i > RAD / 2;
		g.gjor = f->helse < LIGGER ? f->hjulpet ? Gjor::Baare : Gjor::Ligger : natt ? Gjor::Sover : f->trives >= krigsfolk::TRIVES ? Gjor::Prater : Gjor::Sitter; ut.push_back(g);
	}
	return ut;
}

Boks Om(const Fange& f, const std::string& by, const std::string& lege, int dag)
{
	Boks b; b.tittel = f.navn + ", prisoner from " + by; b.fare = f.helse < 100 && !f.hjulpet;
	b.helse = f.helse >= 100 ? "Healthy" : b.fare ? "Wounded and getting worse. Nobody helps them" : lege.empty() ? "Wounded, but getting better" : "Wounded. " + lege + " tends to them";
	b.trives = f.trives >= krigsfolk::TRIVES ? "Likes it here, and will stay if there is peace" : f.trives <= krigsfolk::ROMMER ? "Wants to run away" : "Will go home when there is peace";
	const int n = std::max(0, dag - f.siden); b.siden = n == 0 ? "Taken today" : n == 1 ? "Taken yesterday" : "Taken " + std::to_string(n) + " days ago"; return b;
}
}
