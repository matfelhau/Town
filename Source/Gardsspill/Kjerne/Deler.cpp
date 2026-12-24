#include "Deler.h"

#include "Bygd.h"

#include <istream>
#include <map>
#include <sstream>

namespace gard
{
// Rekkefølgen er den de skrives og leses i. En del som bruker en annen, står etter den. Ikke bytt navn på en del som er i en ferdig utgave
const std::vector<Del>& Deler::Alle()
{
	static const std::vector<Del> D = {
		{"KRIG", 1, [](const Bygd& g) { return !g.utland.byer.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivKrig(o); }, [](Bygd& g, std::istream& i, int) { return g.LesKrig(i); }},
		{"MERKET", 1, [](const Bygd& g) { return !g.Markerte().empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMerker(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMerker(i); }},
		{"ORKEN", 1, [](const Bygd& g) { return g.ramme > 0; }, [](const Bygd& g, std::ostream& o) { g.SkrivOrken(o); }, [](Bygd& g, std::istream& i, int) { return g.LesOrken(i); }},
		{"AAND", 1, [](const Bygd& g) { return g.aand != aand::Aand(); }, [](const Bygd& g, std::ostream& o) { aand::Skriv(o, g.aand); }, [](Bygd& g, std::istream& i, int) { return aand::Les(i, g.aand, g.Dag()); }},
		{"BYTRINN", 1, [](const Bygd& g) { return g.trinn.trinn != bytrinn::Trinn::Leir || g.trinn.dager; }, [](const Bygd& g, std::ostream& o) { bytrinn::Skriv(o, g.trinn); }, [](Bygd& g, std::istream& i, int) { return bytrinn::Les(i, g.trinn) && g.trinn.dag <= g.Dag(); }},
		{"EIE", 1, [](const Bygd& g) { return !g.eiere.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivEie(o); }, [](Bygd& g, std::istream& i, int) { return g.LesEie(i); }},
		{"MENING", 1, [](const Bygd& g) { return !g.meninger.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMening(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMening(i); }},
		{"MARKED", 1, [](const Bygd& g) { return g.marked != marked::Tilstand(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMarked(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMarked(i); }},
		{"SAMLING", 1, [](const Bygd& g) { return g.samlinger.sett || !g.samlinger.liste.empty(); }, [](const Bygd& g, std::ostream& o) { samling::Skriv(o, g.samlinger); }, [](Bygd& g, std::istream& i, int) { return samling::Les(i, g.samlinger) && g.samlinger.sett <= int(g.graver.size()); }},
		{"KALLENAVN", 1, [](const Bygd& g) { return g.rykte.dag > 0; }, [](const Bygd& g, std::ostream& o) { kallenavn::Skriv(o, g.rykte); }, [](Bygd& g, std::istream& i, int) { return kallenavn::Les(i, g.rykte) && g.rykte.dag <= g.Dag(); }},
	};
	return D;
}

std::string Deler::Skriv(const Bygd& g, const std::vector<Del>& deler)
{
	std::string ut;
	for (const Del& d : deler) if (d.med(g)) { std::ostringstream p; d.skriv(g, p); const std::string s = p.str(); ut += std::string("DEL ") + d.navn + ' ' + std::to_string(d.versjon) + ' ' + std::to_string(s.size()) + ' ' + s + ' '; }
	return ut;
}

bool Deler::Les(Bygd& g, std::istream& i, std::string& neste, const std::vector<Del>& deler)
{
	std::map<std::string, std::pair<int, std::string>> lest;
	do
	{
		std::string navn; int versjon = 0; long long lengde = -1; i >> navn >> versjon >> lengde; if (!i || i.get() != ' ' || versjon < 1 || lengde < 0 || lengde > 100000000) return false;
		std::string s(size_t(lengde), ' '); i.read(s.data(), lengde); if (!i || !lest.emplace(navn, std::pair(versjon, std::move(s))).second) return false;
	} while (i >> neste && neste == "DEL");
	size_t kjente = 0;
	for (const Del& d : deler) if (const auto l = lest.find(d.navn); l != lest.end())
	{
		std::istringstream p(l->second.second); if (l->second.first > d.versjon || !d.les(g, p, l->second.first) || p.fail() || !(p >> std::ws).eof()) return false;
		++kjente;
	}
	return kjente == lest.size();
}
}
