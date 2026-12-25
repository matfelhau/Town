// Brygga: stedet den kan stå, de som fisker fra den, og handelsbåten som legger til der. Båtens egne regler står i Handelsbaat.*
// Brygga er 3 x 3 ruter, og alle ligger i vannet: gangen fra land tar to, og hodet ytterst tre. Fra land går det bare an å gå ut ett sted, og der står de i reglene. På skjermen går de ut.
// Ting::mengde sier hvor landet er, også på tomten. Varene om bord er ute av regnskapet til byen: de står i utland.ut til båten er hjemme, og kommer tilbake i utland.inn.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
using nabo::GODS; using nabo::Gods;
// Tallene er trådens valg og er ikke sett av Mathias
constexpr int BRYGGE_VED = 20, ARBEID_BRYGGE = 60000, BRYGGE_FOLK = 3;
constexpr int FORT = 115;                       // så mye raskere går det å fiske fra brygga, i prosent
constexpr int NAERHET = 24;                     // den som fisker så nær en brygge, tar en ledig plass der selv
constexpr int ONSKER = 2, LETER = 16;           // så mange fiskere uten plass må det være før de ønsker seg en brygge, og så langt fra stedet de fisker de ser seg om
constexpr int UENDELIG = 1 << 29;               // som i Vei.cpp: ingen vei fra bålet
constexpr int PARTI = 4, IGJEN = 20;            // varer i hvert parti, og ved eller stein en by ikke gir fra seg. Mat holder de av til tre dager, som ellers

const Arbeidsplass& Bygd::Bryggeplass() { static const Arbeidsplass a{Slag::Brygge, Jobb::Fiske, FISK, "Dock", BRYGGE_FOLK, 0, 0, 0, 0}; return a; }
void Bygd::Bryggepris(int& ved, int& stein, int& arbeid) { ved = BRYGGE_VED; stein = 0; arbeid = ARBEID_BRYGGE; }

// ------------------------------------------------ stedet
std::pair<int, int> Bygd::Bryggefot(const Ting& t)
{
	switch (t.mengde) { case NORD: return {t.x + 1, t.y - 1}; case VEST: return {t.x - 1, t.y + 1}; case OST: return {t.x + 3, t.y + 1}; default: return {t.x + 1, t.y + 3}; }
}

// Siden landet er på, eller 0 når det ikke er plass. Ytterst må det være åpent vann, så en båt kan legge til. Nord først, for da synes brygga best
int Bygd::Bryggeside(int x, int y) const
{
	const auto aapent = [&](int a, int b) { return Fiskevann(a, b) && Kjent(a, b) && !Vad(a, b) && !Paa(a, b) && !Veien(a, b) && !veier.bestilt.count({a - HjorneX(), b - HjorneY()}); };
	for (int b = 0; b < 3; ++b) for (int a = 0; a < 3; ++a) if (!aapent(x + a, y + b)) return 0;
	for (const int side : {NORD, VEST, OST, SOR})
	{
		Ting t; t.x = x; t.y = y; t.mengde = side; const auto [fx, fy] = Bryggefot(t); const Ting* p = Paa(fx, fy); if (!Fri(fx, fy) || !Kjent(fx, fy) || Vad(fx, fy) || (p && p->slag != Slag::Haug && p->slag != Slag::Spire)) continue;
		bool ute = true; for (int i = 0; i < 3; ++i) ute = ute && (side == NORD ? aapent(x + i, y + 3) : side == SOR ? aapent(x + i, y - 1) : side == VEST ? aapent(x + 3, y + i) : aapent(x - 1, y + i));
		if (ute) return side;
	}
	return 0;
}

// Stedet nærmest dem som fisker uten en plass på ei brygge. Tomt når de er for få, når det alt er ledig i nærheten, eller når de har noe annet å bygge ferdig. Endrer ingenting, så skjermen kan spørre når den vil
Bygd::Bryggested Bygd::Bryggeforslag() const
{
	Bryggested best; if (!Alle(Slag::Tomt).empty() || strid.flokk) return best;
	std::vector<std::pair<int, int>> fiskere; for (const Folk& f : folk) if (!f.barn && f.jobb == Jobb::Fiske && !IHytte(f) && f.grunn != Grunn::IngenVann) fiskere.push_back({f.ox, f.oy});
	for (const int id : Alle(Slag::Brygge)) if (!rives.count(id) && int(Arbeidere(id).size()) < BRYGGE_FOLK) { const auto [x, y] = Bryggefot(ting.at(id)); std::erase_if(fiskere, [&](const auto& q) { return std::max(std::abs(q.first - x), std::abs(q.second - y)) <= NAERHET; }); }
	if (int(fiskere.size()) < ONSKER) return best;
	const bool rot = Rotfeste(); int mest = 0; long long kort = 0;
	for (const auto& [mx, my] : fiskere)
	{
		int n = 0; for (const auto& q : fiskere) n += std::max(std::abs(q.first - mx), std::abs(q.second - my)) <= LETER; if (n < ONSKER || n < mest) continue;
		for (int y = std::max(0, my - LETER); y <= std::min(H - 3, my + LETER); ++y) for (int x = std::max(0, mx - LETER); x <= std::min(B - 3, mx + LETER); ++x)
		{
			if (!Vann(x + 1, y + 1)) continue; Ting t; t.x = x; t.y = y; t.mengde = Bryggeside(x, y); if (!t.mengde) continue; const auto [fx, fy] = Bryggefot(t); const int vei = rot ? fraRot[size_t(fy) * B + fx] : 0; /* uten avstandene sier KanBygge om noen kommer dit */ if (vei >= UENDELIG) continue;
			const long long d = std::max(std::abs(fx - mx), std::abs(fy - my)) * 10LL + vei; if ((n > mest || d < kort) && KanBygge(Slag::Brygge, x, y)) { mest = n; kort = d; best = {x, y, n}; } // kort vei fra bålet, for fisken skal bæres hjem
		}
	}
	return best;
}

bool Bygd::RivBrygge(int id, bool paa)
{
	const auto i = ting.find(id); if (i == ting.end() || i->second.slag != Slag::Brygge || (paa ? !rives.insert(id).second : !rives.erase(id))) return false;
	i->second.arbeid = 0; if (!paa) Slepp(id); return true;
}

// ------------------------------------------------ fiskerne
void Bygd::TilBrygga(Folk& f)
{
	int best = -1, bd = NAERHET + 1; if (f.barn || f.gaaDit) return;
	for (const int id : Alle(Slag::Brygge)) if (const Ting& t = ting.at(id); !rives.count(id) && int(Arbeidere(id).size()) < BRYGGE_FOLK) if (const auto [x, y] = Bryggefot(t); std::max(std::abs(x - f.ox), std::abs(y - f.oy)) < bd && Naa(t) >= 0) { bd = std::max(std::abs(x - f.ox), std::abs(y - f.oy)); best = id; }
	if (best >= 0) f.hytte = best;
}

// De bærer fangsten hjem selv, som andre fiskere, så maten aldri blir liggende og vente på et bud
bool Bygd::VelgBrygge(Folk& f, const Ting& h)
{
	const bool vinter = Tid() == Aarstid::Vinter; const int gir = vinter ? Vinterfisk() : tall::GIR_FISK; if ((f.antall && f.vare != FISK) || f.antall + gir > Baerer(f)) return false;
	if (Plass(f, FISK) < gir) { f.grunn = Grunn::FulltLager; return false; }
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Fiske; p.maal = h.id; p.rute = Naa(h); p.vare = FISK; p.antall = gir; p.igjen = (vinter ? tall::ARBEID_FISK_VINTER : tall::ARBEID_FISK) * 100 / FORT; if (f.kast) p.igjen = std::min(p.igjen, f.kast);
	if (p.rute < 0 || Unngaas(f, h.id)) { f.grunn = Grunn::IngenVann; return false; }
	return Sett(f, p);
}

// ------------------------------------------------ handelsbåten
// Det en by helst vil bytte bort, og det den mangler mest. ledig er det den kan avse
handelsbaat::Handel Bygd::Baattilbud(int by, handelsbaat::Last& ledig) const
{
	const nabo::By& b = utland.byer[size_t(by)]; const int vinter = Vinterdager(); handelsbaat::Handel h; h.antall = 0; int har = -1, vil = -1; long long mest = 0;
	for (int g = 0; g < GODS; ++g) { ledig[size_t(g)] = std::max(0, b.lager[g] - (g == nabo::Mat ? 3 * b.MatPerDag() : IGJEN)); if (const long long n = 1LL * ledig[size_t(g)] * nabo::Vanlig(Gods(g)); ledig[size_t(g)] >= PARTI && n > mest) { mest = n; har = g; } }
	for (int g = 0; g < GODS; ++g) if (g != har && (vil < 0 || nabo::Verdi(b, Gods(g), vinter) * nabo::Vanlig(Gods(vil)) > nabo::Verdi(b, Gods(vil), vinter) * nabo::Vanlig(Gods(g)))) vil = g;
	if (har < 0) return h;
	const int pris = b.alliert ? nabo::PRIS_ALLIERT : b.tillit > nabo::VENN ? nabo::VENNEPRIS : nabo::PRIS, del = 100 * nabo::Verdi(b, Gods(vil), vinter);
	h.selger = har; h.vil = vil; h.antall = PARTI; h.pris = std::max(1, (PARTI * nabo::Verdi(b, Gods(har), vinter) * pris + del - 1) / del); return h;
}

// Hver morgen. Uten brygge og uten båt røres ikke tilfeldigheten, så eldre bygder går som før
void Bygd::Baatmorgen()
{
	const bool brygge = !Alle(Slag::Brygge).empty() && !strid.flokk; if (!brygge && !baat.dager) return;
	std::vector<int> kan; for (int i = 0; i < int(utland.byer.size()); ++i) if (const nabo::By& b = utland.byer[size_t(i)]; b.lever && b.kjenner && !b.syk && !b.sult && b.tillit > nabo::UVENN && !b.Angrepnylig(Dag()) && utland.krav.by != i && utland.vet[size_t(i)].dag >= 0) kan.push_back(i);
	const uint32_t slump = Kast(); int by = -1; handelsbaat::Last ledig{}; handelsbaat::Handel tilbud; if (!baat.dager && !kan.empty()) { by = kan[size_t(Slump(int(kan.size())))]; tilbud = Baattilbud(by, ledig); }
	const handelsbaat::Reise r = handelsbaat::Morgen(baat, brygge, by, tilbud, ledig, slump); if (r.by < 0) return;
	nabo::By& b = utland.byer[size_t(r.by)]; for (size_t g = 0; g < size_t(GODS); ++g) { b.lager[g] += r.hjem[g] - r.ut[g]; utland.ut[g] += r.ut[g]; utland.inn[g] += r.hjem[g]; if (!b.lever) { b.lager[g] -= r.hjem[g]; utland.brukt[g] += r.hjem[g]; } }
	byskjerm::Linje l; l.dag = l.hendte = Dag(); l.by = r.by; l.slag = nabo::Nyhet::Avtalt; l.ord = baat.dager ? "A trading boat from " + b.navn + " has come to our dock" : "The trading boat from " + b.navn + " has sailed home"; dagbok.Legg(l); bynytt.push_back(l);
}

// Så mange partier bygda kan bytte nå. Ingen gir bort maten de trenger i dag, og alt må få plass på lageret
int Bygd::Baatpartier() const
{
	if (!baat.dager || strid.flokk || Alle(Slag::Brygge).empty()) return 0; const auto& h = baat.handel; const nabo::Bygda vi = Vi();
	const int har = vi.lager[h.vil] - (h.vil == nabo::Mat ? vi.folk * nabo::MAT_VOKSEN : 0); return std::max(0, std::min({baat.last[size_t(h.selger)] / h.antall, har / h.pris, Romfor(Gods(h.selger)) / h.antall}));
}
bool Bygd::Baathandel(int partier)
{
	if (partier < 1 || partier > Baatpartier()) return false;
	const nabo::Bygda vi = Vi(); handelsbaat::Last lager{}; std::copy_n(vi.lager, int(GODS), lager.begin()); const handelsbaat::Handel h = handelsbaat::Bytt(baat, lager, partier); if (!h.antall) return false;
	int gir[GODS] = {}, faar[GODS] = {}; gir[h.vil] = h.pris; faar[h.selger] = h.antall; Betal(gir); Motta(faar); ++teller.handler; allianse::Handlet(allianser, utland, baat.by, Dag()); return true;
}
bool Bygd::LesBaat(std::istream& i) { return handelsbaat::Les(i, baat) && baat.by < int(utland.byer.size()); }
}
