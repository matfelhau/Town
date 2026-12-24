#include "Bygd.h"
#include <algorithm>
#include <numeric>

// Hvem folkene i bygda er: de første, de som flytter hit, og hva barna arver. Selve reglene står i Folkelag, Utseende og Person.
namespace gard
{
using person::Fag;
std::shared_ptr<const katalog::Katalog> Bygd::Deler;
constexpr int KANDIDATER = 8;                      // så mange prøves når noen i bygda er alene
constexpr int REIST_SAMMEN = familie::PAR_KJENT * 7 / 10; // de første har reist hit sammen, så de har alt et forhold til hverandre
constexpr int START_FLINK = 150, START_BAERER = 10, NABOSTEDER = 8; constexpr size_t NAVN_HOLDER = 160; /* så mange navn kan være opptatt før noen må hete Pip2 */ // de første er litt flinkere enn andre, og én av dem bærer mer. Innflyttere kommer fra så mange steder

folkelag::Navneliste Bygd::Navnene() const { folkelag::Navneliste l; for (const Folk& f : folk) l.push_back(f.navn); for (const Ferd& q : ferder) for (const Folk& f : q.folk) l.push_back(f.navn); return l; }
// Den som er død, er alene om navnet sitt, så graven og historien ikke ser ut til å gjelde en nyinnflyttet. Er bygda stor, glemmes de eldste først, så det alltid er navn igjen
folkelag::Navneliste Bygd::Opptattenavn() const
{
	folkelag::Navneliste l = Navnene(); const size_t rom = l.size() < NAVN_HOLDER ? NAVN_HOLDER - l.size() : 0; std::vector<const livslop::Grav*> d; for (const auto* v : {&graver, &savnede}) for (const livslop::Grav& g : *v) d.push_back(&g);
	std::stable_sort(d.begin(), d.end(), [](const livslop::Grav* a, const livslop::Grav* b) { return a->dag > b->dag; }); for (size_t i = 0; i < std::min(rom, d.size()); ++i) l.push_back(d[i]->hvem.navn); return l;
}

static void TilFerdighet(Folk& f) { std::vector<int> e(size_t(person::FAG), 100); for (int j = 1; j < int(Jobb::Antall); ++j) e[size_t(Bygd::Faget(Jobb(j)))] = f.evne[j]; person::SettEvner(f.person, e); }
static_assert(int(Jobb::Sank) == int(Fag::Sank) && int(Jobb::Skog) == int(Fag::Skogvokt) && int(Jobb::Utforsk) == int(Fag::Utforsk) && int(Jobb::Baer) == int(Fag::Baer), "jobbene skal ha samme tall som fagene");
void Bygd::Vis(Folk& f) { for (int j = 1; j < int(Jobb::Antall); ++j) f.evne[j] = 100 + f.person.ferdighet[int(Faget(Jobb(j)))] / 100; f.plass = f.barn ? f.plass : person::Baerer(f.person, f.plass); }
void Bygd::Husker(Folk& f) { for (int j = 1; j < int(Jobb::Antall); ++j) if (const int fag = int(Faget(Jobb(j))), n = person::FraEvne(f.evne[j]); fag && n > f.person.ferdighet[fag]) { f.person.ferdighet[fag] = n; f.person.topp[fag] = std::max(f.person.topp[fag], n); } }

int Bygd::NyttMenneske(const folkelag::Menneske& m, int x, int y)
{
	Folk f; f.id = nesteId++; f.navn = m.navn; f.x = f.tx = f.ox = x; f.y = f.ty = f.oy = y; f.kvinne = m.kvinne; f.gammel = m.Gammel(); f.alder = m.alder;
	f.figur = familie::VoksenFigur(Liste(), f.kvinne, Kast()); // brukes av skjermen til den setter sammen figurene selv
	f.utseende = m.utseende; f.person = m.person; f.hjem = int(m.hjem.biom); f.yrke = m.yrke; Vis(f); f.behov = behov::Start(uint32_t(f.id)); person::Husk(f.person, person::Minne::Kom, Dag()); folk.push_back(f); return f.id;
}

void Bygd::Startfolk(int cx, int cy)
{
	static constexpr int STED[4][2] = {{-2, 2}, {2, 0}, {1, 2}, {-1, -2}};
	struct Reist { std::vector<Folk>& f; ~Reist() { for (size_t i = 0; i < f.size(); ++i) for (size_t k = 0; k < i; ++k) person::FraKjent(f[k].person, f[k].id, f[k].navn, f[i].person, f[i].id, f[i].navn, REIST_SAMMEN); } } reist{folk};
	if (!Deler) { static const char* NAVN[4] = {"Ida", "Bo", "Ned", "Ada"}; for (int i = 0; i < 4; ++i) NyFolk(NAVN[i], cx + STED[i][0], cy + STED[i][1]); return; }
	const auto l = folkelag::Startfolk(*Deler, Kast(), 4); int sterk = 0; for (int i = 1; i < 4; ++i) { const auto kropp = [&](int n) { return l[size_t(n)].person.trekk[int(person::Akse::Kropp)]; }; if (kropp(i) > kropp(sterk)) sterk = i; }
	for (int i = 0; i < 4; ++i)
	{
		Folk& f = *Finn(NyttMenneske(l[size_t(i)], cx + STED[i][0], cy + STED[i][1])); if (int(f.yrke) < person::FAG_NAA) f.evne[int(f.yrke)] = std::max(f.evne[int(f.yrke)], START_FLINK); // de første kan alltid noe fra starten av spillet
	 if (i == sterk) f.plass = START_BAERER; TilFerdighet(f);
	}
}

// En ny fra et av stedene rundt. De som kommer fra samme sted, ligner litt på hverandre
int Bygd::Innflytter(int x, int y)
{
	const uint32_t sted = landfro ? katalog::Bland(landfro, uint32_t(Slump(NABOSTEDER))) : Kast(); /* den faste dalen har ikke noe eget land rundt seg */ const folkelag::Hjem hjem{sted, Biom(katalog::Bland(sted, 1) % uint32_t(ALLE_BIOMER))};
	// er noen alene uten at noen her passer for dem, prøves flere, og den første som kan bli glad i en av dem, kommer. Ellers kunne de første i bygda blitt gående alene
	const auto alle = Liste(), foer = Foer(); std::vector<const Folk*> ledige, alene; for (const Folk& f : folk) if (!f.barn && !f.gammel && f.partner < 0) ledige.push_back(&f);
	for (const Folk* f : ledige) if (std::none_of(ledige.begin(), ledige.end(), [&](const Folk* g) { return familie::KanBliPar(alle, f->id, g->id, foer); })) alene.push_back(f);
	const auto tatt = Opptattenavn(); folkelag::Menneske m = folkelag::Lag(*Deler, Kast(), hjem, familie::ALDER_VOKSEN, tatt);
	for (int n = 1; n < KANDIDATER && !alene.empty() && std::none_of(alene.begin(), alene.end(), [&](const Folk* f) { return familie::Passer(f->kvinne, Legningen(*f), m.kvinne, familie::Legningen(m.utseende.fro)); }); ++n) m = folkelag::Lag(*Deler, Kast(), hjem, familie::ALDER_VOKSEN, tatt);
	return NyttMenneske(m, x, y);
}

// Et barn født i bygda. Har den ene forelderen dratt, kommer den andre halvdelen fra en vi ikke vet hvem var. navn er om barnet også skal få et navn
void Bygd::Arv(Folk& k, uint32_t slump, bool navn)
{
	const katalog::Katalog& d = *Deler; const Folk *m = Finn(k.mor), *q = Finn(k.far); const Biom her = BiomPaa(k.x, k.y); const auto Tall = [&](uint32_t n) { return katalog::Bland(slump, n); };
	const utseende::Utseende ukjent = utseende::Fremmed(d, Tall(1)); const person::Person fremmed = person::FraFigur("", std::to_string(Tall(2)));
	if (navn) k.navn = folkelag::LedigNavn(d, k.kvinne, {landfro, her}, Tall(3), Opptattenavn());
	k.utseende = utseende::NyttBarn(d, m ? m->utseende : ukjent, q ? q->utseende : ukjent, Tall(4)); k.person = person::NyttBarn(m ? m->person : fremmed, q ? q->person : fremmed, k.navn, Tall(5));
	k.utseende.stil = folkelag::Stilen(d, k.person, her, Tall(6)); k.hjem = folkelag::HER; TilFerdighet(k);
}

// Gir utseende og personlighet til dem som mangler det: alle i gamle lagringer. De 24 faste ser ut som før, og barn med kjente foreldre arver
void Bygd::Kjennetegn()
{
	// uten delene får alle likevel en personlighet, så de kan bli venner og uvenner
	if (!Deler) { for (Folk& f : folk) if (f.hjem == Folk::UKJENT && f.person == person::Person()) { f.person = person::FraFigur(f.figur, f.navn); TilFerdighet(f); } return; }
	const auto Ligne = [&](Folk& f, const std::function<utseende::Utseende(uint32_t)>& utkast) { const utseende::Utseende forst = f.utseende; const auto& s = Deler->stiler; utseende::Gjenkjenn(*Deler, f.utseende, f.figur, {f.kvinne, f.barn, false}, [&](uint32_t n) { utseende::Utseende u = n ? utkast(n) : forst; u.stil = n % 2 ? s[katalog::Bland(u.fro, 7) % s.size()].navn : forst.stil; return u; }); };
	const auto Arver = [&](Folk& f) { const Folk *m = Finn(f.mor), *q = Finn(f.far); if (m && q) Ligne(f, [&](uint32_t n) { return utseende::NyttBarn(*Deler, m->utseende, q->utseende, katalog::Bland(f.utseende.fro, n)); }); }; // den som er voksen, er fortsatt barn av foreldrene sine, men av alle de kunne fått, ligner dette mest på figuren
	std::vector<size_t> l(folk.size()); std::iota(l.begin(), l.end(), size_t(0)); std::sort(l.begin(), l.end(), [&](size_t a, size_t b) { return folk[a].id < folk[b].id; }); // foreldrene er alltid eldre enn barna
	for (size_t i : l)
	{
		Folk& f = folk[i]; if (f.hjem != Folk::UKJENT) continue;
		const auto kjente = f.person.kjente; const auto historie = f.person.historie; struct Behold { Folk& f; decltype(kjente)& k; decltype(historie)& h; ~Behold() { f.person.kjente = k; f.person.historie = h; } } behold{f, kjente, historie}; // det de har opplevd, blir med
		if (Finn(f.mor) || Finn(f.far)) { Arv(f, katalog::Bland(uint32_t(f.id), 0x4132u), false); if (!f.barn) Arver(f); else if (const katalog::Fast* b = Deler->FinnBarn(f.figur)) { f.utseende.farge = b->farge; f.utseende.farge2 = b->farge2; } continue; } // tallet er fast, så barnet blir likt hver gang lagringen åpnes. Barnefiguren var tilfeldig, så av den er det bare fargen på klærne som blir med
		f.utseende = utseende::FraFigur(*Deler, f.figur, f.navn); f.person = person::FraFigur(f.figur, f.navn); f.hjem = f.mor >= 0 || f.far >= 0 ? folkelag::HER : int(katalog::Tall(f.navn) % uint32_t(ALLE_BIOMER));
		f.utseende.stil = folkelag::Stilen(*Deler, f.person, f.hjem < 0 ? BiomPaa(f.x, f.y) : Biom(f.hjem), f.utseende.fro); TilFerdighet(f);
		// har personen et annet navn enn figuren sin, får den første klærne til figuren, og resten noe som ligner
		if (!f.barn && f.utseende.fast.empty() && Deler->FinnFast(f.figur)) { if (std::none_of(folk.begin(), folk.end(), [&](const Folk& o) { return o.utseende.fast == f.figur || (o.hjem == Folk::UKJENT && o.figur == f.figur && familie::FinnVoksen(o.navn) && familie::FinnVoksen(o.navn)->figur == f.figur); })) f.utseende.fast = f.figur; else Ligne(f, [&](uint32_t n) { utseende::Utseende u = f.utseende; u.fro = katalog::Bland(u.fro, n); return u; }); }
		if (!f.barn && f.hjem >= 0) { int best = f.person.liker[0]; for (int j = 1; j < int(Jobb::Antall); ++j) if (f.evne[j] > f.evne[best]) best = j; f.yrke = Faget(Jobb(best)); }
	}
}

std::string Bygd::Bakgrunn(const Folk& f) const
{
	if (!Deler) return "";
	const auto i = innflyttere.kom.find(f.id); const bool vet = i != innflyttere.kom.end(); const nabo::By* by = Fodebyen(f); const std::string fra = vet ? i->second.fra : ""; // den som flyttet hit, vet vi både hvor kom fra og hvorfor
	const std::string ut = folkelag::Bakgrunn(*Deler, f.person, f.barn ? Fag::Ingen : f.yrke, f.hjem, f.barn, f.utseende.fro, by ? by->navn : fra, vet ? innflytter::Setning(i->second.grunn) : "");
	return !f.barn && by && !fra.empty() && fra != by->navn ? ut + " Moved here from " + fra + "." : ut; // født i én by, men bodde i en annen
}
drakt::Drakt Bygd::Klaer(const Folk& f) const { return utseende::Kle(*Deler, f.utseende, {f.kvinne, f.barn, f.gammel, f.jobb == Jobb::Laerer ? 0 : int(f.jobb), Tid() == Aarstid::Vinter, f.jobb == Jobb::Laerer ? "laerer" : "", -1, f.alder}); }
}
