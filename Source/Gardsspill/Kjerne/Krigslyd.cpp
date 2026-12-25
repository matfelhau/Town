#include "Krigslyd.h"

#include "Bygd.h"

#include <algorithm>

namespace klang
{
using namespace gard;

std::vector<Krigsnytt> Krigslyd::Folg(const Bygd& b)
{
	std::vector<Krigsnytt> ut; const krigstog::Bok& bok = b.krigsbok; std::map<int, Sett> na;
	for (const krigstog::Tog& t : bok.tog)
	{
		na[t.flokk] = {t.slaatt, t.vant}; if (ute.count(t.flokk) || t.slaatt) continue;
		if (const avskjed::En* e = avskjed::Finn(b.avskjeder, t.flokk); !e || e->gaatt) ut.push_back(Krigsnytt::Gikk); // ellers kommer trommen når avskjeden er over
	}
	for (const auto& [flokk, s] : ute) if (!na.count(flokk) && s.slaatt)
	{
		if (!s.vant) tap = b.Dag();
		if (std::none_of(b.samlinger.liste.begin(), b.samlinger.liste.end(), [](const samling::Samling& q) { return q.slag == samling::Slag::Hjemkomst; })) ut.push_back(Krigsnytt::Hjem);
	}
	if (bok.forslag.by >= 0 && bok.forslag.by != forslag) ut.push_back(Krigsnytt::Forslag);
	if (b.uteslag.flokk && b.uteslag.flokk != slag) ut.push_back(Krigsnytt::Framme);
	ute = std::move(na); forslag = bok.forslag.by; slag = b.uteslag.flokk; if (!begynt) ut.clear(); begynt = true; return ut;
}

bool Krigslyd::Stille(const Bygd& b) const { return tap == b.Dag() || std::any_of(b.graver.rbegin(), b.graver.rend(), [&](const auto& g) { return g.dag == b.Dag() && g.av == person::Dodsfall::Angrep; }); }

bool HarLyd(const Bygd& b, const byskjerm::Linje& l)
{
	if (l.slag == nabo::Nyhet::Varsler) return l.by >= 0 && l.by == b.krigsbok.forslag.by && l.dag == b.krigsbok.forslag.dag;
	return l.slag == nabo::Nyhet::Angriper && std::any_of(b.utland.flokker.begin(), b.utland.flokker.end(), [&](const nabo::Flokk& f) { return b.uteslag.flokk && f.id == b.uteslag.flokk && f.til == l.by; });
}
}
