#include "Deler.h"

#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <iterator>
#include <map>
#include <sstream>

namespace gard
{
// Rekkefølgen er den de skrives og leses i. En del som bruker en annen, står etter den. Ikke bytt navn på en del som er i en ferdig utgave
const std::vector<Del>& Deler::Alle()
{
	static const std::vector<Del> D = {
		{"KRIG", 1, [](const Bygd& g) { return !g.utland.byer.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivKrig(o); }, [](Bygd& g, std::istream& i, int) { return g.LesKrig(i); }},
		{"FODEBY", 1, [](const Bygd& g) { return g.HarFremmede(); }, [](const Bygd& g, std::ostream& o) { g.SkrivFremmede(o); }, [](Bygd& g, std::istream& i, int) { return g.LesFremmede(i); }},
		{"SKOLE", 2, [](const Bygd& g) { return g.HarSkolegang(); }, [](const Bygd& g, std::ostream& o) { g.SkrivSkole(o); }, [](Bygd& g, std::istream& i, int v) { return g.LesSkole(i, v); }},
		{"GRUVE", 1, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivHaandverk(o); }, [](Bygd& g, std::istream& i, int) { return g.LesHaandverk(i); }},
		{"ULV", 1, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivUlver(o); }, [](Bygd& g, std::istream& i, int) { return g.LesUlver(i); }},
		{"LEGE", 1, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivLege(o); }, [](Bygd& g, std::istream& i, int) { return g.LesLege(i); }},
		{"VANER", 1, [](const Bygd& g) { return !g.folk.empty() || !g.ferder.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivVaner(o); }, [](Bygd& g, std::istream& i, int) { return g.LesVaner(i); }},
		{"ALLIANSE", 1, [](const Bygd& g) { return !g.allianser.Tom(); }, [](const Bygd& g, std::ostream& o) { g.SkrivAllianser(o); }, [](Bygd& g, std::istream& i, int) { return g.LesAllianser(i); }},
		{"STIER", 1, [](const Bygd& g) { return g.stier.Antall() > 0; }, [](const Bygd& g, std::ostream& o) { sti::Skriv(o, g.stier); }, [](Bygd& g, std::istream& i, int) { return sti::Les(i, g.stier); }},
		{"DRAP", 2, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivDrap(o); }, [](Bygd& g, std::istream& i, int v) { return g.LesDrap(i, v); }},
		{"GRAVPLASS", 1, [](const Bygd& g) { return !g.gravplasser.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivGravplass(o); }, [](Bygd& g, std::istream& i, int) { return g.LesGravplass(i); }},
		{"MINNER", 1, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivMinner(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMinner(i); }},
		{"FEBER", 1, [](const Bygd&) { return true; }, [](const Bygd& g, std::ostream& o) { g.SkrivFeber(o); }, [](Bygd& g, std::istream& i, int v) { return g.LesFeber(i, v); }},
		{"VEIER", 1, [](const Bygd& g) { return !g.veier.Tom(); }, [](const Bygd& g, std::ostream& o) { g.SkrivVeier(o); }, [](Bygd& g, std::istream& i, int) { return g.LesVeier(i); }},
		{"VEIVEKST", 1, [](const Bygd& g) { return !g.veivekst.Tom(); }, [](const Bygd& g, std::ostream& o) { veivekst::Skriv(o, g.veivekst); }, [](Bygd& g, std::istream& i, int) { return veivekst::Les(i, g.veivekst); }},
		{"MERKET", 1, [](const Bygd& g) { return !g.Markerte().empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMerker(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMerker(i); }},
		{"MUR", 1, [](const Bygd& g) { return !g.rives.empty(); }, [](const Bygd& g, std::ostream& o) { o << g.rives.size(); for (const int id : g.rives) o << ' ' << id; }, [](Bygd& g, std::istream& i, int) { size_t n = 0; if (!(i >> n) || n > g.ting.size()) return false; while (n--) { int id = 0; i >> id; const auto t = g.ting.find(id); if (!i || t == g.ting.end() || !(Bygd::ErMur(t->second.slag) || t->second.slag == Slag::Brygge) || !g.rives.insert(id).second) return false; } return true; }},
		{"ORKEN", 1, [](const Bygd& g) { return g.ramme > 0; }, [](const Bygd& g, std::ostream& o) { g.SkrivBiom(o, int(Biom::Orken)); }, [](Bygd& g, std::istream& i, int) { return g.LesBiom(i, int(Biom::Orken)); }},
		{"NIVAA", 1, [](const Bygd& g) { return !g.trinn.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivTrinn(o); }, [](Bygd& g, std::istream& i, int) { return g.LesTrinn(i); }},
		{"AAND", 1, [](const Bygd& g) { return g.aand != aand::Aand(); }, [](const Bygd& g, std::ostream& o) { aand::Skriv(o, g.aand); }, [](Bygd& g, std::istream& i, int) { return aand::Les(i, g.aand, g.Dag()); }},
		{"NYLAND", 1, [](const Bygd& g) { return g.ramme > 0; }, [](const Bygd& g, std::ostream& o) { g.SkrivNyland(o); }, [](Bygd& g, std::istream& i, int) { return g.LesNyland(i); }},
		{"DODE", 1, [](const Bygd& g) { return std::any_of(std::begin(g.dode) + person::FORSTE_DODSFALL, std::end(g.dode), [](long long n) { return n > 0; }); }, [](const Bygd& g, std::ostream& o) { g.SkrivDode(o); }, [](Bygd& g, std::istream& i, int) { return g.LesDode(i); }},
		{"VILLMARK", 1, [](const Bygd& g) { return !g.villmark.Tom(); }, [](const Bygd& g, std::ostream& o) { villmark::Skriv(o, g.villmark); }, [](Bygd& g, std::istream& i, int) { return villmark::Les(i, g.villmark); }},
		{"VINTERFARE", 1, [](const Bygd& g) { return !vinterfare::Tom(g.farer); }, [](const Bygd& g, std::ostream& o) { vinterfare::Skriv(o, g.farer); }, [](Bygd& g, std::istream& i, int) { return vinterfare::Les(i, g.farer); }},
		{"BYTRINN", 1, [](const Bygd& g) { return g.bytrinnet.trinn != bytrinn::Trinn::Leir || g.bytrinnet.dager; }, [](const Bygd& g, std::ostream& o) { bytrinn::Skriv(o, g.bytrinnet); }, [](Bygd& g, std::istream& i, int) { return bytrinn::Les(i, g.bytrinnet) && g.bytrinnet.dag <= g.Dag(); }},
		{"EIE", 1, [](const Bygd& g) { return !g.eiere.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivEie(o); }, [](Bygd& g, std::istream& i, int) { return g.LesEie(i); }},
		{"MENING", 1, [](const Bygd& g) { return !g.meninger.empty(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMening(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMening(i); }},
		{"TVIST", 1, [](const Bygd& g) { return !g.tvister.empty(); }, [](const Bygd& g, std::ostream& o) { tvist::Skriv(o, g.tvister); }, [](Bygd& g, std::istream& i, int) { return g.LesTvist(i); }},
		{"MARKED", 1, [](const Bygd& g) { return g.marked != marked::Tilstand(); }, [](const Bygd& g, std::ostream& o) { g.SkrivMarked(o); }, [](Bygd& g, std::istream& i, int) { return g.LesMarked(i); }},
		{"SAMLING", 1, [](const Bygd& g) { return g.samlinger.sett || !g.samlinger.liste.empty(); }, [](const Bygd& g, std::ostream& o) { samling::Skriv(o, g.samlinger); }, [](Bygd& g, std::istream& i, int) { return samling::Les(i, g.samlinger) && g.samlinger.sett <= int(g.graver.size()); }},
		{"KALLENAVN", 1, [](const Bygd& g) { return g.rykte.dag > 0; }, [](const Bygd& g, std::ostream& o) { kallenavn::Skriv(o, g.rykte); }, [](Bygd& g, std::istream& i, int) { return kallenavn::Les(i, g.rykte) && g.rykte.dag <= g.Dag(); }},
		{"INNFLYTTER", 1, [](const Bygd& g) { return !g.innflyttere.sist.empty(); }, [](const Bygd& g, std::ostream& o) { innflytter::Skriv(o, g.innflyttere); }, [](Bygd& g, std::istream& i, int) { return innflytter::Les(i, g.innflyttere) && std::all_of(g.innflyttere.sist.begin(), g.innflyttere.sist.end(), [&](const auto& s) { return s.first < int(g.utland.byer.size()) && s.second <= g.Dag(); }); }},
		{"TEGN", 1, [](const Bygd& g) { return !g.tegnbok.l.empty(); }, [](const Bygd& g, std::ostream& o) { tegn::Skriv(o, g.tegnbok); }, [](Bygd& g, std::istream& i, int) { return tegn::Les(i, g.tegnbok); }},
		{"KRIGSTOG", 1, [](const Bygd& g) { return g.HarKrigstog(); }, [](const Bygd& g, std::ostream& o) { g.SkrivKrigstog(o); }, [](Bygd& g, std::istream& i, int) { return g.LesKrigstog(i); }},
		{"OPPSIGELSE", 1, [](const Bygd& g) { return !g.oppsigelser.Tom(); }, [](const Bygd& g, std::ostream& o) { oppsigelse::Skriv(o, g.oppsigelser); }, [](Bygd& g, std::istream& i, int) { return oppsigelse::Les(i, g.oppsigelser, int(g.utland.byer.size())); }},
		{"SKATT", 1, [](const Bygd& g) { return !g.skattbok.l.empty(); }, [](const Bygd& g, std::ostream& o) { skatt::Skriv(o, g.skattbok); }, [](Bygd& g, std::istream& i, int) { return skatt::Les(i, g.skattbok, int(g.utland.byer.size())); }},
		{"BISTAND", 1, [](const Bygd& g) { return !g.bistandsbok.Tom(); }, [](const Bygd& g, std::ostream& o) { bistand::Skriv(o, g.bistandsbok); }, [](Bygd& g, std::istream& i, int) { return bistand::Les(i, g.bistandsbok, int(g.utland.byer.size())); }},
		{"STYRE", 1, [](const Bygd& g) { return g.styret.dag > 0; }, [](const Bygd& g, std::ostream& o) { styre::Skriv(o, g.styret); }, [](Bygd& g, std::istream& i, int) { return styre::Les(i, g.styret) && g.styret.dag <= g.Dag(); }},
		{"BYHANDEL", 1, [](const Bygd& g) { return !g.byhandel.Tom(); }, [](const Bygd& g, std::ostream& o) { byhandel::Skriv(o, g.byhandel); }, [](Bygd& g, std::istream& i, int) { return byhandel::Les(i, g.byhandel, int(g.utland.byer.size())); }},
		{"KRO", 1, [](const Bygd& g) { return !g.kroer.Tom(); }, [](const Bygd& g, std::ostream& o) { vertshus::Skriv(o, g.kroer); }, [](Bygd& g, std::istream& i, int) { return vertshus::Les(i, g.kroer); }},
		{"BAAT", 1, [](const Bygd& g) { return g.baat.dager > 0; }, [](const Bygd& g, std::ostream& o) { handelsbaat::Skriv(o, g.baat); }, [](Bygd& g, std::istream& i, int) { return g.LesBaat(i); }},
		{"KUNNEN", 1, [](const Bygd& g) { return !g.fordeler.folk.empty(); }, [](const Bygd& g, std::ostream& o) { kunnenkobling::Skriv(o, g.fordeler); }, [](Bygd& g, std::istream& i, int) { return kunnenkobling::Les(i, g.fordeler); }},
		{"SELVSTYRE", 1, [](const Bygd& g) { return g.selvstyre != selvstyre::Vanlig(); }, [](const Bygd& g, std::ostream& o) { selvstyre::Skriv(o, g.selvstyre); }, [](Bygd& g, std::istream& i, int) { return selvstyre::Les(i, g.selvstyre); }},
		{"HUSVALG", 1, [](const Bygd& g) { return !g.hus.empty(); }, [](const Bygd& g, std::ostream& o) { o << g.stelt.size(); for (const int id : g.stelt) o << ' ' << id; }, [](Bygd& g, std::istream& i, int) { g.stelt.clear(); size_t n = 0; if (!(i >> n) || n > g.hus.size()) return false; while (n--) { int id = 0; i >> id; if (!i || !g.hus.count(id) || !g.stelt.insert(id).second) return false; } return true; }},
		{"REISENDE", 1, [](const Bygd& g) { return !g.reisen.Tom(); }, [](const Bygd& g, std::ostream& o) { reisende::Skriv(o, g.reisen); }, [](Bygd& g, std::istream& i, int) { return reisende::Les(i, g.reisen, g.Dag(), int(g.utland.byer.size())); }},
		{"AVSKJED", 1, [](const Bygd& g) { return !g.avskjeder.Tom(); }, [](const Bygd& g, std::ostream& o) { avskjed::Skriv(o, g.avskjeder); }, [](Bygd& g, std::istream& i, int) { return g.LesAvskjed(i); }},
		{"AVLING", 1, [](const Bygd& g) { return g.HarAvlinger(); }, [](const Bygd& g, std::ostream& o) { g.SkrivAvlinger(o); }, [](Bygd& g, std::istream& i, int) { return g.LesAvlinger(i); }},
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
