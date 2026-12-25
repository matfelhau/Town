#include "Utseende.h"
#include "Familie.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::utseende
{
using namespace drakt;
using namespace katalog;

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

// ------------------------------------------------ hvem noen er
int Del(const Utseende& u, Ansikt a, const Katalog& k) { const auto& v = k.ansikt[int(a)]; return v.empty() ? 0 : u.g.ansikt[int(a)][0] % int(v.size()); }
int Kropp(const Gener& g) { return (g.kropp[0] + g.kropp[1] + 1) / 2; }

static int Vektet(const std::vector<int>& vekter, Terning& t) { int sum = 0; for (int v : vekter) sum += v; if (sum <= 0) return 0; int n = t.Kast(sum), i = 0; while (n >= vekter[size_t(i)]) n -= vekter[size_t(i++)]; return i; }
static void Smak(const Katalog& k, Utseende& u, Terning& t) { const Fargevalg& f = t.Av(k.farger); u.farge = f.farge; u.farge2 = t.Av(f.til); u.fro = t.Neste(); }

Utseende Fremmed(const Katalog& k, uint32_t slump, const Opphav* o)
{
	Terning t{slump}; Utseende u; Gener& g = u.g; const Opphav& v = o ? *o : t.Av(k.opphav); const int hud = t.Av(v.hud); const bool rod = t.Prosent(v.rod);
	for (int i = 0; i < 2; ++i)
	{
		g.hud[i] = std::clamp(hud + t.Kast(7) - 3, 0, 100); g.haar[i] = t.Av(v.haar); g.oye[i] = t.Av(v.oye); g.krus[i] = t.Av(v.krus); g.fregner[i] = t.Prosent(v.fregner); g.foflekk[i] = t.Prosent(20); g.smilehull[i] = t.Prosent(35);
		for (int a = 0; a < ANSIKT; ++a) g.ansikt[a][i] = Vektet(k.ansikt[a], t);
		g.kropp[i] = t.Kast(101);
	}
	if (rod) { g.rod[0] = g.rod[1] = 1; g.haar[0] = 1; g.haar[1] = t.Kast(3); }
	Smak(k, u, t); return u;
}

constexpr int LITEN_TIL = 4, STOR_FRA = 8, GRAA_FRA = 44, GRAA_TRINN = 9, RYNKER_FRA = 54; constexpr uint32_t GRAA_ULIKT = 16; // dager
constexpr uint32_t UTKAST = 150; // så mange utgaver prøves for hver i en gammel bygd. Det skjer bare første gang den åpnes
static Gener FraTall(const Fast& f, Gener g) { const int* n = f.gener; for (auto* l : {&g.hud, &g.haar, &g.rod, &g.oye, &g.krus, &g.fregner}) for (int& v : *l) v = *n++; return g; }

Utseende FraFigur(const Katalog& k, const std::string& figur, const std::string& navn)
{
	// samme hud, hår, øyne og klær som bildet hadde, så ingen i en gammel bygd blir en annen
	Utseende u = Fremmed(k, Tall(navn));
	if (const Fast* f = k.FinnFast(figur)) { const familie::Voksen* v = familie::FinnVoksen(navn); u.g = FraTall(*f, u.g); u.g.kropp[0] = u.g.kropp[1] = f->kropp; u.farge = f->farge; u.farge2 = f->farge2; if (v && figur == v->figur) u.fast = figur; }
	else if (const Fast* b = k.FinnBarn(figur)) { u.g = FraTall(*b, u.g); u.farge = b->farge; u.farge2 = b->farge2; }
	return u;
}

Utseende NyttBarn(const Katalog& k, const Utseende& mor, const Utseende& far, uint32_t slump)
{
	Terning t{slump}; Utseende u; const Gener* F[2] = {&mor.g, &far.g}; Gener& g = u.g;
	for (int i = 0; i < 2; ++i)
	{
		const Gener& f = *F[i]; const auto Blanding = [&](const int (&l)[2], int avvik) { const int del = 30 + t.Kast(41); return std::clamp((l[0] * del + l[1] * (100 - del) + 50) / 100 + t.Kast(2 * avvik + 1) - avvik, 0, 100); };
		g.hud[i] = Blanding(f.hud, 2); g.kropp[i] = Blanding(f.kropp, 12); // mange anlegg styrer huden og kroppen, så barnet får en blanding av begge sider
		for (auto l : {&Gener::haar, &Gener::rod, &Gener::oye, &Gener::krus, &Gener::fregner, &Gener::foflekk, &Gener::smilehull}) (g.*l)[i] = (f.*l)[t.Kast(2)];
	}
	// en hel nese fra den ene siden, ikke litt av hver. Den andre følger med videre, så besteforeldrenes nese kan komme tilbake
	for (int a = 0; a < ANSIKT; ++a) { const int forst = t.Kast(2); for (int i = 0; i < 2; ++i) g.ansikt[a][i == forst ? 0 : 1] = F[i]->ansikt[a][t.Kast(100) < 65 ? 0 : 1]; }
	Smak(k, u, t); return u;
}

// ------------------------------------------------ klær
static const Stil& Stilen(const Katalog& k, const Utseende& u) { const Stil* s = k.FinnStil(u.stil); return s ? *s : [&]() -> const Stil& { std::vector<const Stil*> l; for (const Stil& v : k.stiler) if (!v.bare) l.push_back(&v); return *l[Terning{Bland(u.fro, 1)}.Neste() % l.size()]; }(); }
static bool Dekker(const std::string& hatt) { for (const char* n : {"", "baand", "briller", "blomsterkrans", "bladkrans", "pannering"}) if (hatt == n) return false; return true; } // resten av hattene skjuler håret på toppen
static bool Bred(const std::string& hatt) { for (const char* n : {"straa", "filt", "sivhatt", "kronehatt", "sydvest", "papirhatt"}) if (hatt == n) return true; return false; } // hestehalen må sitte under bremmen
static bool OverHijab(const std::string& hatt) { for (const char* n : {"hjelm", "straa", "sivhatt", "nesehjelm", "vingehjelm", "laerlue", "pannering"}) if (hatt == n) return true; return false; }

// Barn vokser i tre trinn, og er så nesten voksne, se Kle. Voksne får de første grå hårene til ulik tid, og er hvite når de er gamle
static void Alder(Drakt& d, const Utseende& u, const Kledning& q)
{
	if (q.alder < 0) return; if (q.barn) { d.vekst = q.alder < LITEN_TIL ? 0 : q.alder < STOR_FRA ? 1 : 2; return; }
	const int fra = GRAA_FRA + int(Bland(u.fro, 0x47u) % GRAA_ULIKT); d.graa = q.alder < fra ? 0 : q.alder < fra + GRAA_TRINN ? 35 : 75; d.rynker = q.alder >= RYNKER_FRA;
}

Drakt Kle(const Katalog& k, const Utseende& u, const Kledning& q)
{
	if (q.barn && q.alder >= familie::NESTEN_VOKSEN) // nesten voksen: klærne og frisyren hen får som voksen, men kortere, slank og uten skjegg
	{
		Kledning v = q; v.barn = false; Drakt d = Kle(k, u, v); d.vekst = 0; d.kropp = q.kvinne ? 'l' : 't'; d.skjegg.clear(); return d;
	}
	Drakt d; const Fast* f = q.barn ? nullptr : k.FinnFast(u.fast); const std::string& stil = Stilen(k, u).navn; const unsigned hvem = q.barn ? q.kvinne ? Jente : Gutt : q.kvinne ? Kvinne : Mann;
	// hvert valg har sitt eget frø, så klærne ellers er de samme når én ting endres
	const auto Fro = [&](const char* hva) { return Bland(u.fro, Tall(hva)); }; const auto Kast = [&](const char* hva) { return Terning{Fro(hva)}; }; const auto Alt = [](const auto&) { return true; };
	const auto Farge = [&](Plass p, int v) { d.farge[int(p)] = v; }; const auto Paa = [&](const std::string& n) { if (!n.empty()) d.liv.push_back({n}); };
	for (const katalog::Kropp& s : k.kropper) if (Kropp(u.g) <= s.til) { d.kropp = q.barn ? 'c' : q.kvinne ? s.kvinne : s.mann; break; }
	d.hud = Hud(u.g); d.iris = Iris(u.g); d.leppe = d.hud > MORK_HUD ? 0xb83a4c : 0xc8404e; d.fregner = Fregner(u.g); d.foflekk = u.g.foflekk[0] && u.g.foflekk[1]; d.smilehull = u.g.smilehull[0] && u.g.smilehull[1]; d.gammel = !q.barn && (q.gammel || q.alder >= familie::ALDER_GAMMEL); Alder(d, u, q); d.haar = d.gammel ? Haarfarge::Hvit : utseende::Haar(u.g);
	d.ansikt = Del(u, Ansikt::Form, k); d.oye = Del(u, Ansikt::Oye, k); d.bryn = Del(u, Ansikt::Bryn, k); d.nese = Del(u, Ansikt::Nese, k); d.munn = Del(u, Ansikt::Munn, k);
	const int krus = Krus(u.g); const katalog::Haar h = f ? f->haar : Loddtrekk(k.frisyrer, Fro("frisyre"), hvem, stil, [&](const Frisyre& v) { return (!v.gammel || d.gammel) && krus >= v.fra && krus <= v.til; })->haar;
	int blikk = 0; const auto Rom = [&](const Valg& v) { return blikk + v.blikk <= BLIKK; }; // så mye oppmerksomhet er det igjen å gi bort
	if (hvem == Mann) { if (f) d.skjegg = f->skjegg; else { const Valg& v = *Loddtrekk(k.skjegg, Fro("skjegg"), hvem, stil, Alt); d.skjegg = v.navn == "uten" ? "" : v.navn; blikk += v.blikk; } }
	d.tenner = f ? f->tenner : Kast("tenner").Prosent(45); bool skjort = false; std::string plagg /* eget yttertøy */, hatt; int hattfarge = 0;
	Farge(Plass::Skjerf, u.farge2); Farge(Plass::Pynt, u.farge2);
	if (f)
	{
		Farge(Plass::Topp, f->topp < 0 ? f->farge : f->topp);
		d.erme = f->erme; d.monster = f->monster; Farge(Plass::Lag, f->lag); d.bein = f->bein; Farge(Plass::Bunn, f->bunn); Farge(Plass::Sko, f->sko); Farge(Plass::Pynt, f->pyntfarge); d.venstre = f->venstre; d.hoyre = f->hoyre;
		skjort = d.bein == "kort" || d.bein == "lang"; Paa(f->krage); plagg = f->over; if (f->tunika) d.nede.push_back({"tunika"}); if (f->bord) d.nede.push_back({"bord"});
		hatt = f->hatt; hattfarge = f->hattfarge; if (!f->hals.empty()) d.hals.push_back(f->hals); Farge(Plass::Skjerf, f->halsfarge); d.pynt = f->pynt; if (f->belte && !q.fag && !q.vinter) d.liv.push_back({"belte"});
	}
	else
	{
		// egne klær: overdelen i en av yndlingsfargene, og resten i det som kler den
		const auto Brun = [](int c) { return c == Laer || c == Bark; }; const bool forst = Kast("farge").Prosent(68) || (Brun(u.farge2) && d.hud >= 60); // brunt tøy synes ikke på brun hud
		const auto Kler = [&](int c, int a, int b) { return c != a && c != b && !k.Skjaerer(c, a) && !k.Skjaerer(c, b); }; const int farge = forst ? u.farge : u.farge2, annen = forst ? u.farge2 : u.farge; const Fargevalg& kler = k.Farge(u.farge);
		const Topp& topp = *Loddtrekk(k.topper, Fro("topp"), hvem, stil, Rom); blikk += topp.blikk; Terning t = Kast("snitt"); d.monster = t.Av(topp.monster); d.erme = t.Av(topp.erme); Paa(t.Av(topp.krage)); Farge(Plass::Topp, farge); Farge(Plass::Pynt, annen);
		const Under& under = *Loddtrekk(k.under, Fro("under"), hvem, stil, Rom); blikk += under.blikk; d.bein = under.bein; skjort = under.Skjort(); Terning b = Kast("stoff");
		std::vector<int> bunn; for (int v : kler.bunn) if (v != farge && !(Brun(v) && Brun(farge))) bunn.push_back(v); // aldri samme farge oppe og nede, uten at det er en kjole
		if (under.kjole) { Farge(Plass::Bunn, farge); if (d.monster == Monster::Prikk || d.monster == Monster::Rute) d.monsterBunn = d.monster; } else Farge(Plass::Bunn, skjort && d.monster == Monster::Ingen && b.Prosent(60) ? annen : bunn.empty() ? int(Marine) : b.Av(bunn));
		if (under.tunika) d.nede.push_back({"tunika"}); if (skjort && b.Prosent(under.bord)) d.nede.push_back({"bord"});
		const Over& over = *Loddtrekk(k.over, Fro("over"), hvem, stil, [&](const Over& v) { return Rom(v) && !(v.bukse && (skjort || d.bein == "kne")) && !(v.skjort && !skjort); }); blikk += over.blikk; plagg = over.lag;
		if (!plagg.empty())
		{
			std::vector<int> valg; for (int v : over.farge) if (Kler(v, farge, over.hel || !skjort ? farge : d.farge[int(Plass::Bunn)])) valg.push_back(v); int c = valg.empty() ? over.farge.empty() || k.Skjaerer(annen, farge) ? annen : int(Lin) : b.Av(valg);
			if (c == d.farge[int(Plass::Bunn)] && !over.hel && !skjort) c = annen; // jakka og buksa er ikke av samme stoff
			Farge(Plass::Lag, c); if (over.hel) Farge(Plass::Bunn, c); if (under.tunika) d.nede.clear();
		}
		const Sko& sko = *Loddtrekk(k.sko, Fro("sko"), hvem, stil, Rom); blikk += sko.blikk; Farge(Plass::Sko, sko.farge);
		if (!q.barn) { Terning a = Kast("armer"); d.venstre = a.Av(std::vector<std::string>{"ned", "hofte", "lomme", "ned"}); d.hoyre = a.Av(std::vector<std::string>{"ned", "ned", "lomme"}); if (skjort && d.venstre == "lomme") d.venstre = "ned"; if (skjort) d.hoyre = "ned"; }
		// småting, høyst én av hver slags. De trekkes i tilfeldig rekkefølge, så det ikke alltid er de første som får plass
		std::vector<std::pair<uint32_t, const Ting*>> ting; for (const Ting& v : k.ting) if (Passer(v, hvem, stil) && !(d.kropp == 'c' && d.vekst == 2 && v.gruppe == "leke") && Terning{Fro(v.navn.c_str())}.Prosent(d.gammel ? v.gammel : v.sjanse)) ting.push_back({Lodd(Fro("ting"), v.navn, 1), &v});
		std::sort(ting.begin(), ting.end(), [](const auto& x, const auto& y) { return x.first > y.first; }); std::vector<std::string> grupper;
		for (const auto& [n, v] : ting)
		{
			const bool krage = !d.liv.empty() && d.liv[0].navn == "hoyhals"; if (!Rom(*v) || std::find(grupper.begin(), grupper.end(), v->gruppe) != grupper.end() || (v->plass == "hals" && (krage || LangtSkjegg(d.skjegg))) || (v->plass == "liv" && ((skjort && !v->skjort) || !plagg.empty() || under.tunika))) continue;
			grupper.push_back(v->gruppe); blikk += v->blikk; std::vector<int> valg; for (int x : v->farge) if (Kler(x, farge, plagg.empty() ? farge : d.farge[int(Plass::Lag)])) valg.push_back(x); const int c = v->farge.empty() ? annen : valg.empty() ? int(Lin) : Kast("tingfarge").Av(valg);
			if (v->plass == "hatt") { hatt = v->lag; hattfarge = c; } else if (v->plass == "hals") { d.hals.push_back(v->lag); Farge(Plass::Skjerf, plagg.empty() || d.farge[int(Plass::Lag)] != c ? c : int(Lin)); } else if (v->plass == "liv") { if ((q.barn || !q.fag) && !q.vinter) d.liv.push_back({v->lag}); } else d.pynt.push_back(v->lag);
		}
		if (!hatt.empty()) std::erase_if(d.pynt, [](const std::string& p) { return p == "blomst" || p == "sloyfe"; }); // de sitter der hatten er
	}
	const bool hijab = std::find(d.pynt.begin(), d.pynt.end(), "hijab") != d.pynt.end(); const auto UtenHaarpynt = [&] { std::erase_if(d.pynt, [](const std::string& p) { return p == "blomst" || p == "sloyfe"; }); };

	// arbeidstøyet
	const Yrke* a = q.rolle.empty() ? nullptr : k.FinnRolle(q.rolle, hvem, Fro("rolle")); const bool rolle = a != nullptr; if (!a && !q.barn && q.fag > 0) a = k.FinnYrke(person::Fag(q.fag), q.kvinne);
	const auto Merke = [&](int c, int ellers) { return c == MERKE ? q.merke >= 0 ? q.merke : u.farge : c == UTEN ? ellers : c; }; Farge(Plass::Ekstra, a ? Merke(a->farge, Laer) : Laer);
	if (rolle)
	{
		if (a->topp != UTEN) { Farge(Plass::Topp, Merke(a->topp, 0)); d.monster = d.monsterBunn = Monster::Ingen; plagg.clear(); std::erase_if(d.nede, [](const Plagg& p) { return p.navn == "bord"; }); } if (a->bunn != UTEN) { Farge(Plass::Bunn, Merke(a->bunn, 0)); d.monsterBunn = Monster::Ingen; }
		d.pynt.erase(std::remove_if(d.pynt.begin(), d.pynt.end(), [](const std::string& p) { return p == "dukke" || p == "bamse" || p == "tresverd" || p == "vindmolle"; }), d.pynt.end());
	}
	if (a)
	{
		if (!f) hatt.clear(); // den egne hatten blir hjemme
		if (!a->hatt.empty() && !(hijab && !OverHijab(a->hatt))) { hatt = a->hatt; hattfarge = Merke(a->hattfarge, 0); }
		if (!a->sko.empty()) { d.sko = a->sko; Farge(Plass::Sko, a->skofarge); } d.hansker = a->hansker;
		UtenHaarpynt(); std::erase_if(d.pynt, [](const std::string& p) { return p == "veske" || p == "kurv"; }); if (!a->pynt.empty()) d.pynt.push_back(a->pynt); std::erase_if(d.hals, [](const std::string& p) { return p == "poncho" || p == "reinpels"; }); d.rygg = a->rygg; // det store over skuldrene er i veien
		std::erase_if(d.liv, [&](const Plagg& p) { for (const Ting& v : k.ting) if (v.plass == "liv" && v.lag == p.navn) return true; return false; }); // og det samme er pynt på livet
	}
	if (q.vinter)
	{
		// varm kåpe i en av personens farger, pels eller skjerf, lue og votter. Det egne tøyet er under
		Terning t = Kast("vinter"); const int kaape = t.Prosent(60) ? u.farge : u.farge2; Farge(Plass::Lag, kaape == Hvit || kaape == Lin ? Laer : kaape); Farge(Plass::Skjerf, hijab ? d.farge[int(Plass::Skjerf)] : d.farge[int(Plass::Lag)] == u.farge2 ? u.farge : u.farge2); d.liv = {{"kaape"}}; std::erase_if(d.nede, [](const Plagg& p) { return p.navn == "tunika"; }); d.nede.push_back({"skjot"}); d.erme = 't'; plagg.clear();
		d.hals = {hijab || t.Prosent(45) ? "pels" : "skjerf"}; if (d.hansker < 0) d.hansker = d.farge[int(Plass::Skjerf)] == d.farge[int(Plass::Lag)] ? Laer : d.farge[int(Plass::Skjerf)]; if (!a) d.sko = "stovel"; if (d.bein == "kne") d.bein = "bukse"; UtenHaarpynt();
		if (!hijab && !(a && a->fastHatt)) { hatt = t.Prosent(q.barn ? 80 : 50) ? "topplue" : t.Prosent(50) ? "lue" : "pelslue"; hattfarge = hatt == "pelslue" ? Laer : d.farge[int(Plass::Skjerf)]; Farge(Plass::Pynt, d.farge[int(Plass::Lag)] == hattfarge ? Hvit : d.farge[int(Plass::Lag)]); }
	}
	if (a)
	{
		// eget yttertøy tas av når jobben har sitt eget
		if (!a->over.empty()) { d.liv.push_back({a->over, true}); plagg.clear(); if (a->over == "forkle") d.nede.push_back({"forklened", true}); if (a->over == "overall" && !skjort && !q.vinter) { Farge(Plass::Bunn, a->farge); std::erase_if(d.nede, [](const Plagg& p) { return p.navn == "tunika"; }); } }
		if (!a->lag.empty()) plagg.clear(); for (const std::string& n : a->lag) d.liv.insert(d.liv.end() - (a->over.empty() ? 0 : 1), {n});
		Paa(a->selv); if (!a->hals.empty()) { d.hals = {a->hals}; Farge(Plass::Skjerf, Merke(a->halsfarge, d.farge[int(Plass::Skjerf)])); }
		if (a->kappe) { d.kappe = true; d.hals = {"kappekrage"}; }
	}
	if (!plagg.empty()) { size_t n = 0; while (n < d.liv.size() && (d.liv[n].navn == "v" || d.liv[n].navn == "skjorte" || d.liv[n].navn == "hoyhals")) ++n; d.liv.insert(d.liv.begin() + int(n), {plagg}); if (plagg == "forkle") d.nede.push_back({"forklened"}); } // over kragen, under redskapet
	Farge(Plass::Arm, d.farge[int(q.vinter || plagg == "jakke" ? Plass::Lag : Plass::Topp)]); if (plagg == "jakke") d.erme = 'l';
	d.hatt = hatt; Farge(Plass::Hatt, hattfarge); const bool dekker = Dekker(d.hatt); d.bak = hijab ? "" : dekker ? h.bakHatt : h.bak; d.foran = dekker ? h.foranHatt : h.foran; if (d.hatt == "hette" || d.hatt == "brynjehette") d.bak.clear(); else if (d.bak == "hale" && Bred(d.hatt)) d.bak = "piskehale";
	return d;
}

int Likhet(const Drakt& a, const Drakt& b)
{
	const auto Lik = [](const auto& x, const auto& y, int n) { return x == y ? n : 0; }; const auto Farge = [&](Plass p, int n) { return Lik(a.farge[int(p)], b.farge[int(p)], n); };
	const auto Har = [](const Drakt& d, const char* n) { return std::any_of(d.pynt.begin(), d.pynt.end(), [&](const std::string& p) { return p.starts_with(n); }) || std::any_of(d.liv.begin(), d.liv.end(), [&](const Plagg& p) { return p.navn == n; }); };
	int n = -2 * std::abs(a.hud - b.hud) + Lik(a.haar, b.haar, 40) + Lik(a.iris, b.iris, 8) + Lik(a.bak, b.bak, 20) + Lik(a.foran, b.foran, 20) + Lik(a.skjegg.empty(), b.skjegg.empty(), 15) + Lik(a.skjegg, b.skjegg, 10) + Lik(a.kropp, b.kropp, 10) + Lik(a.fregner, b.fregner, 5);
	n += Farge(Plass::Topp, 25) + Farge(Plass::Bunn, 15) + Lik(a.bein, b.bein, 15) + Lik(a.monster, b.monster, 6) + Lik(a.erme, b.erme, 4) + Lik(a.hatt.empty(), b.hatt.empty(), 8) + Lik(a.hatt, b.hatt, 8) + Lik(a.hals.empty(), b.hals.empty(), 5);
	for (const char* p : {"brille", "hijab", "vest", "jakke", "overall", "seler", "forkle", "spenner"}) n += Lik(Har(a, p), Har(b, p), 6);
	return n;
}

void Gjenkjenn(const Katalog& k, Utseende& u, const std::string& figur, const Kledning& q, const std::function<Utseende(uint32_t)>& utkast)
{
	const Fast *f = k.FinnFast(figur), *b = q.barn ? k.FinnBarn(figur) : nullptr; if (q.barn ? !b : !f) return;
	Utseende gammel = u; gammel.g = FraTall(q.barn ? *b : *f, gammel.g); gammel.farge = (q.barn ? b : f)->farge; if (!q.barn) { gammel.fast = figur; gammel.g.kropp[0] = gammel.g.kropp[1] = f->kropp; }
	const Drakt var = Kle(k, gammel, q); int best = 0; bool fant = false;
	for (uint32_t n = 0; n < UTKAST; ++n)
	{
		Utseende v = utkast(n); v.farge = (q.barn ? b : f)->farge; v.farge2 = (q.barn ? b : f)->farge2; // av barna er det bare hud, hår, øyne og farger vi vet noe om
		const Drakt d = Kle(k, v, q); const int l = q.barn ? -2 * std::abs(d.hud - var.hud) + (d.haar == var.haar ? 40 : 0) + (d.iris == var.iris ? 8 : 0) - 10 * std::abs(Krus(v.g) - Krus(gammel.g)) + (d.farge[int(Plass::Topp)] == gammel.farge ? 25 : 0) : Likhet(d, var);
		if (!fant || l > best) { u = v; best = l; fant = true; }
	}
}

// ------------------------------------------------ lagring. Hver verdi har en øverste grense, så ingenting ugyldig slipper inn
struct Grense { int (Gener::*l)[2]; int til; };
static constexpr Grense GRENSER[] = {{&Gener::hud, 100}, {&Gener::haar, 3}, {&Gener::rod, 1}, {&Gener::oye, 5}, {&Gener::krus, 3}, {&Gener::fregner, 1}, {&Gener::foflekk, 1}, {&Gener::smilehull, 1}, {&Gener::kropp, 100}};
constexpr int DELER_MAKS = 999;

void Skriv(std::ostream& o, const Utseende& u)
{
	for (const Grense& g : GRENSER) o << (u.g.*g.l)[0] << ' ' << (u.g.*g.l)[1] << ' ';
	for (const auto& a : u.g.ansikt) o << a[0] << ' ' << a[1] << ' ';
	o << (u.fast.empty() ? "-" : u.fast) << ' ' << (u.stil.empty() ? "-" : u.stil) << ' ' << u.farge << ' ' << u.farge2 << ' ' << u.fro << ' ';
}

bool Les(std::istream& i, Utseende& u)
{
	Utseende n; const auto Tallet = [&](int& v, int til) { i >> v; return i && v >= 0 && v <= til; };
	for (const Grense& g : GRENSER) for (int& v : n.g.*g.l) if (!Tallet(v, g.til)) return false;
	for (auto& a : n.g.ansikt) for (int& v : a) if (!Tallet(v, DELER_MAKS)) return false;
	i >> n.fast >> n.stil; if (!i || !Tallet(n.farge, TOYER - 1) || !Tallet(n.farge2, TOYER - 1)) return false; i >> n.fro; if (!i) return false;
	if (n.fast == "-") n.fast.clear(); if (n.stil == "-") n.stil.clear(); u = n; return true;
}
}
