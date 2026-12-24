#include "Katalog.h"
#include <algorithm>
#include <functional>
#include <map>
#include <sstream>

namespace gard::katalog
{
uint32_t Tall(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h; }
uint32_t Bland(uint32_t a, uint32_t b) { Terning t{a}; return Terning{t.Neste() ^ b}.Neste(); }
uint32_t Lodd(uint32_t fro, const std::string& navn, int vekt) { Terning t{Bland(fro, Tall(navn))}; uint32_t n = 0; for (int i = 0; i < vekt; ++i) n = std::max(n, t.Neste()); return n; } // det høyeste av flere kast vinner like mye oftere
bool Passer(const Valg& v, unsigned hvem, const std::string& stil) { return (v.hvem & hvem) && (v.stil.empty() || std::find(v.stil.begin(), v.stil.end(), stil) != v.stil.end()); }

static const char* TOY[drakt::TOYER] = {"rod", "korall", "oransje", "sennep", "gul", "gronn", "gront", "bla", "marine", "lilla", "vin", "rosa", "lin", "hvit", "graatre", "bark", "laer", "svart", "messing", "lov"};
static const char* MONSTER[] = {"ingen", "rute", "strikk", "stripe", "prikk", "islender"};
static const char* BIOM[ALLE_BIOMER] = {"Skog", "Eng", "Fjell", "Myr", "Lauvskog", "Kyst", "Tundra", "Blomst", "Kloft", "Aske", "Kjempe", "Orken", "Regnskog", "Kilder", "Salt"};
static const char* FAGENE[person::FAG] = {"Ingen", "Hogg", "Gruve", "Fiske", "Dyrk", "Bygg", "Baer", "Sank", "Skogvokt", "Utforsk", "Smi", "Kokk", "Jakt", "Vakt", "Gjet"};
static const char* AKSE[person::AKSER] = {"Flid", "Mot", "Selskap", "Ute", "Laere", "Kropp"};

static std::vector<std::string> Del(const std::string& s, char c) { std::vector<std::string> ut(1); for (char x : s) if (x == c) ut.emplace_back(); else ut.back() += x; return ut; }

// Én linje. Hvert felt strykes når det er brukt, så et felt som er feilskrevet, blir funnet
struct Linje
{
	std::map<std::string, std::string> f; std::string& feil;
	std::string Ord(const char* n, const std::string& ellers = "") { const auto i = f.find(n); if (i == f.end()) return ellers; std::string s = i->second; f.erase(i); return s; }
	std::vector<std::string> Liste(const char* n) { const std::string s = Ord(n); return s.empty() ? std::vector<std::string>() : Del(s, ','); }
	int Heltall(const std::string& s, int fra, int til) { int v = 0; bool ok = !s.empty() && s.size() < 7; for (char c : s) { ok = ok && c >= '0' && c <= '9'; if (ok) v = v * 10 + c - '0'; } if (!ok || v < fra || v > til) { feil = "ugyldig tall «" + s + "»"; return fra; } return v; }
	int Antall(const char* n, int ellers, int fra, int til) { return f.count(n) ? Heltall(Ord(n), fra, til) : ellers; }
	bool Ja(const char* n) { return Antall(n, 0, 0, 1) != 0; }
	std::vector<int> Tallene(const char* n, int til) { std::vector<int> ut; for (const std::string& s : Liste(n)) ut.push_back(Heltall(s, 0, til)); return ut; }
	template <size_t N> int Blant(const std::string& s, const char* const (&l)[N]) { for (size_t i = 0; i < N; ++i) if (s == l[i]) return int(i); feil = "ukjent navn «" + s + "»"; return 0; }
	int Farge(const char* n, int ellers) { if (!f.count(n)) return ellers; const std::string s = Ord(n); return s == "merke" ? MERKE : Blant(s, TOY); }
	std::vector<int> Farger(const char* n) { std::vector<int> ut; for (const std::string& s : Liste(n)) ut.push_back(Blant(s, TOY)); return ut; }
	std::vector<Biom> Biomer() { std::vector<Biom> ut; for (const std::string& s : Liste("biom")) ut.push_back(Biom(Blant(s, BIOM))); return ut; }
	std::vector<Trekk> Trekkene() { std::vector<Trekk> ut; for (const std::string& s : Liste("trekk")) { if (s.size() < 2 || (s.back() != '+' && s.back() != '-')) { feil = "trekk må slutte på + eller -"; break; } ut.push_back({person::Akse(Blant(s.substr(0, s.size() - 1), AKSE)), s.back() == '+' ? 1 : -1}); } return ut; }
	unsigned Hvem() { unsigned ut = 0; for (const std::string& s : Liste("hvem")) if (s == "k") ut |= Kvinne; else if (s == "m") ut |= Mann; else if (s == "j") ut |= Jente; else if (s == "g") ut |= Gutt; else feil = "hvem er k, m, j eller g"; return ut ? ut : unsigned(Alle); }
	Haar Haaret() { const auto h = Del(Ord("haar", "///"), '/'); if (h.size() != 4) { feil = "haar trenger fire navn"; return {}; } return {h[0], h[1], h[2], h[3]}; }
	void Felles(Valg& v, const std::string& navn) { v.navn = navn; v.vekt = Antall("vekt", 2, 1, 9); v.blikk = Antall("blikk", 0, 0, BLIKK); v.hvem = Hvem(); v.stil = Liste("stil"); }
	char Bokstav(const char* n, char ellers) { const std::string s = Ord(n, std::string(1, ellers)); if (s.size() != 1) { feil = std::string(n) + " er én bokstav"; return ellers; } return s[0]; }
};

static Fast LesFast(Linje& l, const std::string& navn)
{
	Fast f; f.figur = navn; const auto g = l.Tallene("gener", 100); if (g.size() != 12) l.feil = "gener trenger tolv tall"; else std::copy(g.begin(), g.end(), f.gener);
	f.kropp = l.Antall("kropp", 45, 0, 100); const auto y = l.Farger("farger"); if (y.size() == 2) { f.farge = y[0]; f.farge2 = y[1]; } f.haar = l.Haaret(); f.skjegg = l.Ord("skjegg"); f.tenner = l.Ja("tenner"); f.krage = l.Ord("krage"); f.erme = l.Bokstav("erme", 'l'); f.monster = Monster(l.Blant(l.Ord("monster", "ingen"), MONSTER));
	f.over = l.Ord("over"); f.lag = l.Farge("lag", 0); f.bein = l.Ord("bein", "bukse"); f.bunn = l.Farge("bunn", 0); f.sko = l.Farge("sko", 0); f.pyntfarge = l.Farge("pyntfarge", 0); f.bord = l.Ja("bord"); f.belte = l.Ja("belte"); f.tunika = l.Ja("tunika");
	const auto a = l.Liste("armer"); if (a.size() == 2) { f.venstre = a[0]; f.hoyre = a[1]; } f.hatt = l.Ord("hatt"); f.hattfarge = l.Farge("hattfarge", 0); f.hals = l.Ord("hals"); f.halsfarge = l.Farge("halsfarge", 0); f.pynt = l.Liste("pynt"); f.topp = l.Farge("topp", UTEN); return f;
}

static Yrke LesYrke(Linje& l, const std::string& navn, unsigned hvem)
{
	Yrke v; const bool alle = !l.f.count("hvem"); l.Felles(v, navn); if (alle) v.hvem = hvem;
	v.hatt = l.Ord("hatt"); v.over = l.Ord("over"); v.sko = l.Ord("sko"); v.selv = l.Ord("selv"); v.pynt = l.Ord("pynt"); v.hals = l.Ord("hals"); v.rygg = l.Ord("rygg"); v.lag = l.Liste("lag"); v.hattfarge = l.Farge("hattfarge", 0); v.farge = l.Farge("farge", 0); v.skofarge = l.Farge("skofarge", 0); v.halsfarge = l.Farge("halsfarge", UTEN); v.hansker = l.Farge("hansker", UTEN); v.topp = l.Farge("topp", UTEN); v.bunn = l.Farge("bunn", UTEN); v.fastHatt = l.Ja("fast"); v.kappe = l.Ja("kappe"); return v;
}

bool Katalog::Les(const std::string& tekst)
{
	*this = Katalog(); std::string galt; int nr = 0;
	const std::map<std::string, std::function<void(Linje&, const std::string&)>> slag = {
		{"stil", [&](Linje& l, const std::string& n) { Stil v; v.navn = n; v.biom = l.Biomer(); v.trekk = l.Trekkene(); v.bare = l.Ja("bare"); stiler.push_back(v); }},
		{"farge", [&](Linje& l, const std::string& n) { Fargevalg v; v.farge = l.Blant(n, TOY); v.til = l.Farger("til"); v.bunn = l.Farger("bunn"); v.ikke = l.Farger("ikke"); if (v.til.empty() || v.bunn.empty()) galt = "til og bunn mangler"; farger.push_back(v); }},
		{"opphav", [&](Linje& l, const std::string& n) { Opphav o; o.navn = n; o.hud = l.Tallene("hud", 100); o.haar = l.Tallene("haar", 3); o.oye = l.Tallene("oye", 5); o.krus = l.Tallene("krus", 3); o.fregner = l.Antall("fregner", 0, 0, 100); o.rod = l.Antall("rod", 0, 0, 100); if (o.hud.empty() || o.haar.empty() || o.oye.empty() || o.krus.empty()) galt = "hud, haar, oye eller krus mangler"; opphav.push_back(o); }},
		{"ansikt", [&](Linje& l, const std::string& n) {
			static const char* DELER[] = {"form", "oye", "bryn", "nese", "munn"};
			auto& v = ansikt[l.Blant(n, DELER)]; v = l.Tallene("vekter", 9);
			if (v.size() > 1000) l.feil = "ansikt kan ha høyst 1000 vekter"; // Utseende.cpp lagrer indeks 0 til 999 (DELER_MAKS)
		}},
		{"kropp", [&](Linje& l, const std::string& n) { const int til = l.Antall("til", 100, 0, 100); kropper.push_back({n, til, l.Bokstav("k", 'k'), l.Bokstav("m", 'm')}); }},
		{"frisyre", [&](Linje& l, const std::string& n) { Frisyre v; l.Felles(v, n); v.haar = l.Haaret(); const auto k = Del(l.Ord("krus", "0-3"), '-'); if (k.size() == 2) { v.fra = l.Heltall(k[0], 0, 3); v.til = l.Heltall(k[1], 0, 3); } else galt = "krus skrives fra-til"; v.gammel = l.Ja("gammel"); frisyrer.push_back(v); }},
		{"skjegg", [&](Linje& l, const std::string& n) { Valg v; l.Felles(v, n); skjegg.push_back(v); }},
		{"topp", [&](Linje& l, const std::string& n) { Topp v; l.Felles(v, n); if (auto k = l.Liste("krage"); !k.empty()) { for (auto& s : k) if (s == "ingen") s.clear(); v.krage = k; } if (const auto m = l.Liste("monster"); !m.empty()) { v.monster.clear(); for (const auto& s : m) v.monster.push_back(Monster(l.Blant(s, MONSTER))); } if (const auto e = l.Liste("erme"); !e.empty()) { v.erme.clear(); for (const auto& s : e) v.erme.push_back(s.empty() ? 'l' : s[0]); } topper.push_back(v); }},
		{"under", [&](Linje& l, const std::string& n) { Under v; l.Felles(v, n); v.bein = l.Ord("bein", "bukse"); v.kjole = l.Ja("kjole"); v.tunika = l.Ja("tunika"); v.bord = l.Antall("bord", 0, 0, 100); under.push_back(v); }},
		{"over", [&](Linje& l, const std::string& n) { Over v; l.Felles(v, n); v.lag = l.Ord("lag", n == "uten" ? "" : n); v.farge = l.Farger("farge"); const std::string til = l.Ord("til"); v.bukse = til == "bukse"; v.skjort = til == "skjort"; v.hel = l.Ja("hel"); over.push_back(v); }},
		{"sko", [&](Linje& l, const std::string& n) { Sko v; l.Felles(v, n); v.farge = l.Farge("farge", 0); sko.push_back(v); }},
		{"ting", [&](Linje& l, const std::string& n) { Ting v; l.Felles(v, n); v.lag = l.Ord("lag", n); v.plass = l.Ord("plass"); v.gruppe = l.Ord("gruppe", n); v.farge = l.Farger("farge"); v.sjanse = l.Antall("sjanse", 0, 0, 100); v.gammel = l.Antall("gammel", v.sjanse, 0, 100); v.skjort = l.Ja("skjort"); if (v.plass != "pynt" && v.plass != "hals" && v.plass != "hatt" && v.plass != "liv") galt = "plass er pynt, hals, hatt eller liv"; ting.push_back(v); }},
		{"yrke", [&](Linje& l, const std::string& n) { yrker.push_back(LesYrke(l, n, Kvinne | Mann)); yrker.back().fag = Fag(l.Blant(n, FAGENE)); }},
		{"rolle", [&](Linje& l, const std::string& n) { roller.push_back(LesYrke(l, n, Kvinne | Mann)); }},
		{"navn", [&](Linje& l, const std::string& n) { navn.push_back({n, l.Liste("kvinner"), l.Liste("menn")}); if (navn.back().kvinner.empty() || navn.back().menn.empty()) galt = "kvinner eller menn mangler"; }},
		{"fast", [&](Linje& l, const std::string& n) { faste.push_back(LesFast(l, n)); }},
		{"barnefigur", [&](Linje& l, const std::string& n) { barn.push_back(LesFast(l, n)); }},
	};
	std::istringstream i(tekst); std::string s;
	while (galt.empty() && std::getline(i, s))
	{
		++nr; if (!s.empty() && s.back() == '\r') s.pop_back(); if (s.empty() || s[0] == '#') continue;
		std::string hale; if (const size_t k = s.find(" : "); k != std::string::npos) { hale = s.substr(k + 3); s.resize(k); }
		std::istringstream o(s); std::string hva, n, felt; o >> hva >> n; Linje l{{}, galt};
		while (o >> felt) { const size_t k = felt.find('='); if (k == std::string::npos || !l.f.emplace(felt.substr(0, k), felt.substr(k + 1)).second) { galt = "forstår ikke «" + felt + "»"; break; } }
		if (!galt.empty()) break; if (n.empty()) { galt = "navnet mangler"; break; }
		if (hva == "tekst") { Tekst t; t.slag = n; t.tekst = hale; t.biom = l.Biomer(); for (const std::string& f : l.Liste("fag")) t.fag.push_back(Fag(l.Blant(f, FAGENE))); t.trekk = l.Trekkene(); if (hale.empty()) galt = "teksten mangler"; tekster.push_back(t); }
		else if (const auto f = slag.find(hva); f != slag.end()) f->second(l, n); else galt = "ukjent slag «" + hva + "»";
		if (galt.empty() && !l.f.empty()) galt = "ukjent felt «" + l.f.begin()->first + "»";
	}
	// alle må kunne bli kledd, uansett stil
	if (galt.empty()) nr = 0;
	const auto Stiler = [&](const auto& l) { for (const auto& v : l) for (const std::string& x : v.stil) if (galt.empty() && !FinnStil(x)) galt = v.navn + ": ukjent stil «" + x + "»"; };
	Stiler(frisyrer); Stiler(skjegg); Stiler(topper); Stiler(under); Stiler(over); Stiler(sko); Stiler(ting); Stiler(yrker); Stiler(roller);
	if (galt.empty() && (stiler.empty() || stiler[0].bare || farger.empty() || opphav.empty() || kropper.empty() || kropper.back().til != 100 || navn.empty())) galt = "stil, farge, opphav, kropp eller navn mangler";
	for (const auto& a : ansikt) if (galt.empty() && a.empty()) galt = "ansikt mangler";
	for (const Stil& t : stiler) for (unsigned h : {Kvinne, Mann, Jente, Gutt})
	{
		const auto Finnes = [&](const auto& l, const char* hva) { if (galt.empty() && !Loddtrekk(l, 1, h, t.navn, [](const auto&) { return true; })) galt = std::string(hva) + " mangler til stilen " + t.navn; };
		Finnes(topper, "topp"); Finnes(under, "under"); Finnes(over, "over"); Finnes(sko, "sko"); if (h == Mann) Finnes(skjegg, "skjegg");
		for (int k = 0; k < 4; ++k) if (galt.empty() && !Loddtrekk(frisyrer, 1, h, t.navn, [&](const Frisyre& f) { return !f.gammel && k >= f.fra && k <= f.til; })) galt = "frisyre mangler til stilen " + t.navn;
	}
	if (galt.empty()) return true;
	const std::string melding = nr ? "folk.txt linje " + std::to_string(nr) + ": " + galt : "folk.txt: " + galt; *this = Katalog(); feil = melding; return false;
}

const Fast* Katalog::FinnFast(const std::string& figur) const { for (const Fast& f : faste) if (f.figur == figur) return &f; return nullptr; }
const Fast* Katalog::FinnBarn(const std::string& figur) const { for (const Fast& f : barn) if (f.figur == figur) return &f; return nullptr; }
const Stil* Katalog::FinnStil(const std::string& hva) const { for (const Stil& s : stiler) if (s.navn == hva) return &s; return nullptr; }
const Yrke* Katalog::FinnYrke(Fag f, bool kvinne) const { for (const Yrke& y : yrker) if (y.fag == f && (y.hvem & (kvinne ? Kvinne : Mann))) return &y; return nullptr; }
const Yrke* Katalog::FinnRolle(const std::string& hva, unsigned hvem, uint32_t fro) const
{
	const Yrke* best = nullptr; uint32_t hoyest = 0, nr = 0; // linjene heter det samme, så loddet følger nummeret
	for (const Yrke& y : roller) if (y.navn == hva) { ++nr; if (const uint32_t n = Lodd(fro, hva + std::to_string(nr), y.vekt); (y.hvem & hvem) && (!best || n > hoyest)) { best = &y; hoyest = n; } }
	return best;
}
bool Katalog::Skjaerer(int a, int b) const { for (const Fargevalg& f : farger) if (f.farge == a || f.farge == b) if (std::find(f.ikke.begin(), f.ikke.end(), f.farge == a ? b : a) != f.ikke.end()) return true; return false; }
const Fargevalg& Katalog::Farge(int farge) const { for (const Fargevalg& f : farger) if (f.farge == farge) return f; return farger[0]; }
}
