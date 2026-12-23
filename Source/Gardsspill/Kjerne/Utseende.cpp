#include "Utseende.h"
#include "Familie.h"
#include "Person.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::utseende
{
using namespace drakt;
using person::Fag;

struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
	bool Prosent(int p) { return Kast(100) < p; }
	template <class T, size_t N> T Av(const T (&l)[N]) { return l[size_t(Kast(int(N)))]; }
};
static uint32_t Tall(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h; }

// ------------------------------------------------ det man ser
constexpr int LYS_HUD = 32, MORK_HUD = 55;
int Hud(const Gener& g) { return (g.hud[0] + g.hud[1] + 1) / 2; }
int Krus(const Gener& g) { return (g.krus[0] + g.krus[1] + 1) / 2; }
Haarfarge Haar(const Gener& g)
{
	const int hoy = std::max(g.haar[0], g.haar[1]), lav = std::min(g.haar[0], g.haar[1]); const bool rod = g.rod[0] && g.rod[1];
	if (hoy == 3) return lav >= 2 ? Haarfarge::Svart : rod ? Haarfarge::Kastanje : Haarfarge::Morkebrun;
	if (Hud(g) > MORK_HUD) return Haarfarge::Morkebrun; // lyst hår hører til lys hud
	if (hoy == 2) return rod ? Haarfarge::Kastanje : Haarfarge::Brun;
	return rod ? Haarfarge::Rod : hoy == 1 ? Haarfarge::Blond : Haarfarge::Lys;
}
int Oye(const Gener& g) { const int o = std::max(g.oye[0], g.oye[1]); return Hud(g) > MORK_HUD ? std::max(o, 3) : o; }
uint32_t Iris(const Gener& g)
{
	static constexpr uint32_t F[] = {0x3f86c0, 0x6d8798, 0x3f8f5c, 0xb0782a, 0x7a4a22, 0x4a2a18}, LYSERE[] = {0x3f86c0, 0x5a86ac, 0x4a9a86, 0xa8853a, 0x8e5c2c, 0x5c3820}; // litt lysere når det andre anlegget er lyst
	const int o = Oye(g); return (std::min(g.oye[0], g.oye[1]) < 3 && o != std::min(g.oye[0], g.oye[1]) ? LYSERE : F)[o];
}
bool Fregner(const Gener& g) { return Hud(g) < LYS_HUD && (g.fregner[0] || g.fregner[1]); }

const char* Haarnavn(const Gener& g, bool gammel) { static const char* T[] = {"Black hair", "Dark brown hair", "Brown hair", "Auburn hair", "Red hair", "Blond hair", "Light blond hair"}; return gammel ? "White hair" : T[int(Haar(g))]; }
const char* Oyenavn(const Gener& g) { static const char* T[] = {"Blue eyes", "Grey eyes", "Green eyes", "Hazel eyes", "Brown eyes", "Dark brown eyes"}; return T[Oye(g)]; }

// ------------------------------------------------ frisyrer. Under en hatt brukes de to siste, så håret ikke stikker opp gjennom den
struct Frisyre { const char *bak, *foran, *bakHatt, *foranHatt; int fra, til; }; // krus fra og til
static constexpr Frisyre KVINNER[] = {
	{"langt", "langt", "langt", "langt", 0, 1}, {"langt", "pannelugg", "langt", "pannelugg", 0, 1}, {"halvlang", "skill", "halvlang", "skill", 0, 1}, {"bob", "bob", "bob", "bob", 0, 1}, {"", "pikse", "", "pikse", 0, 1},
	{"bolger", "bolger", "bolger", "bolger", 1, 2}, {"hale", "sving", "hale", "sving", 0, 2}, {"hoyhale", "stramt", "hale", "stramt", 0, 2}, {"", "flette", "", "flette", 0, 2}, {"", "krone", "", "skill", 0, 2},
	{"", "fletter", "", "fletter", 0, 3}, {"knute", "stramt", "", "stramt", 0, 3}, {"knute", "skill", "", "skill", 0, 1}, {"tobuns", "stramt", "", "stramt", 1, 3},
	{"krull", "krull", "krull", "stramt", 2, 3}, {"afro", "afro", "krull", "stramt", 3, 3}, {"locs", "locs", "locs", "locs", 3, 3}, {"hoyhale", "rader", "hale", "rader", 3, 3}};
static constexpr Frisyre MENN[] = {
	{"", "kort", "", "kort", 0, 1}, {"", "sidesveis", "", "kort", 0, 1}, {"", "bakover", "", "bakover", 0, 1}, {"", "topp", "", "kort", 0, 1}, {"", "bollekutt", "", "bollekutt", 0, 1}, {"halvlang", "floke", "halvlang", "floke", 0, 1}, {"", "sving", "", "sving", 0, 1},
	{"", "bustete", "", "kort", 0, 2}, {"bolle", "bakover", "", "bakover", 0, 2}, {"", "smaakrull", "", "snau", 1, 3}, {"", "snau", "", "snau", 2, 3}, {"", "flat", "", "snau", 3, 3}, {"afro", "afro", "", "snau", 3, 3}, {"locs", "locs", "locs", "locs", 3, 3}, {"", "rader", "", "rader", 3, 3}};
static constexpr Frisyre JENTER[] = {
	{"rottehaler", "skill", "", "fletter", 0, 2}, {"langt", "langt", "langt", "langt", 0, 1}, {"langt", "pannelugg", "langt", "pannelugg", 0, 1}, {"bob", "bob", "bob", "bob", 0, 1}, {"", "pikse", "", "pikse", 0, 1}, {"bolger", "bolger", "bolger", "bolger", 1, 2}, {"hale", "sving", "hale", "sving", 0, 2},
	{"", "flette", "", "flette", 0, 2}, {"", "fletter", "", "fletter", 0, 3}, {"tobuns", "stramt", "", "stramt", 1, 3}, {"krull", "krull", "krull", "stramt", 2, 3}, {"afro", "afro", "krull", "stramt", 3, 3}, {"tobuns", "rader", "", "rader", 3, 3}};
static constexpr Frisyre GUTTER[] = {
	{"", "kort", "", "kort", 0, 1}, {"", "bollekutt", "", "bollekutt", 0, 1}, {"", "sidesveis", "", "kort", 0, 1}, {"halvlang", "sving", "halvlang", "sving", 0, 1}, {"", "bustete", "", "kort", 0, 2}, {"", "smaakrull", "", "snau", 1, 3}, {"", "snau", "", "snau", 2, 3}, {"afro", "afro", "", "snau", 3, 3}, {"", "rader", "", "rader", 3, 3}};

template <size_t N> static const Frisyre& Velg(const Frisyre (&l)[N], int krus, Terning& t) { std::vector<const Frisyre*> v; for (const Frisyre& f : l) if (krus >= f.fra && krus <= f.til) v.push_back(&f); return *v[size_t(t.Kast(int(v.size())))]; }

// ------------------------------------------------ de 24. Samme klær, hår og farger som figurene i figurer.js
struct Fast
{
	Gener g; bool bred; int farge, farge2; Frisyre h; const char* skjegg; bool tenner;
	const char* krage; char erme; Monster m; const char* over; int lag; const char* bein; int bunn, sko, pynt; bool bord, belte;
	const char* venstre; const char* hoyre; const char* hatt; int hattfarge; const char* hals; int halsfarge; std::vector<std::string> pynting; bool skjot; int topp = -1; /* når overdelen ikke har yndlingsfargen */
};
static Gener G(int hud, int h1, int h2, int rod, int o1, int o2, int krus, int fr = 0) { Gener g; g.hud[0] = g.hud[1] = hud; g.haar[0] = h1; g.haar[1] = h2; g.rod[0] = g.rod[1] = rod; g.oye[0] = o1; g.oye[1] = o2; g.krus[0] = g.krus[1] = krus; g.fregner[0] = g.fregner[1] = fr; return g; }
static const std::vector<Fast>& Faste()
{
	constexpr Monster I = Monster::Ingen, RU = Monster::Rute, ST = Monster::Strikk; const char* N = "ned"; const char* H = "hofte"; const char* L = "lomme";
	static const std::vector<Fast> F = { // rekkefølgen i Voksne()
		{G(76, 3, 3, 0, 4, 4, 3), false, Rod, Gul, {"knute", "stramt", "", "stramt", 0, 3}, "", true, "", 'l', RU, "overall", Bla, "bukse", Bla, Svart, Gul, false, false, H, N, "baand", Gul, "", 0, {"orering"}, false},
		{G(48, 3, 2, 0, 0, 0, 1), false, Gul, Vin, {"", "flette", "", "flette", 0, 3}, "", false, "skjorte", 'l', I, "", Gul, "bukse", Marine, Gront, Rod, false, false, N, N, "straa", Vin, "", 0, {}, true},
		{G(76, 3, 3, 0, 4, 4, 3), false, Gul, Rod, {"krull", "krull", "krull", "stramt", 0, 3}, "", true, "", 'l', I, "forkle", Lin, "kort", Gul, Laer, Rod, true, false, N, N, "", 0, "", 0, {"blomst", "kurv"}, false},
		{G(48, 3, 3, 0, 1, 1, 0), false, Lilla, Rosa, {"knute", "skill", "", "skill", 0, 3}, "", false, "", 'l', I, "", Lilla, "lang", Lilla, Bark, Gul, true, false, N, N, "", 0, "sjal", Rosa, {"brille_gull"}, false},
		{G(22, 1, 1, 1, 2, 2, 1, 1), false, Gront, Laer, {"bolger", "bolger", "bolger", "bolger", 0, 3}, "", false, "v", 'l', I, "", Gront, "kort", Gront, Laer, Lin, true, true, H, N, "", 0, "", 0, {}, false},
		{G(76, 3, 3, 0, 4, 4, 2), false, Korall, Gul, {"", "fletter", "", "fletter", 0, 3}, "", true, "", 'k', I, "", Korall, "bukse", Marine, Laer, Gul, false, true, N, N, "skaut", Hvit, "", 0, {"orering"}, false},
		{G(48, 2, 2, 0, 3, 3, 0), false, Oransje, Laer, {"bob", "bob", "bob", "bob", 0, 3}, "", true, "", 'l', I, "vest", Laer, "bukse", Graatre, Bark, Svart, false, true, H, N, "briller", 0, "", 0, {}, false},
		{G(22, 1, 1, 0, 0, 0, 0), false, Bla, Gul, {"", "flette", "", "flette", 0, 3}, "", false, "", 'l', I, "spenner", Bla, "lang", Bla, Laer, Gul, true, true, N, N, "", 0, "", 0, {}, false},
		{G(48, 3, 3, 0, 5, 5, 1), false, Vin, Gront, {"", "", "", "", 0, 3}, "", false, "", 'l', I, "", Vin, "lang", Vin, Bark, Messing, true, true, N, N, "", 0, "", Gront, {"hijab"}, false},
		{G(0, 2, 2, 1, 2, 2, 0, 1), false, Gronn, Lin, {"langt", "langt", "langt", "langt", 0, 3}, "", false, "v", 'l', I, "vest", Gronn, "bukse", Bark, Svart, Laer, false, true, N, N, "", 0, "", 0, {}, false, Lin},
		{G(100, 3, 3, 0, 5, 5, 1), false, Korall, Gul, {"langt", "langt", "langt", "langt", 0, 3}, "", false, "v", 'k', I, "", Lin, "kort", Korall, Laer, Gul, true, true, H, N, "", 0, "", 0, {"blomst", "orering"}, false, Lin},
		{G(0, 0, 0, 0, 0, 0, 0), false, Marine, Rod, {"hale", "sving", "hale", "sving", 0, 3}, "", false, "", 'l', ST, "", Marine, "bukse", Laer, Svart, Rod, false, false, H, N, "", 0, "skjerf", Rod, {}, false},
		{G(22, 1, 1, 1, 2, 2, 1), true, Rod, Gronn, {"", "krans", "", "krans", 0, 3}, "stort", false, "", 'l', RU, "seler", Laer, "bukse", Graatre, Bark, Bark, false, true, N, N, "lue", Gronn, "", 0, {"fugl"}, false},
		{G(0, 2, 1, 0, 3, 0, 1, 1), false, Gront, Gul, {"", "bustete", "", "kort", 0, 3}, "", false, "", 'l', I, "jakke", Gront, "bukse", Gront, Rod, Gul, false, false, N, N, "", 0, "skjerf", Gul, {"brille"}, false, Lin},
		{G(22, 3, 3, 0, 1, 1, 0), true, Graatre, Laer, {"", "krans", "", "krans", 0, 3}, "kort", false, "", 'k', I, "forkle", Laer, "bukse", Svart, Bark, Laer, false, false, H, N, "", 0, "", 0, {}, false},
		{G(22, 1, 1, 0, 0, 0, 0), false, Bla, Gul, {"", "kort", "", "kort", 0, 3}, "", true, "skjorte", 'l', RU, "", Bla, "bukse", Laer, Bark, Svart, false, true, N, L, "straa", Bla, "", 0, {}, false},
		{G(100, 3, 3, 0, 5, 5, 3), false, Oransje, Marine, {"", "snau", "", "snau", 0, 3}, "", true, "", 'l', I, "", Oransje, "bukse", Marine, Laer, Laer, false, true, N, N, "", 0, "", 0, {"veske"}, false},
		{G(0, 2, 2, 0, 2, 2, 0), false, Gronn, Rod, {"", "krans", "", "krans", 0, 3}, "kort", false, "", 'l', ST, "", Gronn, "bukse", Bark, Svart, Laer, false, false, L, L, "lue", Rod, "", 0, {}, false},
		{G(22, 2, 2, 1, 2, 2, 1), false, Lin, Laer, {"", "bustete", "", "kort", 0, 3}, "", true, "v", 'l', I, "vest", Laer, "bukse", Marine, Laer, Svart, false, true, H, N, "", 0, "", 0, {}, false},
		{G(0, 1, 1, 0, 0, 0, 1), true, Marine, Graatre, {"halvlang", "floke", "halvlang", "floke", 0, 3}, "kort", false, "", 'l', I, "", Marine, "bukse", Graatre, Bark, Laer, false, true, N, N, "", 0, "pels", 0, {}, true},
		{G(22, 3, 3, 0, 5, 5, 0), false, Marine, Rod, {"", "topp", "", "kort", 0, 3}, "", false, "", 'l', I, "jakke", Marine, "bukse", Svart, Rod, Rod, false, false, L, L, "", 0, "", 0, {}, false, Hvit},
		{G(48, 3, 3, 0, 5, 5, 1), false, Vin, Messing, {"", "kort", "", "kort", 0, 3}, "kort", false, "skjorte", 'l', I, "", Vin, "bukse", Svart, Laer, Messing, false, true, N, N, "", 0, "", 0, {}, true},
		{G(0, 1, 1, 1, 0, 0, 2, 1), false, Sennep, Gront, {"", "smaakrull", "", "snau", 0, 3}, "", true, "", 'l', ST, "", Sennep, "bukse", Gront, Laer, Gront, false, false, N, N, "", 0, "", 0, {}, false},
		{G(48, 2, 2, 0, 3, 3, 0), false, Lin, Vin, {"", "sving", "", "sving", 0, 3}, "stubb", false, "v", 'k', I, "", Lin, "bukse", Laer, Bark, Svart, false, true, N, H, "", 0, "skjerf", Vin, {}, false}};
	return F;
}

// ------------------------------------------------ hvem noen er
static constexpr int YNDLING[] = {Rod, Korall, Oransje, Sennep, Gul, Gronn, Gront, Bla, Marine, Lilla, Vin, Rosa}, TIL[][4] = {{Lin, Marine, Gul, Graatre}, {Lin, Gront, Marine, Hvit}, {Marine, Lin, Gront, Laer}, {Gront, Lin, Vin, Marine}, {Bla, Rod, Marine, Lin}, {Lin, Rod, Laer, Sennep}, {Gul, Lin, Korall, Laer}, {Gul, Hvit, Rod, Lin}, {Rod, Hvit, Sennep, Lin}, {Gul, Rosa, Lin, Hvit}, {Lin, Gront, Sennep, Graatre}, {Lin, Lilla, Hvit, Gront}};
static void Smak(Utseende& u, Terning& t) { const int f = t.Kast(12); u.farge = YNDLING[f]; u.farge2 = TIL[f][t.Kast(4)]; u.stil = uint32_t(t.Kast(1 << 16)) << 15 | uint32_t(t.Kast(1 << 15)); u.bred = t.Prosent(25); }

Utseende Fremmed(uint32_t slump)
{
	Terning t{slump}; Utseende u; Gener& g = u.g; const int h = t.Av({4, 10, 18, 24, 30, 40, 48, 55, 66, 76, 88, 98}); // hudtonen avgjør hva slags hår og øyne som er vanlige
	for (int i = 0; i < 2; ++i)
	{
		g.hud[i] = std::clamp(h + t.Kast(7) - 3, 0, 100);
		g.haar[i] = h < LYS_HUD ? t.Av({0, 1, 1, 2, 2, 3}) : 3; g.oye[i] = h < LYS_HUD ? t.Av({0, 0, 1, 2, 3, 4}) : h < MORK_HUD ? t.Av({3, 4, 4, 5}) : t.Av({4, 5, 5});
		g.krus[i] = h < LYS_HUD ? t.Av({0, 0, 1, 2}) : h < MORK_HUD ? t.Av({0, 1, 1, 2}) : t.Av({2, 3, 3}); g.fregner[i] = h < LYS_HUD && t.Prosent(20);
	}
	if (h < LYS_HUD && t.Prosent(12)) { g.rod[0] = g.rod[1] = 1; g.haar[0] = 1; g.haar[1] = t.Kast(3); }
	Smak(u, t); return u;
}

Utseende FraFigur(const std::string& figur, const std::string& navn)
{
	// samme utseende som bildet hadde, så ingen i en gammel bygd blir en annen
	const auto& V = familie::Voksne(); for (size_t i = 0; i < V.size(); ++i) if (figur == V[i].figur) { const Fast& f = Faste()[i]; Utseende u; u.g = f.g; u.fast = navn == V[i].navn ? int(i) : -1; u.bred = f.bred; Terning t{Tall(navn)}; Smak(u, t); u.farge = f.farge; u.farge2 = f.farge2; u.bred = f.bred; return u; }
	Utseende u = Fremmed(Tall(navn));
	static const Gener B[] = {G(76, 3, 3, 0, 4, 4, 3), G(22, 1, 1, 0, 0, 0, 0), G(0, 1, 1, 1, 2, 2, 0, 1), G(100, 3, 3, 0, 5, 5, 3), G(48, 2, 2, 0, 4, 4, 0), G(48, 3, 3, 0, 5, 5, 1), G(0, 0, 0, 0, 0, 0, 0), G(22, 2, 2, 1, 2, 2, 2)};
	if (figur.size() == 5 && figur.rfind("barn", 0) == 0 && figur[4] >= '0' && figur[4] <= '7') u.g = B[figur[4] - '0'];
	return u;
}

Utseende NyttBarn(const Utseende& mor, const Utseende& far, uint32_t slump)
{
	Terning t{slump}; Utseende u; const Gener* F[2] = {&mor.g, &far.g};
	for (int i = 0; i < 2; ++i)
	{
		const Gener& f = *F[i]; Gener& g = u.g; const int del = 30 + t.Kast(41);
		g.hud[i] = std::clamp((f.hud[0] * del + f.hud[1] * (100 - del) + 50) / 100 + t.Kast(5) - 2, 0, 100); // mange anlegg styrer huden, så barnet får en blanding av begge sider
		const int p = t.Kast(2); g.haar[i] = f.haar[p]; g.rod[i] = f.rod[t.Kast(2)]; g.oye[i] = f.oye[t.Kast(2)]; g.krus[i] = f.krus[t.Kast(2)]; g.fregner[i] = f.fregner[t.Kast(2)];
	}
	Smak(u, t); u.bred = (mor.bred || far.bred) ? t.Prosent(mor.bred && far.bred ? 75 : 45) : t.Prosent(10); return u;
}

// ------------------------------------------------ klær
struct Arbeid { const char* hatt; int hattfarge; bool hjelm; /* brukes også om vinteren */ const char* over; int farge; const char* sko; int skofarge, hansker; std::vector<std::string> selv; /* over livet, i egne farger */ bool kappe; const char* pynt; };
static const Arbeid* Arbeidstoy(int fag, bool kvinne)
{
	static const Arbeid HOGG{"lue", Rod, false, "seler", Laer, "stovel", Bark, Laer, {}, false, ""}, GRUVE{"hjelm", Gul, true, "overall", Graatre, "stovel", Svart, Laer, {}, false, ""}, FISKE{"sydvest", Gul, true, "overall", Gul, "stovel", Gront, -1, {}, false, ""}, DYRK{"straa", Gronn, false, "forkle", Gronn, "stovel", Laer, -1, {}, false, ""},
		BYGG{"baand", Rod, false, "", 0, "", 0, Laer, {"verktoy"}, false, ""}, BAER{"", 0, false, "", 0, "stovel", Laer, Laer, {"baerer"}, false, ""}, SANK_K{"skaut", Rod, false, "forkle", Lin, "", 0, -1, {}, false, "kurv"}, SANK_M{"filt", Sennep, false, "forkle", Lin, "", 0, -1, {}, false, "kurv"},
		SKOG{"filt", Gronn, false, "vest", Gronn, "stovel", Bark, Laer, {}, false, ""}, UTFORSK{"filt", Laer, false, "", Bark, "stovel", Laer, -1, {}, true, "veske"}, SMI{"briller", 0, false, "forkle", Laer, "stovel", Svart, Laer, {}, false, ""}, KOKK{"kokk", Hvit, false, "forkle", Hvit, "", 0, -1, {}, false, ""},
		JAKT{"pelslue", Bark, true, "", Gronn, "stovel", Bark, Laer, {}, true, ""}, VAKT{"vakt", Svart, true, "", Rod, "stovel", Svart, Svart, {}, true, ""}, GJET{"straa", Bla, false, "", Graatre, "stovel", Laer, -1, {}, true, ""};
	switch (Fag(fag))
	{
	case Fag::Hogg: return &HOGG; case Fag::Gruve: return &GRUVE; case Fag::Fiske: return &FISKE; case Fag::Dyrk: return &DYRK; case Fag::Bygg: return &BYGG; case Fag::Baer: return &BAER; case Fag::Sank: return kvinne ? &SANK_K : &SANK_M;
	case Fag::Skogvokt: return &SKOG; case Fag::Utforsk: return &UTFORSK; case Fag::Smi: return &SMI; case Fag::Kokk: return &KOKK; case Fag::Jakt: return &JAKT; case Fag::Vakt: return &VAKT; case Fag::Gjet: return &GJET; default: return nullptr;
	}
}

Drakt Kle(const Utseende& u, const Kledning& k)
{
	Drakt d; const Fast* f = !k.barn && u.fast >= 0 && size_t(u.fast) < Faste().size() ? &Faste()[size_t(u.fast)] : nullptr; Terning t{u.stil}, haart{u.stil ^ 0x5bd1e995u}, ts{u.stil * 31u + 7u};
	const auto Farge = [&](Plass p, int v) { d.farge[int(p)] = v; }; const auto Paa = [&](const char* n) { if (n && *n) d.liv.push_back({n}); };
	d.kropp = k.barn ? 'c' : k.kvinne ? 'k' : u.bred ? 'b' : 'm'; d.hud = Hud(u.g); d.iris = Iris(u.g); d.leppe = d.hud > MORK_HUD ? 0xb83a4c : 0xc8404e; d.fregner = Fregner(u.g); d.gammel = k.gammel && !k.barn; d.haar = d.gammel ? Haarfarge::Hvit : Haar(u.g);
	const int krus = Krus(u.g); const Frisyre h = f ? f->h : k.barn ? k.kvinne ? Velg(JENTER, krus, haart) : Velg(GUTTER, krus, haart) : k.kvinne ? Velg(KVINNER, krus, haart) : Velg(MENN, krus, haart);
	if (!k.barn && !k.kvinne) d.skjegg = f ? f->skjegg : ts.Prosent(55) ? ts.Av({"stubb", "kort", "kort", "stort", "bart", "fipp", "flettet"}) : "";
	d.tenner = f ? f->tenner : ts.Prosent(45); bool skjort = false; std::string plagg /* eget yttertøy */; const char* hatt = ""; int hattfarge = 0;
	Farge(Plass::Skjerf, u.farge2); Farge(Plass::Pynt, u.farge2);
	if (f)
	{
		Farge(Plass::Topp, f->topp < 0 ? f->farge : f->topp);
		d.erme = f->erme; d.monster = f->m; Farge(Plass::Lag, f->lag); d.bein = f->bein; Farge(Plass::Bunn, f->bunn); Farge(Plass::Sko, f->sko); Farge(Plass::Pynt, f->pynt); d.venstre = f->venstre; d.hoyre = f->hoyre;
		skjort = d.bein == "kort" || d.bein == "lang"; Paa(f->krage); plagg = f->over; if (f->skjot) d.nede.push_back({"tunika"}); if (f->bord) d.nede.push_back({"bord"});
		hatt = f->hatt; hattfarge = f->hattfarge; if (*f->hals) d.hals.push_back(f->hals); Farge(Plass::Skjerf, f->halsfarge); d.pynt = f->pynting;
	}
	else
	{
		// egne klær: yndlingsfargen øverst, og noe som passer til nede
		const int rolig = t.Av({Marine, Bark, Laer, Graatre, Svart, Gront}); Farge(Plass::Topp, t.Prosent(68) ? u.farge : u.farge2); Farge(Plass::Bunn, rolig == d.farge[int(Plass::Topp)] ? Bark : rolig); Farge(Plass::Sko, t.Av({Laer, Bark, Svart, Laer, Rod})); Farge(Plass::Lag, u.farge);
		const bool annen = d.farge[int(Plass::Topp)] == u.farge; if (!annen) Farge(Plass::Pynt, u.farge); const int m = t.Kast(12);
		d.monster = m < 2 ? Monster::Rute : m < 4 ? Monster::Strikk : m < (k.barn ? 8 : 6) ? Monster::Stripe : m < (k.barn ? 9 : 7) ? Monster::Islender : k.kvinne && m < 10 ? Monster::Prikk : Monster::Ingen;
		const char* krage = t.Av({"", "v", "skjorte", "hoyhals"}); if (d.monster == Monster::Islender || d.monster == Monster::Strikk) krage = t.Prosent(50) ? "hoyhals" : ""; Paa(krage); d.erme = d.monster != Monster::Islender && d.monster != Monster::Strikk && t.Prosent(30) ? 'k' : 'l';
		if (k.kvinne && t.Prosent(k.barn ? 50 : 55)) { skjort = true; d.bein = !k.barn && t.Prosent(45) ? "lang" : "kort"; if (t.Prosent(55)) { Farge(Plass::Bunn, d.farge[int(Plass::Topp)]); if (d.monster == Monster::Prikk || d.monster == Monster::Rute) d.monsterBunn = d.monster; } else Farge(Plass::Bunn, annen ? u.farge2 : u.farge); if (t.Prosent(50)) d.nede.push_back({"bord"}); }
		else if (t.Prosent(k.barn ? 35 : 12)) d.bein = "kne";
		const int o = t.Kast(10); if (k.barn) plagg = o < 3 ? "overall" : o < 4 ? "vest" : o < 5 ? "seler" : o < 6 ? "forkle" : ""; else if (k.kvinne) plagg = o < 2 ? "vest" : o < 4 ? "jakke" : o < 5 ? "overall" : o < 6 ? "forkle" : o < 7 && skjort ? "spenner" : ""; else plagg = o < 2 ? "vest" : o < 5 ? "jakke" : o < 6 ? "overall" : o < 7 ? "seler" : "";
		if (plagg == "overall") { if (skjort || d.bein == "kne") plagg = ""; else Farge(Plass::Bunn, d.farge[int(Plass::Topp)] == Bla || d.farge[int(Plass::Topp)] == Marine ? Laer : t.Prosent(60) ? Bla : Laer); }
		if (!plagg.empty()) { Farge(Plass::Lag, plagg == "overall" ? d.farge[int(Plass::Bunn)] : plagg == "seler" ? Laer : plagg == "forkle" ? Lin : annen ? u.farge2 : u.farge); if (d.farge[int(Plass::Lag)] == d.farge[int(Plass::Topp)]) Farge(Plass::Topp, d.farge[int(Plass::Lag)] == Lin ? Bla : Lin); }
		if (plagg.empty() && !k.barn && !skjort && t.Prosent(30)) d.nede.push_back({"tunika"});
		if (!k.barn) { d.venstre = t.Av({"ned", "hofte", "lomme", "ned"}); d.hoyre = t.Av({"ned", "ned", "lomme"}); if (skjort && d.venstre == "lomme") d.venstre = "ned"; if (skjort) d.hoyre = "ned"; }
		if (k.kvinne && t.Prosent(k.barn ? 35 : 18)) d.pynt.push_back(k.barn && t.Prosent(65) ? "sloyfe" : "blomst"); if (k.kvinne && !k.barn && t.Prosent(35)) d.pynt.push_back("orering"); if (t.Prosent(k.gammel ? 45 : 9)) d.pynt.push_back(t.Prosent(50) ? "brille" : "brille_gull");
		if (!k.barn && t.Prosent(22)) d.hals.push_back(k.kvinne && t.Prosent(40) ? "sjal" : "torkle");
	}
	const bool hijab = std::find(d.pynt.begin(), d.pynt.end(), "hijab") != d.pynt.end();

	// arbeidstøyet
	const Arbeid* a = k.barn ? nullptr : Arbeidstoy(k.fag, k.kvinne); Farge(Plass::Ekstra, a ? a->farge : Laer);
	if (a)
	{
		if (*a->hatt && !(hijab && std::string(a->hatt) != "hjelm" && std::string(a->hatt) != "straa")) { hatt = a->hatt; hattfarge = a->hattfarge; }
		if (*a->sko) { d.sko = a->sko; Farge(Plass::Sko, a->skofarge); } d.hansker = a->hansker;
		std::erase_if(d.pynt, [](const std::string& p) { return p == "veske" || p == "kurv" || p == "blomst" || p == "sloyfe"; }); if (*a->pynt) d.pynt.push_back(a->pynt);
	}
	if (k.vinter)
	{
		// varm kåpe i en av personens farger, pels eller skjerf, lue og votter. Det egne tøyet er under
		const int kaape = ts.Prosent(60) ? u.farge : u.farge2; Farge(Plass::Lag, kaape == Hvit || kaape == Lin ? Laer : kaape); Farge(Plass::Skjerf, hijab ? d.farge[int(Plass::Skjerf)] : d.farge[int(Plass::Lag)] == u.farge2 ? u.farge : u.farge2); d.liv = {{"kaape"}}; std::erase_if(d.nede, [](const Plagg& p) { return p.navn == "tunika"; }); d.nede.push_back({"skjot"}); d.erme = 't'; plagg.clear();
		d.hals = {hijab || ts.Prosent(45) ? "pels" : "skjerf"}; if (d.hansker < 0) d.hansker = d.farge[int(Plass::Skjerf)] == d.farge[int(Plass::Lag)] ? Laer : d.farge[int(Plass::Skjerf)]; if (!a) d.sko = "stovel"; if (d.bein == "kne") d.bein = "bukse"; std::erase_if(d.pynt, [](const std::string& p) { return p == "blomst" || p == "sloyfe"; });
		if (!hijab && !(a && a->hjelm)) { hatt = ts.Prosent(k.barn ? 80 : 50) ? "topplue" : ts.Prosent(50) ? "lue" : "pelslue"; hattfarge = std::string(hatt) == "pelslue" ? Laer : d.farge[int(Plass::Skjerf)]; Farge(Plass::Pynt, d.farge[int(Plass::Lag)] == hattfarge ? Hvit : d.farge[int(Plass::Lag)]); }
	}
	if (a)
	{
		// eget yttertøy tas av når jobben har sitt eget
		if (*a->over) { d.liv.push_back({a->over, true}); plagg.clear(); const std::string o = a->over; if (o == "forkle") d.nede.push_back({"forklened", true}); if (o == "overall" && !skjort && !k.vinter) Farge(Plass::Bunn, a->farge); }
		for (const std::string& s : a->selv) d.liv.push_back({s});
		if (a->kappe) { d.kappe = true; d.hals = {"kappekrage"}; }
	}
	if (!plagg.empty()) { d.liv.insert(d.liv.begin() + (d.liv.empty() || d.liv[0].navn == "verktoy" || d.liv[0].navn == "baerer" ? 0 : 1), {plagg}); if (plagg == "forkle") d.nede.push_back({"forklened"}); } // over kragen, under redskapet
	if (f && f->belte && !a && !k.vinter) d.liv.push_back({"belte"});
	Farge(Plass::Arm, d.farge[int(k.vinter || plagg == "jakke" ? Plass::Lag : Plass::Topp)]); if (plagg == "jakke") d.erme = 'l';
	d.hatt = hatt; Farge(Plass::Hatt, hattfarge); const bool dekker = !d.hatt.empty() && d.hatt != "baand" && d.hatt != "briller"; d.bak = hijab ? "" : dekker ? h.bakHatt : h.bak; d.foran = dekker ? h.foranHatt : h.foran;
	return d;
}

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Utseende& u)
{
	for (const auto* l : {&u.g.hud, &u.g.haar, &u.g.rod, &u.g.oye, &u.g.krus, &u.g.fregner}) o << (*l)[0] << ' ' << (*l)[1] << ' ';
	o << u.fast << ' ' << int(u.bred) << ' ' << u.farge << ' ' << u.farge2 << ' ' << u.stil << ' ';
}

bool Les(std::istream& i, Utseende& u)
{
	static constexpr int HOYEST[] = {100, 3, 1, 5, 3, 1}; Utseende n; int j = 0, bred = 0;
	for (auto* l : {&n.g.hud, &n.g.haar, &n.g.rod, &n.g.oye, &n.g.krus, &n.g.fregner}) { for (int& v : *l) { i >> v; if (!i || v < 0 || v > HOYEST[j]) return false; } ++j; }
	i >> n.fast >> bred >> n.farge >> n.farge2 >> n.stil; if (!i || n.fast < -1 || n.fast >= int(familie::Voksne().size()) || bred < 0 || bred > 1 || n.farge < 0 || n.farge >= TOYER || n.farge2 < 0 || n.farge2 >= TOYER) return false;
	n.bred = bred != 0; u = n; return true;
}
}
