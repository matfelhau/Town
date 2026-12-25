// Det folkene gjør når de bestemmer over byen: hvem som gjør hva, hva som bygges, hvor mye det spares på maten, og hva som skjer med handel, forsvar og utforsking.
// De bruker bare de samme grepene som spilleren, så varer og regler er de samme. Ingenting er tilfeldig og ingenting lagres her: alt regnes ut fra bygda slik den er nå, så byen gjør det samme etter lasting.
// Hva folk vil ha mest av, bestemmer lederen, se Bystyrets valg i Ledervalg.
#include "Bygd.h"
#include "Jobbvalg.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace gard
{
using selvstyre::Omraade;
constexpr int SER_ETTER = 200;                  // tikk mellom hver gang noen bytter jobb. Høyst én om gangen, så alle rekker å begynne
constexpr int PLANLEGGER = 600, RYDDER = 1000;  // tikk mellom nye byggeplasser, og mellom hver gang noen leter etter vei til vannet
constexpr int LEDIG_POENG = 60;                 // så mye lettere får en ledig ny jobb enn en som alt gjør noe nyttig
constexpr int BYGGER_NAER = 40, VANN_NAER = 60; // ruter fra bålet
constexpr int JORDER = 6, JORD_FOR = 4;         // så mange jorder for så mange folk, som i Provespiller
constexpr int NOK_DAGER = 7;                    // så mange dager mat er nok utenom vinteren. Da kan noen flytte inn og få barn
constexpr int FOLK_SANKER = 8, FOLK_SKOG = 10, FOLK_LEGE = 12, FOLK_GRUVE = 12, FOLK_KRO = 13, FOLK_SKOLE = 14, FOLK_TAARN = 14, FOLK_SMIE = 16, FOLK_UTFORSK = 7, FOLK_BUD = 10, FOLK_VAKT = 8;
constexpr int BRYGGE_FISKERE = 3, FOLK_BRYGGE = 12; // brygga koster mer enn den gir før fisket er fast, så de venter til flere trenger den enn det spillet sier fra om. Høyst én for så mange folk
constexpr int REISEFOLK = 2, REISE_LANGT = 4;   // så mange går for å handle, og høyst så mange dager

// Lederens valg, se Styre.h. Dette er det eneste stedet som spør om dem. styre::Omraade er de samme områdene uten behov og venner, for dem styrer hver person selv
enum : int { SOM_NAA, JOBB_MAT = 1, JOBB_VED, JOBB_BYGG, BYGG_HUS = 1, BYGG_LAGER, BYGG_VERN, MAT_SPAR = 1, HANDEL_MAT = 1, HANDEL_SELG, VERN_MER = 1, VERN_MINDRE, UT_NOEN = 1 };
static constexpr int Hos(Omraade o) { return int(o) - int(Omraade::Jobber); }
static_assert(Hos(Omraade::Jobber) == int(styre::Omraade::Jobber) && Hos(Omraade::Bygging) == int(styre::Omraade::Bygging) && Hos(Omraade::Mat) == int(styre::Omraade::Mat) && Hos(Omraade::Handel) == int(styre::Omraade::Handel) && Hos(Omraade::Forsvar) == int(styre::Omraade::Forsvar) && Hos(Omraade::Utforsking) == int(styre::Omraade::Utforsking), "områdene må stå i samme rekkefølge");
static int Ledervalg(const Bygd& g, Omraade o) { return g.styret.valg[size_t(Hos(o))]; }
static bool Utforskes(const Bygd& g) { return g.Folkene(Omraade::Utforsking) && (g.styret.ledere.empty() || Ledervalg(g, Omraade::Utforsking) == UT_NOEN); } // uten leder går de som før

static const Ting* Baalet(const Bygd& g) { const auto& l = g.Alle(Slag::Baal); return l.empty() ? nullptr : &g.ting.at(l.back()); }
static int Med(const Bygd& g, Jobb j) { int n = 0; for (const Folk& f : g.folk) n += !f.barn && f.jobb == j; return n; }
static bool Staar(const Folk& f) { return f.jobb == Jobb::Ingen || f.grunn == Grunn::ForKaldt || f.grunn == Grunn::IngenTomt || f.grunn == Grunn::IngenVann || f.grunn == Grunn::IngenTraer || f.grunn == Grunn::IngenStein || f.grunn == Grunn::FulltLager || f.grunn == Grunn::IngenHytte || f.grunn == Grunn::AltSett || f.grunn == Grunn::IngenBaer || f.grunn == Grunn::IngenElever || f.grunn == Grunn::IngenSyke; }

// Det byen trenger, og det som er bestilt
struct Lagernaa
{
	int folk = 0, voksne = 0, plasser = 0, ved = 0, stein = 0, romVed = 0, romMat = 0; // plasser er byggeplasser, og ved og stein er det som mangler der
	int nokMat = 0, nokVed = 0; bool vinter = false;
};
static Lagernaa SeEtter(const Bygd& g)
{
	Lagernaa n; n.folk = int(g.folk.size()); n.vinter = g.Tid() == Aarstid::Vinter; for (const Folk& f : g.folk) n.voksne += !f.barn && !g.Sengeliggende(f);
	for (Slag s : {Slag::Tomt, Slag::Hus, Slag::Lager}) for (const int id : g.Alle(s)) if (const Ting& t = g.ting.at(id); g.Bygges(t)) { const auto k = g.Trengs(t); ++n.plasser; n.ved += std::max(0, k.ved - g.Kommet(t, VED)); n.stein += std::max(0, k.stein - g.Kommet(t, STEIN)); }
	n.romVed = g.Romfor(nabo::Ved); n.romMat = g.Romfor(nabo::Mat);
	n.nokMat = std::max(g.Vinterdager() * g.MatPerDag(), NOK_DAGER * n.folk); n.nokVed = g.Vinterdager() * g.VedPerNatt() + n.ved; return n;
}

// ------------------------------------------------ hvem som gjør hva
using Bemanning = std::vector<std::pair<Jobb, int>>; // det viktigste først
static Bemanning Onskes(const Bygd& g, const Lagernaa& n)
{
	const int vil = Ledervalg(g, Omraade::Jobber), hjelp = g.Farehjelp(vinterfare::Slag::Rotter); Bemanning l; int igjen = n.voksne;
	const auto ta = [&](Jobb j, int antall, int spar) { antall = std::max(0, std::min(antall, igjen - spar)); l.push_back({j, antall}); igjen -= antall; };
	const int mat = std::max(1, n.voksne / 3); // så mange skaffer alltid mat og ved
	int trengs = 0; for (vinterfare::Slag s : {vinterfare::Slag::Rotter, vinterfare::Slag::Brann}) if (vinterfare::Kjent(g.farer, s, g.Dag(), g.tikk % DOGN)) trengs = std::max(trengs, vinterfare::Trengs(s, n.folk));
	const int bud = trengs ? std::max(Med(g, Jobb::Baer), trengs - hjelp + Med(g, Jobb::Baer)) : n.folk >= FOLK_BUD ? 1 + n.folk / 25 : 0;
	if (trengs) ta(Jobb::Baer, bud, 0);
	ta(Jobb::Bygg, n.plasser ? 1 + n.folk / 10 + (vil == JOBB_BYGG) : 0, mat);
	ta(Jobb::Gruve, g.Antall(STEIN) < n.stein ? 1 : !g.Alle(Slag::Gruvehus).empty() && g.Antall(STEIN) < 30 ? 1 : 0, mat);
	ta(Jobb::Dyrk, n.vinter ? 0 : (int(g.Alle(Slag::Aaker).size()) + JORDER - 1) / JORDER, n.voksne > 2 ? 1 : 0);
	int elever = 0; bool syke = false; for (const Folk& f : g.folk) { elever += f.barn; syke |= g.Sengeliggende(f); }
	ta(Jobb::Lege, !g.Alle(Slag::Legehytte).empty() && (syke || n.folk >= 20), mat);
	ta(Jobb::Laerer, !g.Alle(Slag::Skole).empty() && elever >= 2, mat);
	if (g.Folkene(Omraade::Forsvar)) { const int v = Ledervalg(g, Omraade::Forsvar); ta(Jobb::Vakt, n.folk < FOLK_VAKT || !g.ulver.netter ? v == VERN_MER : v == VERN_MINDRE ? 0 : 1 + n.folk / 20 + (v == VERN_MER) * (1 + n.folk / 20), mat); }
	ta(Jobb::Smi, !g.Alle(Slag::Smie).empty() && g.Antall(JERN) > 0 && g.Antall(KULL) > 0, mat);
	ta(Jobb::Skog, !g.Alle(Slag::Skogvokterhytte).empty(), mat);
	ta(Jobb::Sank, !g.Alle(Slag::Sankerhytte).empty() && !n.vinter ? 1 + n.folk / 20 : 0, mat);
	if (!trengs) ta(Jobb::Baer, bud, mat);
	if (Utforskes(g)) ta(Jobb::Utforsk, g.Vokser() && !n.vinter && n.folk >= FOLK_UTFORSK && g.Mat() >= 2 * n.folk, mat);
	// Resten deles mellom ved og fisk etter hva det er minst av. Er det nok av begge, får de som er til overs, holde på som før
	const int d = 1000, vd = std::min(d, n.nokVed ? int((long long)(g.Antall(VED)) * d / n.nokVed) : d), md = std::min(d, int((long long)(g.Mat()) * d / std::max(1, n.nokMat)));
	int a = n.romVed <= 0 ? 0 : (d - vd) * (vil == JOBB_VED ? 2 : 1), b = n.romMat <= 0 ? 0 : (d - md) * (vil == JOBB_MAT ? 2 : 1); int hogg = a + b ? int((long long)(igjen) * a / (a + b) + ((long long)(igjen) * a % (a + b) * 2 >= a + b)) : igjen > 1;
	if (igjen > 1 && a > 0 && hogg == 0) hogg = 1; if (igjen > 1 && b > 0 && hogg == igjen) --hogg;
	l.push_back({Jobb::Hogg, hogg}); l.push_back({Jobb::Fiske, igjen - hogg}); return l;
}

// Én bytter jobb: først de ledige, så en fra et arbeid med flere enn det trengs. Den som liker arbeidet og kan det, går foran
static void Jobbene(Bygd& g, const Lagernaa& n)
{
	const Bemanning vil = Onskes(g, n); const auto onsket = [&](Jobb j) { for (const auto& [k, a] : vil) if (k == j) return a; return 0; };
	for (const auto& [j, antall] : vil)
	{
		const int har = Med(g, j); if (har >= antall || !jobbvalg::Finnes(g, j)) continue;
		const bool grovt = j == Jobb::Hogg || j == Jobb::Fiske; Folk* best = nullptr; int bp = -1000000;
		for (Folk& f : g.folk)
		{
			if (f.barn || f.jobb == j || g.Sengeliggende(f) || g.HarNoeAGjore(f) || (f.jobb == Jobb::Laerer && onsket(f.jobb))) continue;
			const bool ledig = f.jobb == Jobb::Ingen; const int til = ledig ? 0 : Med(g, f.jobb) - onsket(f.jobb);
			if (!ledig && !(Staar(f) && !onsket(f.jobb)) && til < (grovt && (f.jobb == Jobb::Hogg || f.jobb == Jobb::Fiske) ? 2 : 1)) continue; // ikke fram og tilbake mellom skogen og elven for én person
			const int p = jobbvalg::Se(f, j).poeng - (ledig ? 0 : jobbvalg::Se(f, f.jobb).poeng / 2) + (ledig || Staar(f) ? LEDIG_POENG : 0); if (p > bp) { bp = p; best = &f; }
		}
		if (best && g.GiJobb(best->id, j)) return;
	}
}

// Står et tre i den korteste veien til vannet, hogges det. Uten vei til vannet får ingen fisk. Bare så mange ruter rundt bålet, for landet kan være enormt
static void VeiTilVannet(Bygd& g)
{
	bool stengt = false; Folk* hogger = nullptr; for (Folk& f : g.folk) if (!f.barn && !g.Sengeliggende(f) && !g.HarNoeAGjore(f)) { stengt |= f.jobb == Jobb::Fiske && f.grunn == Grunn::IngenVann; if (f.jobb == Jobb::Hogg || (!hogger && f.jobb == Jobb::Fiske)) hogger = &f; }
	const Ting* b = Baalet(g); if (!stengt || !hogger || !b) return;
	const int x0 = std::max(0, b->x - VANN_NAER), y0 = std::max(0, b->y - VANN_NAER), B = std::min(g.B, b->x + VANN_NAER + 1) - x0, H = std::min(g.H, b->y + VANN_NAER + 1) - y0;
	std::vector<int> d(size_t(B) * size_t(H), 1 << 30), fra(size_t(B) * size_t(H), -1); using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> k; const int s = std::min(H - 1, b->y + 1 - y0) * B + b->x - x0; d[size_t(s)] = 0; k.push({0, s});
	while (!k.empty())
	{
		const auto [c, r] = k.top(); k.pop(); if (c > d[size_t(r)]) continue;
		if (g.vann[size_t(r / B + y0) * size_t(g.B) + size_t(r % B + x0)])
		{
			int tre = -1; for (int q = fra[size_t(r)]; q >= 0; q = fra[size_t(q)]) if (const Ting* t = g.Paa(q % B + x0, q / B + y0); t && t->slag == Slag::Tre) tre = t->id; // det nærmeste bålet
			if (tre >= 0) { const Ting t = g.ting.at(tre); if (hogger->jobb != Jobb::Hogg || hogger->ox != t.x || hogger->oy != t.y) g.GiOppgave(hogger->id, t.x, t.y); } return;
		}
		for (const auto& [dx, dy] : {P{1, 0}, P{-1, 0}, P{0, 1}, P{0, -1}})
		{
			const int x = r % B + x0 + dx, y = r / B + y0 + dy, q = (y - y0) * B + x - x0; if (x < x0 || y < y0 || x >= x0 + B || y >= y0 + H || !g.Kjent(x, y)) continue;
			const Ting* t = g.Paa(x, y); const bool tre = t && t->slag == Slag::Tre; if (!tre && !g.vann[size_t(y) * size_t(g.B) + size_t(x)] && !g.Fri(x, y)) continue;
			if (const int p = c + (tre ? 7 : 1); p < d[size_t(q)]) { d[size_t(q)] = p; fra[size_t(q)] = r; k.push({p, q}); }
		}
	}
}

// ------------------------------------------------ hva som bygges, og hvor
static bool Sett(Bygd& g, Slag s, int x0, int y0, int langt)
{
	int b, h; Bygd::Storrelse(s, b, h); const Ting* l = Baalet(g); if (!l) return false; std::vector<std::pair<int, std::pair<int, int>>> steder;
	for (int y = std::max(1, y0 - langt); y < std::min(g.H - h, y0 + langt); ++y) for (int x = std::max(1, x0 - langt); x < std::min(g.B - b, x0 + langt); ++x)
	{
		if (!g.Kjent(x, y) || (std::abs(2 * x + b - 2 * l->x - 1) < 8 && std::abs(2 * y + h - 2 * l->y - 1) < 6)) continue; // luft rundt bålet, så folk får plass der om kvelden
		bool fritt = true; for (int j = y; j < y + h && fritt; ++j) for (int i = x; i < x + b && fritt; ++i) fritt = g.Fri(i, j) && (!g.Paa(i, j) || g.Paa(i, j)->slag == Slag::Spire); if (!fritt) continue;
		int trangt = 0; if (s != Slag::Aaker) for (int j = y - 1; j <= y + h; ++j) for (int i = x - 1; i <= x + b; ++i) if (const Ting* t = g.Paa(i, j)) trangt = std::max(trangt, Bygd::Vegger(t->slag) || t->slag == Slag::Tomt || t->slag == Slag::Lager || t->slag == Slag::Aaker ? 400 : 0); // helst en gang på alle kanter
		const int dx = 2 * x + b - 2 * x0 - 1, dy = 2 * y + h - 2 * y0 - 1; steder.push_back({dx * dx + dy * dy + trangt, {y, x}});
	}
	std::sort(steder.begin(), steder.end()); int prover = 60; // hver prøve går over landet rundt bålet
	for (const auto& [p, r] : steder) { if (!prover--) return false; if (g.KanBygge(s, r.second, r.first)) return g.Bygg(s, r.second, r.first) >= 0; }
	return false;
}

// Et sted en hytte har noe å gjøre: så nær bålet som mulig, med det den henter, like ved
static bool SettVed(Bygd& g, Slag hytte, Slag av)
{
	const Ting* l = Baalet(g); if (!l) return false; std::vector<std::pair<int, std::pair<int, int>>> steder;
	for (int y = std::max(0, l->y - BYGGER_NAER); y < std::min(g.H, l->y + BYGGER_NAER); ++y) for (int x = std::max(0, l->x - BYGGER_NAER); x < std::min(g.B, l->x + BYGGER_NAER); ++x) if (g.Kjent(x, y)) if (const Ting* t = g.Paa(x, y); t && t->slag == av && t->x == x && t->y == y) steder.push_back({(x - l->x) * (x - l->x) + (y - l->y) * (y - l->y), {y, x}});
	std::sort(steder.begin(), steder.end()); for (size_t i = 0; i < steder.size() && i < 40; i += 1 + steder.size() / 8) if (Sett(g, hytte, steder[i].second.second, steder[i].second.first, tall::GRUVE_SIRKEL)) return true;
	return false;
}

static const char* Jordene(Bygd& g, const Lagernaa& n)
{
	const Ting* l = Baalet(g); if (!l || n.vinter) return nullptr;
	int satt = 0; while (int(g.Alle(Slag::Aaker).size()) < JORDER * ((n.folk + JORD_FOR - 1) / JORD_FOR) && satt < JORDER && Sett(g, Slag::Aaker, l->x - 2, l->y + 5, BYGGER_NAER / 2)) ++satt;
	return satt ? "The folk are digging new fields" : nullptr;
}

// Høyst én byggeplass om gangen, så det som er begynt på, blir ferdig. Sier hva folk har bestemt seg for, eller nullptr
static const char* Byggene(Bygd& g, const Lagernaa& n)
{
	const Ting* l = Baalet(g); if (!l || n.plasser) return nullptr; const int vil = Ledervalg(g, Omraade::Bygging); const int X = l->x + 4, Y = l->y - 4; const auto finnes = [&](Slag s) { return !g.Alle(s).empty(); };
	if (g.Folkene(Omraade::Forsvar) && g.ulver.netter) for (const int id : g.Utsatt()) if (const Ting t = g.ting.at(id); t.slag == Slag::Lager)
	{
		const int mx = t.x + t.b / 2, my = t.y + t.h / 2; bool lys = false; for (const int k : g.Alle(Slag::Fakkel)) { const Ting& f = g.ting.at(k); lys |= std::hypot(f.x - mx, f.y - my) <= ulv::FAKKEL_LYS; }
		if (!lys && Sett(g, Slag::Fakkel, mx, my, ulv::FAKKEL_LYS)) return "The folk are putting up a torch against the wolves";
	}
	if (n.folk + (vil == BYGG_HUS ? 4 : 1) >= g.Sengene()) // én seng til overs, for et par uten barn holder av den siste
	{
		for (const int id : std::vector<int>(g.Alle(Slag::Hus))) for (husbygg::Del d : {husbygg::Del::RomHoyre, husbygg::Del::RomVenstre, husbygg::Del::Etasje}) if (g.ByggUt(id, d)) return "The folk are making a house bigger";
		if (Sett(g, Slag::Hus, X, Y, BYGGER_NAER)) return "The folk have planned a new house";
	}
	bool fullt = vil == BYGG_LAGER && (n.romVed < n.nokVed || n.romMat < n.nokMat); for (const Folk& f : g.folk) fullt |= f.grunn == Grunn::FulltLager;
	if (fullt || (n.romVed <= 0 && g.Antall(VED) < n.nokVed) || (n.romMat <= 0 && g.Mat() < n.nokMat))
	{
		for (const int id : std::vector<int>(g.Alle(Slag::Lager))) if (g.Oppgrader(id)) return "The folk are making the storage bigger";
		if (int(g.Alle(Slag::Lager).size()) < 1 + n.folk / 8 && Sett(g, Slag::Lager, X - 6, Y, BYGGER_NAER)) return "The folk have planned a new storage";
	}
	if (g.Antall(VED) < n.nokVed / 2) return nullptr; // resten kan vente til det er ved nok til å holde varmen
	if (g.Folkene(Omraade::Forsvar) && g.ulver.netter && n.folk >= (vil == BYGG_VERN ? FOLK_VAKT : FOLK_TAARN) && !finnes(Slag::Vakttaarn) && Sett(g, Slag::Vakttaarn, l->x - 6, l->y, BYGGER_NAER)) return "The folk have planned a watchtower";
	if (n.folk >= FOLK_SANKER && !finnes(Slag::Sankerhytte) && SettVed(g, Slag::Sankerhytte, Slag::Tre)) return "The folk have planned a gatherer's hut";
	if (n.folk >= FOLK_SKOG && !finnes(Slag::Skogvokterhytte) && SettVed(g, Slag::Skogvokterhytte, Slag::Tre)) return "The folk have planned a forester's hut";
	if (n.folk >= FOLK_LEGE && !finnes(Slag::Legehytte) && Sett(g, Slag::Legehytte, X, Y, BYGGER_NAER)) return "The folk have planned a healer's hut";
	if (n.folk >= FOLK_GRUVE && !finnes(Slag::Gruvehus) && SettVed(g, Slag::Gruvehus, Slag::Berg)) return "The folk have planned a mine";
	if (n.folk >= FOLK_KRO && !finnes(Slag::Kro) && Sett(g, Slag::Kro, X, Y, BYGGER_NAER)) return "The folk have planned an inn";
	int barn = 0; for (const Folk& f : g.folk) barn += f.barn;
	if (n.folk >= FOLK_SKOLE && barn >= 3 && !finnes(Slag::Skole) && Sett(g, Slag::Skole, X, Y, BYGGER_NAER)) return "The folk have planned a school";
	if (n.folk >= FOLK_SMIE && finnes(Slag::Gruvehus) && !finnes(Slag::Smie) && Sett(g, Slag::Smie, X, Y, BYGGER_NAER)) return "The folk have planned a smithy";
	if (n.folk >= FOLK_BRYGGE * (1 + int(g.Alle(Slag::Brygge).size())) && g.Antall(VED) >= n.nokVed / 2 + 20) if (const Bygd::Bryggested q = g.Bryggeforslag(); q.fiskere >= BRYGGE_FISKERE && g.Bygg(Slag::Brygge, q.x, q.y) >= 0) return "The folk have planned a dock";
	return nullptr;
}

// Veiene legger de der de går, se Veivekst.cpp. Ei bru må noen bestemme seg for
static const char* Brua(Bygd& g, const Lagernaa& n)
{
	if (n.plasser || !g.veier.bestilt.empty()) return nullptr; const Bygd::Brusted b = g.Bruforslag(); if (!b.spart) return nullptr;
	const int ved = (std::abs(b.x1 - b.x0) + std::abs(b.y1 - b.y0) - 1) * veinett::Koster(veinett::Slag::Bru).antall; if (g.Antall(VED) - ved < n.nokVed / 2) return nullptr;
	return g.LeggBru(b.x0, b.y0, b.x1, b.y1) ? "The folk have planned a bridge" : nullptr;
}

// ------------------------------------------------ mat, handel og forsvar, én gang om dagen
static const char* Maten(Bygd& g, const Lagernaa& n)
{
	if (g.Dag() < 3) return nullptr; // de første dagene er det alltid lite, og ingen har rukket å skaffe mer
	const rasjon::Bygda b = g.Matbod(); const rasjon::Raad r = rasjon::Raadet(g.porsjon, b); rasjon::Porsjon p = g.porsjon.valg;
	const int lov = g.Loven(lov::Lov::Mat); // har byen en lov om det, gjelder den når det er lite, og lederen velger ikke
	if (r == rasjon::Raad::Spar) p = lov ? b.barn ? rasjon::Porsjon(lov) : rasjon::Porsjon::Halv : rasjon::Forslag(b); else if (r == rasjon::Raad::Nok) p = rasjon::Porsjon::Full;
	else if (!lov && Ledervalg(g, Omraade::Mat) == MAT_SPAR && g.Tid() >= Aarstid::Host && g.Mat() < n.nokMat && p == rasjon::Porsjon::Full) p = rasjon::Porsjon::Halv;
	if (p == g.porsjon.valg || !g.VelgPorsjon(p)) return nullptr;
	if (lov && p != rasjon::Porsjon::Full) return p == rasjon::Porsjon::Halv ? "Food is running low. By law, everyone gets half portions" : "Food is running low. By law, the children eat first";
	return p == rasjon::Porsjon::Full ? "The folk went back to full meals" : p == rasjon::Porsjon::Halv ? "The folk chose half rations to save food" : "The folk chose to feed the children first";
}

static bool Avser(const Bygd& g, const Lagernaa& n, int gods, int antall) { return gods == nabo::Mat ? g.Mat() - antall >= n.nokMat : gods == nabo::Ved ? g.Antall(VED) - antall >= n.nokVed : g.Antall(STEIN) - antall >= n.stein + 10; }

// Båten ved brygga: så mye de kan avse, når prisen er til å leve med. Er det lite av det båten har, betaler de opptil det dobbelte
static const char* Baaten(Bygd& g, const Lagernaa& n)
{
	int k = g.Baatpartier(); if (!k) return nullptr; const handelsbaat::Handel& h = g.baat.handel;
	const bool lite = h.selger == nabo::Mat ? g.Mat() * 2 < n.nokMat : h.selger == nabo::Ved ? g.Antall(VED) * 2 < n.nokVed : g.Antall(STEIN) < n.stein;
	if (nabo::Vanlig(nabo::Gods(h.selger)) * h.antall * (lite ? 10 : 5) < nabo::Vanlig(nabo::Gods(h.vil)) * h.pris * (lite ? 5 : 4)) return nullptr;
	while (k && !Avser(g, n, h.vil, k * h.pris)) --k; return k && g.Baathandel(k) ? "The folk traded with the boat at the dock" : nullptr;
}

static const char* Handelen(Bygd& g, const Lagernaa& n)
{
	using byskjerm::Svar; if (g.utland.byer.empty() || g.strid.flokk) return nullptr; const nabo::Bygda vi = g.Vi();
	if (g.allianser.tilbud >= 0) { Svar s; s.hva = Svar::Enig; s.by = g.allianser.tilbud; g.Gjennomfor(s); if (g.allianser.tilbud < 0) return nullptr; } // det sies alt fra om alliansen
	if (const nabo::Tilbud t = g.utland.tilbud; t.by >= 0 && Avser(g, n, t.gir, t.girAntall) && g.Romfor(nabo::Gods(t.faar)) >= t.faarAntall && nabo::Vanlig(nabo::Gods(t.faar)) * t.faarAntall * 5 >= nabo::Vanlig(nabo::Gods(t.gir)) * t.girAntall * 4 && nabo::TaImot(g.utland, vi))
	{
		Svar s; s.hva = Svar::Byttet; s.by = t.by; s.tar[t.gir] = t.girAntall; s.faar[t.faar] = t.faarAntall; g.Gjennomfor(s); return "The folk made a trade with the visitors";
	}
	// Selv går de bare når det er mye av noe og lite av noe annet, og aldri om vinteren
	if (n.vinter || n.voksne < 2 * REISEFOLK + 2 || g.Ute() || g.utland.krav.by >= 0) return nullptr; const int vil = Ledervalg(g, Omraade::Handel);
	const int lite = g.Mat() * 2 < n.nokMat || vil == HANDEL_MAT ? nabo::Mat : g.Antall(VED) * 2 < n.nokVed ? nabo::Ved : g.Antall(STEIN) < n.stein ? nabo::Stein : -1; const int tar = REISEFOLK * nabo::BAERER;
	int gir = -1; for (int k = 0; k < nabo::GODS; ++k) if (k != lite && Avser(g, n, k, tar) && (gir < 0 || nabo::Vanlig(nabo::Gods(k)) > nabo::Vanlig(nabo::Gods(gir)))) gir = k;
	if (gir < 0 || (lite < 0 && vil != HANDEL_SELG)) return nullptr; const int faar = lite >= 0 ? lite : gir == nabo::Mat ? nabo::Ved : nabo::Mat;
	int til = -1; for (size_t i = 0; i < g.utland.vet.size(); ++i) if (const nabo::Vet& k = g.utland.vet[i]; k.sett && k.lever && k.tillit > nabo::UVENN / 2 && nabo::Reise(g.utland, nabo::VI, int(i), vi) <= REISE_LANGT && (til < 0 || k.tillit > g.utland.vet[size_t(til)].tillit)) til = int(i);
	if (til < 0) return nullptr; int gods[nabo::GODS] = {}; gods[gir] = tar; const int flokk = g.utland.nesteFlokk; if (!nabo::Handle(g.utland, vi, til, gods, REISEFOLK, nabo::Gods(faar))) return nullptr;
	Svar s; s.hva = Svar::Sendt; s.by = til; s.flokk = flokk; s.folk = REISEFOLK; std::copy_n(gods, int(nabo::GODS), s.tar); g.Gjennomfor(s); return "The folk sent traders to another town";
}

// Noen krever varer. De som er klare til å slåss, vil nekte. Er de færre, betaler byen hvis den har råd
static const char* Kravet(Bygd& g)
{
	const nabo::Krav k = g.utland.krav; if (k.by < 0 || k.svart || g.strid.flokk) return nullptr; const nabo::Bygda vi = g.Vi();
	if (g.Stemmer(avgjorelse::Slag::Krig, k.by).valg != 1 && nabo::Betal(g.utland, vi)) { byskjerm::Svar s; s.hva = byskjerm::Svar::Betalt; s.by = k.by; std::copy_n(k.gods, int(nabo::GODS), s.tar); g.Gjennomfor(s); return "The folk chose to pay what was demanded"; }
	return nabo::Nekt(g.utland) ? "The folk refused to pay. They are ready to fight" : nullptr;
}

void Bygd::Bystyre()
{
	if (strid.flokk || Natt() || folk.empty() || tikk % SER_ETTER) return;
	const bool jobber = Folkene(Omraade::Jobber), bygger = Folkene(Omraade::Bygging), mat = Folkene(Omraade::Mat), handel = Folkene(Omraade::Handel), ut = Folkene(Omraade::Utforsking); if (!jobber && !bygger && !mat && !handel && !ut) return;
	const auto si = [&](const char* s) { if (s) Si(Hendelse::Nytt, s, nullptr); }; const Lagernaa n = SeEtter(*this); if (!n.voksne) return;
	if (tikk % PLANLEGGER == 0) { if (mat) si(Jordene(*this, n)); if (bygger) si(Byggene(*this, n)); }
	if (tikk % DOGN == PLANLEGGER) { if (mat) si(Maten(*this, n)); if (handel && Folkene(Omraade::Forsvar)) si(Kravet(*this)); if (handel) { si(Baaten(*this, n)); si(Handelen(*this, SeEtter(*this))); } if (bygger) si(Brua(*this, SeEtter(*this))); }
	if (jobber) { Jobbene(*this, tikk % PLANLEGGER ? n : SeEtter(*this)); if (tikk % RYDDER == 0) VeiTilVannet(*this); }
	else if (Utforskes(*this) && n.folk >= FOLK_UTFORSK && !n.vinter && Vokser() && !Med(*this, Jobb::Utforsk)) for (Folk& f : folk) if (!f.barn && f.jobb == Jobb::Ingen && !Sengeliggende(f) && GiJobb(f.id, Jobb::Utforsk)) break; // spilleren gir jobbene, så bare en ledig går
}
}
