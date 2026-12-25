#include "Byskjerm.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

namespace gard::byskjerm
{
constexpr uint32_t MORKT = 0x18213f, FLATE = 0x2b3d68, LYS = 0x3a4f86, STREK = 0x3a4a78, GULL = 0xffc83d, ROD = 0xf4554a, ROSA = 0xff8a7c, GRONN = 0x3fbf7a, BRA = 0x8ff0b4, KREM = 0xfff6dc, SVAK = 0x8f9cc4, HVIT = 0xffffff, ORANSJE = 0xe0833a, REISE = 0x9fd4ff, KRIG = 0xb23a34, KRIG_LYS = 0xd84a40, JA_ = 0x3b8a5a, ALLIERT = 0x6fd8ff; // som i Tegnehjelp.h
constexpr double B = 640, H = 356, TOPP = 82, LISTE = 196, LISTEH = 308, BILDEH = 64; // panelet, listen til venstre, og hvor lavt et bilde av byen kan være
constexpr int VENLIG = 10; // fra så mye tillit er fred ikke noe å spørre om, og knappen gjelder en allianse
static const char* const IKON[GODS] = {"i_3", "i_0", "i_1"};
enum Nr : int { LUKK = 1, FANE_BYER, FANE_NYTT, TILBAKE, KART, HANDEL, GAVE, FRED_, ANGREP, SEND, JA, NEI, SKAAN, SKAAN_IKKE, FOLK_, VAKTER = FOLK_ + 4, VIL = VAKTER + 4, VARE = VIL + GODS, TOMME = 60, ALLIANSE, BUD, ENIG, FAST, FAST_SEND, FAST_SLUTT, FAST_GIR, FAST_FAAR = FAST_GIR + GODS, FAST_ANTALL = FAST_FAAR + GODS, REISE_SVAR = 86, FLERE = 90, TEGNET, KRIG_MAAL, KRIG_DRA = KRIG_MAAL + 2, SKATT_TRINN, SKATT_SLUTT = SKATT_TRINN + 3, SKATT, SIOPP, BY = 200 }; // en teller har fire knapper: -10, -1, +1 og +10
static_assert(SIOPP < BY); // alt fra BY er en by i listen

static std::string Antall(int n, const char* en, const char* flere) { return std::to_string(n) + " " + (n == 1 ? en : flere); }
static std::string Dager(int n) { return Antall(n, "day", "days"); }
static std::string Siden(int n) { return n <= 0 ? "Today" : n == 1 ? "Yesterday" : std::to_string(n) + " days ago"; }

// ------------------------------------------------ nyhetene
uint32_t Tone(Nyhet::Slag s)
{
	switch (s) { case Nyhet::Krever: case Nyhet::Truer: case Nyhet::Angrepet: case Nyhet::Angriper: case Nyhet::Hevner: case Nyhet::Sverger: case Nyhet::Varsler: case Nyhet::Brutt: case Nyhet::Brutt_avtale: return ROSA; case Nyhet::Funnet: case Nyhet::Hort: return GULL; case Nyhet::Spor: case Nyhet::Uteble: case Nyhet::Mangler: return GULL; case Nyhet::Alliert: case Nyhet::Avtalt: case Nyhet::Hjelper: case Nyhet::Fred: case Nyhet::Skatt: return BRA; case Nyhet::Handler: case Nyhet::Besok: case Nyhet::Hjem: return REISE; default: return KREM; }
}
bool Haster(Nyhet::Slag s) { return s == Nyhet::Krever || s == Nyhet::Truer || s == Nyhet::Angriper || s == Nyhet::Angrepet || s == Nyhet::Hevner || s == Nyhet::Varsler; }
bool Vant(const Linje& l) { return l.slag == Nyhet::Angrepet && l.ord.starts_with(SEIER); }
bool Godt(const Linje& l) { return Vant(l) && l.ord.find(DOEDE) == std::string::npos; }
uint32_t Tone(const Linje& l) { return Godt(l) ? BRA : Tone(l.slag); }
bool Haster(const Linje& l) { return Haster(l.slag) && !Godt(l); }
bool Gjelder(const Verden& v, const Linje& l)
{
	const auto paa = [&](auto f) { return std::any_of(v.flokker.begin(), v.flokker.end(), [&](const Flokk& q) { return q.fra == l.by && q.til == VI && !q.hjem && f(q); }); };
	switch (l.slag)
	{
	case Nyhet::Handler: return v.tilbud.by == l.by;
	case Nyhet::Krever: return v.krav.by == l.by && !v.krav.svart;
	case Nyhet::Besok: return paa([](const Flokk& q) { return q.vist; });
	case Nyhet::Paavei: return paa([&](const Flokk& q) { return !q.vist && !q.slaass && (q.aerend != Aerend::Handel || v.tilbud.by != l.by); });
	case Nyhet::Angriper: return std::any_of(v.flokker.begin(), v.flokker.end(), [&](const Flokk& q) { return q.slaass && (q.fra == l.by || q.til == l.by); }); // til slaget er avgjort
	case Nyhet::Truer: case Nyhet::Hevner: return paa([](const Flokk& q) { return q.aerend == Aerend::Angrep; });
	default: return true;
	}
}
void Dagbok::Legg(const Verden& v, const Nyhet& n, int dag) { if (n.slag != Nyhet::Hosdem) Legg({dag, n.dag, n.by, n.slag, Tekst(v, n)}); } // utfallet hos en alliert er det ingen her som vet før noen kommer hjem
void Dagbok::Legg(const Linje& l) { linjer.push_back(l); if (linjer.size() > size_t(HUSKER)) linjer.erase(linjer.begin(), linjer.end() - HUSKER); }
void Dagbok::Skriv(std::ostream& o) const { o << linjer.size() << '\n'; for (const Linje& l : linjer) o << l.dag << ' ' << l.hendte << ' ' << l.by << ' ' << int(l.slag) << ' ' << l.ord << '\n'; }
bool Dagbok::Les(std::istream& i)
{
	int n = 0; i >> n; if (!i || n < 0 || n > HUSKER) return false; std::vector<Linje> ny;
	for (int k = 0; k < n; ++k) { Linje l; int s = 0; i >> l.dag >> l.hendte >> l.by >> s; i.get(); if (!std::getline(i, l.ord) || s < 0 || s >= Nyhet::Antall || l.by < -1) return false; l.slag = Nyhet::Slag(s); ny.push_back(l); }
	linjer = std::move(ny); return true;
}

// ------------------------------------------------ det spilleren vet
Forhold Forholdet(const Verden& v, int by)
{
	const Vet& k = v.vet[size_t(by)]; if (!k.lever) return {"Empty", SVAK}; if (!k.kjenner) return {"They do not know us", SVAK}; if (k.alliert) return {"Allies", ALLIERT};
	return k.tillit >= VENN ? Forhold{"Friends", GRONN} : k.tillit >= VENLIG ? Forhold{"Friendly", BRA} : k.tillit > UVENN ? Forhold{"Careful", GULL} : k.tillit > 2 * UVENN ? Forhold{"Hostile", ORANSJE} : Forhold{"Enemies", ROD};
}
std::vector<int> Kjente(const Verden& v, const Bygda& vi)
{
	std::vector<int> ut; for (int i = 0; i < int(v.byer.size()); ++i) if (v.vet[size_t(i)].dag >= 0) ut.push_back(i);
	const auto langt = [&](int i) { const double x = v.byer[size_t(i)].x - vi.x, y = v.byer[size_t(i)].y - vi.y; return x * x + y * y; }; std::stable_sort(ut.begin(), ut.end(), [&](int a, int b) { return langt(a) < langt(b); }); return ut;
}
std::vector<Listerad> Byliste(const Verden& v, const Bygda& vi, const Valg& q)
{
	static constexpr struct { const char* navn; uint32_t farge; } GRUPPER[] = {{"Waiting for an answer", REISE}, {"Enemies", ROSA}, {"Allies", ALLIERT}, {"Friends", GRONN}, {"Careful", GULL}, {"Do not know us", SVAK}}; constexpr int TOM = 6; std::vector<int> i[TOM + 1];
	for (const int by : Kjente(v, vi)) { const Vet& b = v.vet[size_t(by)]; i[!b.lever ? TOM : v.krav.by == by && !v.krav.svart ? 0 : b.kjenner && b.alliert ? 2 : v.tilbud.by == by ? 0 : !b.kjenner ? 5 : b.tillit <= UVENN ? 1 : b.tillit >= 10 ? 3 : 4].push_back(by); }
	std::vector<Listerad> ut; for (int g = 0; g < TOM; ++g) if (!i[g].empty()) { ut.push_back({Listerad::Tittel, -1, int(i[g].size()), GRUPPER[g].navn, GRUPPER[g].farge}); for (const int by : i[g]) ut.push_back({Listerad::By, by}); }
	if (!i[TOM].empty()) { ut.push_back({Listerad::Tomme, -1, int(i[TOM].size()), "Empty places", SVAK}); if (q.tomme) for (const int by : i[TOM]) ut.push_back({Listerad::By, by}); } return ut;
}
static int Nederst(const std::vector<Listerad>& k) { double h = 0; int i = int(k.size()); while (i > 0 && h + k[size_t(i) - 1].Hoyde() <= LISTEH) h += k[size_t(--i)].Hoyde(); return i; } // den øverste raden når listen er rullet helt ned
static const Flokk* Besoket(const Verden& v) { if (v.tilbud.by < 0) return nullptr; for (const Flokk& f : v.flokker) if (f.fra == v.tilbud.by && f.til == VI && !f.hjem && f.aerend == Aerend::Handel && f.gods[v.tilbud.faar] >= v.tilbud.faarAntall) return &f; return nullptr; }

// ------------------------------------------------ tegningen
struct Tegner
{
	Skjerm s; const Omgivelser& o;
	double Bredde(const std::string& t) const { return o.maal ? o.maal(t) : double(t.size()) * 6; }
	std::string Navn(const Innbygger& q) const { return o.navn ? o.navn(q) : "A stranger"; }
	bool Over(double x, double y, double b, double h) const { return o.musx >= x && o.musy >= y && o.musx < x + b && o.musy < y + h; }
	void Panel(double x, double y, double b, double h, uint32_t f, float a = 1) { s.deler.push_back({Del::Panel, x, y, b, h, f, a, 1, 0, {}, {}}); }
	void Flate(double x, double y, double b, double h, uint32_t f, float a = 1) { s.deler.push_back({Del::Flate, x, y, b, h, f, a, 1, 0, {}, {}}); }
	void Ord(const std::string& t, double x, double y, uint32_t f = HVIT, double just = 0, double str = 1) { s.deler.push_back({Del::Tekst, x, y, 0, 0, f, 1, str, just, t, {}}); }
	void Ikon(const char* n, double x, double y, double str, float a = 1) { s.deler.push_back({Del::Ikon, x, y, 0, 0, HVIT, a, str, 0, n, {}}); }
	void Ansikt(const Innbygger& q, double x, double y, double st, uint32_t f = LYS) { s.deler.push_back({Del::Ansikt, x, y, st, st, f, 1, 1, 0, {}, q}); }
	// deler teksten mellom ord så hver linje er høyst b bred. Gir y under den siste
	double Avsnitt(const std::string& t, double x, double y, double b, uint32_t f, double hopp = 13)
	{
		std::string linje, ord; const auto ny = [&] { if (!linje.empty()) { Ord(linje, x, y, f); y += hopp; linje.clear(); } };
		for (size_t i = 0; i <= t.size(); ++i) if (i == t.size() || t[i] == ' ') { if (ord.empty()) continue; const std::string med = linje.empty() ? ord : linje + " " + ord; if (Bredde(med) > b && !linje.empty()) { ny(); linje = ord; } else linje = med; ord.clear(); } else ord += t[i];
		ny(); return y;
	}
	void Knapp(int nr, const std::string& t, double x, double y, double b, double h, bool kan = true, uint32_t f = FLATE, std::string hvorfor = {}, bool paa = false)
	{
		if (o.folkene && (nr == SEND || nr == JA || nr == NEI || nr == BUD || nr == ENIG || nr == FAST_SEND || nr == FAST_SLUTT)) { kan = false; hvorfor = "Folk decide this now"; }
		const bool over = kan && Over(x, y, b, h); Panel(x, y - (over ? 1 : 0), b, h, paa ? GULL : !kan ? 0x232f52 : over ? (f == FLATE ? LYS : f == KRIG ? KRIG_LYS : f == JA_ ? 0x49a56d : f) : f); Ord(t, x + b / 2, y + h / 2 - 5 - (over ? 1 : 0), paa ? MORKT : kan ? HVIT : 0x6b7a9e, 0.5); s.knapper.push_back({nr, x, y, b, h, kan, hvorfor});
	}
	void Ramme(double x, double y, double b, double h, uint32_t kant = GULL) { s.x = x; s.y = y; s.b = b; s.h = h; Panel(x - 1.5, y - 1.5, b + 3, h + 3, kant, 0.9f); Panel(x, y, b, h, MORKT, 0.97f); }
	void Teller(int nr, double x, double y, int n, int maks, bool ti) // - 12 +, med store steg ytterst når det trengs
	{
		if (ti) Knapp(nr, "-10", x, y, 26, 18, n > 0); Knapp(nr + 1, "-", x + 29, y, 18, 18, n > 0); Ord(std::to_string(n), x + 66, y + 4, n ? HVIT : SVAK, 0.5); Knapp(nr + 2, "+", x + 85, y, 18, 18, n < maks); if (ti) Knapp(nr + 3, "+10", x + 106, y, 26, 18, n < maks);
	}
	// "24 food, 6 stone" som bilder og tall. Gir x etter den siste
	double Varer(const int g[GODS], double x, double y, uint32_t f = HVIT) { for (int i = 0; i < GODS; ++i) if (g[i]) { const std::string t = std::to_string(std::abs(g[i])) + " " + Tekst(Gods(i)); Ikon(IKON[i], x + 8, y + 5, 0.9); Ord(t, x + 20, y, f); x += 32 + Bredde(t); } return x; }
};

static int Sum(const int g[GODS]) { int s = 0; for (int i = 0; i < GODS; ++i) s += g[i]; return s; }
static int Plass(const Valg& q) { return q.folk * BAERER; }
static int MestFolk(const Bygda& vi) { return std::max(0, vi.voksne - 1); } // noen må bli hjemme
static int Anslag(const Valg& q) { long long s = 0; for (int g = 0; g < GODS; ++g) s += 1LL * q.gods[g] * Vanlig(Gods(g)); return int(std::min<long long>(s * 9 / 10 / Vanlig(q.vil), Plass(q))); } // det som er vanlig pris. Byen kan ha mye eller lite
static bool FlokkUt(Ark s) { return s == Ark::Handel || s == Ark::Gave || s == Ark::Fred || s == Ark::Angrep; }

static std::string Hvorfor(const Bygda& vi, const Valg& q) // tomt når flokken kan gå
{
	if (vi.voksne < 2) return "Someone has to stay at home"; if (!q.folk) return "Choose how many should go"; if (q.side == Ark::Angrep) return {};
	if (!Sum(q.gods)) return "Choose what they should bring"; if (Sum(q.gods) > Plass(q)) return "They can't carry that much. Send more people"; if (q.side == Ark::Handel && q.gods[q.vil]) return "Ask for something you aren't sending"; return {};
}

static void Hode(Tegner& t, const Valg& q, const char* tittel)
{
	// til høyre står det hvordan man kommer seg ut
	const bool faner = q.side == Ark::Byer || q.side == Ark::Nytt; if (faner) { t.Panel(t.s.x + t.s.b - 45, t.s.y + 9, 15, 16, KREM); t.Ord("T", t.s.x + t.s.b - 37.5, t.s.y + 12, MORKT, 0.5); } else t.Ord("Esc goes back", t.s.x + t.s.b - 34, t.s.y + 12, SVAK, 1);
	t.Ord(tittel, t.s.x + 14, t.s.y + 12, GULL); t.Knapp(LUKK, "x", t.s.x + t.s.b - 26, t.s.y + 8, 18, 18);
	if (faner) { t.Knapp(FANE_BYER, "Towns", t.s.x + 100, t.s.y + 8, 58, 18, true, FLATE, {}, q.side == Ark::Byer); t.Knapp(FANE_NYTT, "News", t.s.x + 162, t.s.y + 8, 52, 18, true, FLATE, {}, q.side == Ark::Nytt); }
}

static void Listen(Tegner& t, const Verden& v, const Bygda& vi, const Valg& q)
{
	const std::vector<Listerad> k = Byliste(v, vi, q); double y = t.s.y + 36; const double x = t.s.x + 8, br = LISTE - 14, bunn = y + LISTEH; size_t i = size_t(q.rull), foerste = i;
	for (; i < k.size() && y + k[i].Hoyde() <= bunn; y += k[i++].Hoyde())
	{
		const Listerad& r = k[i]; const std::string n = std::to_string(r.antall);
		if (r.slag == Listerad::Tittel) { t.Flate(x + 2, y + 6, 3, 9, r.farge); t.Ord(r.navn, x + 10, y + 5, r.farge); t.Ord(n, x + LISTE - 20, y + 5, SVAK, 1); continue; }
		const bool paa = r.slag == Listerad::By && r.by == q.by; t.Panel(x, y, br, 21, paa ? GULL : t.Over(x, y, br, 21) ? 0x31457a : FLATE, paa ? 1 : r.slag == Listerad::By ? 0.8f : 0.5f); t.s.knapper.push_back({r.slag == Listerad::By ? BY + r.by : int(TOMME), x, y, br, 21, true, {}});
		if (r.slag == Listerad::Tomme) { t.Ord(r.navn, x + 10, y + 6, SVAK); t.Ord(n, x + LISTE - 34, y + 6, SVAK, 1); for (int j = 0; j < 4; ++j) t.Flate(x + LISTE - 28 + j, y + (q.tomme ? 11 - j : 8 + j), 8 - 2 * j, 1, SVAK); continue; }
		bool uro = v.krav.by == r.by; for (const Flokk& g : v.flokker) uro |= g.fra == r.by && g.til == VI && g.sett && !g.hjem && g.aerend == Aerend::Angrep;
		t.Flate(x + 1, y + 3, 3, 15, Forholdet(v, r.by).farge); t.Ord(v.byer[size_t(r.by)].navn, x + 10, y + 6, paa ? MORKT : KREM); t.Ord(std::to_string(Reise(v, VI, r.by, vi)) + "d", x + LISTE - 20, y + 6, paa ? MORKT : SVAK, 1);
		if (uro) { t.Flate(x + LISTE - 58, y + 4, 12, 12, ROD); t.Ord("!", x + LISTE - 52, y + 5, HVIT, 0.5); } else if (v.tilbud.by == r.by) t.Ikon(IKON[v.tilbud.faar], x + LISTE - 52, y + 10, 0.7);
	}
	if (const int mest = Nederst(k)) { const double hel = double(k.size()), h = LISTEH - 4, del = double(i - foerste) / hel; t.Flate(t.s.x + LISTE - 4, t.s.y + 36, 2, h, STREK); t.Flate(t.s.x + LISTE - 4, t.s.y + 36 + (h - h * del) * std::min(1.0, double(q.rull) / mest), 2, h * del, SVAK); }
}

// det viktigste om forholdet, det som haster mest først
static std::vector<std::pair<std::string, uint32_t>> Fakta(const Verden& v, const Bygda& vi, int by, const byhandel::Mangel& vet)
{
	std::vector<std::pair<std::string, uint32_t>> f; const By& b = v.byer[size_t(by)]; const int dag = vi.dag;
	if (v.krav.by == by) f.push_back({v.krav.svart ? "We said no to what they demanded. They may come from day " + std::to_string(v.krav.frist) : "They demand goods, and want an answer within " + Dager(std::max(0, v.krav.frist - dag)), ROSA});
	for (const Flokk& g : v.flokker) if (g.sett || g.fra == VI)
	{
		const int d = std::max(0, g.framme - dag); const std::string naar = d ? " in " + Dager(d) : " today";
		if (g.fra == by && g.til == VI && !g.hjem) f.push_back(g.aerend == Aerend::Angrep ? std::pair{std::to_string(g.folk) + " fighters are on their way. Here" + naar, ROSA} : g.aerend == Aerend::Vern ? std::pair{Antall(g.folk, "fighter is", "fighters are") + (g.vist ? " here to help us" : " on the way here to help us"), GRONN} : g.aerend == Aerend::Laan ? std::pair{Antall(g.folk, "builder is", "builders are") + (g.vist ? " here to help us build" : " on the way here to help us build"), GRONN} : v.tilbud.by == by && g.framme <= dag + 1 ? std::pair{std::string("Their traders are here now"), REISE} : std::pair{Antall(g.folk, "person is", "people are") + (g.vist ? " here with goods" : " on the way here with goods"), REISE});
		if (g.fra == VI && g.til == by) f.push_back({Antall(g.folk, "of us is ", "of us are ") + (g.hjem ? "on the way home. Back" : g.aerend == Aerend::Angrep ? "on the way to attack. There" : g.aerend == Aerend::Fred ? "on the way to ask for peace. There" : g.aerend == Aerend::Vern ? g.vist ? "there to help them. They come home when it is over" : "on the way to help them. There" : g.aerend == Aerend::Laan ? g.vist ? "there to help with the work. Done" : "on the way to help with the work. There" : g.aerend == Aerend::Bud ? "on the way to talk with them. There" : "on the way there with goods. There") + (g.aerend == Aerend::Vern && g.vist && !g.hjem ? std::string() : naar), g.aerend == Aerend::Angrep ? ROSA : REISE});
	}
	const Vet& k = v.vet[size_t(by)]; if (!k.lever) return f;
	if (!k.sett) f.push_back({"We don't know how they live, or how many of them can fight. Send someone there and we will see it with our own eyes", KREM});
	else if (const int siden = dag - k.dag; siden > tall::AARSDAGER) f.push_back({"Our news is " + Dager(siden) + " old. They may have grown, starved or chosen new friends since. Go there, or trade with them, to find out", siden > 2 * tall::AARSDAGER ? ROSA : GULL});
	if (!k.kjenner) { f.push_back({"They don't know us. A trade or a gift is a good way to meet", KREM}); return f; }
	if (k.sett) f.push_back({"About " + std::to_string(k.krigere) + " of them" + " can fight", KREM}); if (k.forraad != 1) f.push_back({k.forraad ? "They have plenty of food, and sell it for little" : "They are short of food, and will pay well for it", k.forraad ? BRA : GULL});
	if (vet.mangler > Mat) f.push_back({std::string("They are short of ") + Tekst(Gods(vet.mangler)) + ", and will pay well for it", GULL}); if (vet.mye > Mat) f.push_back({std::string("They have plenty of ") + Tekst(Gods(vet.mye)) + ", and sell it for little", BRA});
	if (b.Angrepnylig(dag)) f.push_back({"They attacked us not long ago. No traders will come from there for " + Dager(b.angrep + ETTER_ANGREP - dag), ROSA});
	if (k.hat) f.push_back({"They have not forgotten the children and elders who died", ROSA}); if (b.skatt > dag) f.push_back({"They pay us tribute every season", BRA}); if (k.tillit <= UVENN && b.fred > dag && b.skatt <= dag) f.push_back({"They will leave us alone for now", KREM});
	std::string venner, uvenner; int nv = 0, nu = 0; if (dag - k.dag <= 2 * tall::AARSDAGER) for (int i : b.naboer) if (v.vet[size_t(i)].dag >= 0 && v.vet[size_t(i)].lever) { const auto w = v.vennskap.find({std::min(i, by), std::max(i, by)}); if (w == v.vennskap.end()) continue; const std::string& n = v.byer[size_t(i)].navn; if (w->second >= VENN && nv < 2) venner += (nv++ ? " and " : "") + n; if (w->second <= UVENN && nu < 2) uvenner += (nu++ ? " and " : "") + n; }
	if (nu) f.push_back({"At odds with " + uvenner, ORANSJE}); if (nv) f.push_back({"Friends with " + venner, BRA}); if (k.tillit < VENN && !k.hat) f.push_back({k.tillit <= UVENN ? "Gifts can calm them, and so can asking for peace" : "Every trade and gift makes them trust us more. Friends send help when we go hungry", SVAK}); return f;
}

static void Byen(Tegner& t, const Verden& v, const Bygda& vi, const Valg& q)
{
	const double x = t.s.x + LISTE + 14, br = t.s.b - LISTE - 28, bunn = t.s.y + t.s.h - 34; double y = t.s.y + 38; if (q.by < 0) { t.Avsnitt("No one here has heard of any other town yet. Send explorers out, or wait for travellers to come by.", t.s.x + 14, y + 6, t.s.b - 28, SVAK); return; }
	const By& b = v.byer[size_t(q.by)]; const Vet& k = v.vet[size_t(q.by)]; const Forhold f = Forholdet(v, q.by); const int reise = Reise(v, VI, q.by, vi);
	t.Ord(b.navn, x, y, GULL); t.Ord(Dager(reise) + " away", x + br, y, SVAK, 1); y += 16; y = t.Avsnitt(Tekst(v, q.by, vi.dag), x, y, br, KREM) + 3; if (!k.sett) { t.Ord("We have only heard of it. No one from here has been there", x, y, SVAK); y += 15; }
	if (k.lever) { t.Ord(f.navn, x, y + 1, f.farge); if (k.kjenner) { const double mx = x + br - 200; t.Flate(mx, y + 4, 200, 3, STREK); t.Flate(mx + 99, y + 2, 1.5, 7, SVAK); const double p = std::clamp(k.tillit, -100, 100); t.Flate(p < 0 ? mx + 100 + p : mx + 100, y + 4, std::abs(p), 3, f.farge); t.Flate(mx + 98 + p, y + 1.5, 4, 8, f.farge); } y += 18; }
	t.Flate(x, y, br, 1, STREK); y += 8;
	std::vector<const Rival*> rivaler; for (const Rival& r : v.rivaler) if (r.by == q.by && r.hvem.alder >= VOKSEN) rivaler.push_back(&r); const double plass = bunn - (vi.voksne > 1 && vi.angrep ? 0 : 14) - (rivaler.empty() ? 6 : 6 + 16 + 30.0 * double(std::min<size_t>(2, rivaler.size())));
	const Handelsside fast = t.o.handel ? t.o.handel(q.by, q.fast, false) : Handelsside(); for (const auto& [ord, farge] : Fakta(v, vi, q.by, fast.vet)) { if (y + 13 > plass) break; t.Flate(x, y + 4, 3, 3, farge); y = t.Avsnitt(ord, x + 9, y, br - 9, farge) + 2; }
	if (t.o.handel && k.lever && k.kjenner && y + 40 <= plass) // det de bytter hver årstid
	{
		y += 6; t.Ord("Trade every season", x, y, GULL); t.Knapp(FAST, fast.avtale ? "See the deal" : "Choose goods", x + br - 90, y + 3, 90, 20); y += 16; const int igjen = fast.neste - vi.dag;
		if (!fast.avtale) t.Ord("No deal yet. We can agree to swap the same goods", x, y, SVAK);
		else { int gir[GODS] = {}, faar[GODS] = {}; gir[fast.v.gir] = fast.v.girAntall; faar[fast.v.faar] = fast.v.faarAntall; double vx = t.Varer(gir, x, y, fast.kan ? KREM : ROSA); t.Ord("for", vx, y, SVAK); vx = t.Varer(faar, vx + 22, y, BRA); t.Ord(fast.venter ? "They are waiting" : igjen > 0 ? "next in " + Dager(igjen) : std::string("today"), vx, y, fast.venter ? ROSA : SVAK); }
		y += 16;
	}
	if (const std::vector<Byvenn> l = t.o.venner ? t.o.venner(q.by) : std::vector<Byvenn>(); !l.empty() && y + 54 <= plass) // de to som kjennes best
	{
		y += 6; t.Ord("Friends there", x, y, BRA); y += 16; for (size_t i = 0; i < std::min<size_t>(2, l.size()); ++i) { const double vx = x + double(i) * br / 2; t.Ansikt(l[i].hvem, vx, y, 26, 0x2f6b4c); t.Ord(t.Navn(l[i].hvem), vx + 33, y + 2, HVIT); t.Ord("Friend of " + l[i].vaar, vx + 33, y + 14, SVAK); } y += 28;
	}
	if (k.sett && plass - y >= BILDEH) t.s.bilde = {q.by, x, y + 8, br, plass - y - 12}; // det som er igjen, fylles med et bilde av byen, men bare når noen har sett den
	if (!rivaler.empty()) // de to verste. Resten kommer når de kommer
	{
		std::stable_sort(rivaler.begin(), rivaler.end(), [](const Rival* a, const Rival* c) { return a->drap * 2 + a->uskyldige * 3 + a->besok > c->drap * 2 + c->uskyldige * 3 + c->besok; }); y = plass; t.Ord("Old enemies", x, y + 2, ROSA); y += 16;
		for (size_t i = 0; i < std::min<size_t>(2, rivaler.size()); ++i, y += 30)
		{
			const Rival& r = *rivaler[i]; t.Ansikt(r.hvem, x, y, 26, 0x7a3444); t.Ord(t.Navn(r.hvem), x + 33, y + 2, HVIT);
			t.Ord(r.grunn == Rival::Etterlatt && !r.drap ? "Lost someone to us on day " + std::to_string(r.siden) + ", and wants revenge" : "Killed " + std::to_string(std::max(1, r.drap)) + " of us" + (r.uskyldige ? ", also those who could not fight" : "") + (r.besok > 1 ? ". Has been here " + (r.besok == 2 ? std::string("twice") : std::to_string(r.besok) + " times") : ""), x + 33, y + 14, SVAK);
		}
	}
	const bool folk = vi.voksne > 1; const std::string hjemme = !folk ? "Someone has to stay at home" : !vi.angrep ? "We can't attack. No one here is ready for war yet" : ""; const double kb = (br - 16) / 5; if (!k.lever) { t.Knapp(KART, "Show on map", x, bunn, 90, 22); return; }
	t.Knapp(HANDEL, "Trade", x, bunn, kb, 22, folk, JA_, hjemme); t.Knapp(GAVE, "Gift", x + (kb + 4), bunn, kb, 22, folk, JA_, hjemme); if (k.kjenner && k.tillit >= VENLIG) t.Knapp(ALLIANSE, "Alliance", x + 2 * (kb + 4), bunn, kb, 22, true, k.alliert ? 0x2f6f8f : FLATE); else t.Knapp(FRED_, "Ask for peace", x + 2 * (kb + 4), bunn, kb, 22, folk, FLATE, hjemme); if (t.o.skatt && b.skatt > vi.dag) t.Knapp(SKATT, "Tribute", x + 3 * (kb + 4), bunn, kb, 22); else t.Knapp(ANGREP, t.o.krig ? "War" : "Attack", x + 3 * (kb + 4), bunn, kb, 22, folk && vi.angrep, KRIG, hjemme); t.Knapp(KART, "Show on map", x + 4 * (kb + 4), bunn, kb, 22); if (!hjemme.empty() && (!folk || t.Over(x + 3 * (kb + 4), bunn, kb, 22))) t.Ord(hjemme, x, bunn - 14, folk ? SVAK : GULL);
}

static void Nytt(Tegner& t, const Bygda& vi, const Dagbok& d, const Valg& q)
{
	const double x = t.s.x + 14, br = t.s.b - 28; double y = t.s.y + 40; if (d.linjer.empty()) { t.Ord("Nothing has been heard from outside yet", x, y, SVAK); return; }
	int sist = -1; const double slutt = t.s.y + t.s.h - 12; for (int i = int(d.linjer.size()) - 1 - q.rull; i >= 0; --i)
	{
		const Linje& l = d.linjer[size_t(i)]; std::string ord = l.ord; if (l.hendte < l.dag) ord += ". It happened " + Dager(l.dag - l.hendte) + " before we heard"; const int linjer = 1 + int(t.Bredde(ord) / (br - 104)); if (y + linjer * 13 > slutt) break;
		if (l.dag != sist) { if (sist >= 0) { t.Flate(x, y, br, 1, 0x2a375f); y += 5; } t.Ord(Siden(vi.dag - l.dag), x, y, SVAK); sist = l.dag; } t.Flate(x + 88, y + 1, 3, 9, Tone(l)); y = t.Avsnitt(ord, x + 98, y, br - 100, Tone(l)) + 4;
	}
}

// å sende folk: samme oppsett for handel, gaver, fred og angrep
static void Sending(Tegner& t, const Verden& v, const Bygda& vi, const Valg& q)
{
	const By& b = v.byer[size_t(q.by)]; const Vet& k = v.vet[size_t(q.by)]; const int reise = Reise(v, VI, q.by, vi); const double x = t.s.x + 14, br = t.s.b - 28, x2 = x + br - 132; double y = t.s.y + 36;
	y = t.Avsnitt(b.navn + ": " + Tekst(v, q.by, vi.dag), x, y, br, KREM) + 6;
	if (q.side != Ark::Angrep)
	{
		t.Ord("What should they bring?", x, y, GULL); y += 16;
		for (int g = 0; g < GODS; ++g, y += 22) { t.Ikon(IKON[g], x + 10, y + 8, 1); t.Ord(Tekst(Gods(g)), x + 26, y + 4); t.Ord("We have " + std::to_string(vi.lager[g]), x + 74, y + 4, SVAK); t.Teller(VARE + g * 4, x2, y, q.gods[g], vi.lager[g], true); }
		if (q.side == Ark::Handel) { y += 4; t.Ord("What do we want back?", x, y + 4, GULL); for (int g = 0; g < GODS; ++g) t.Knapp(int(VIL) + g, Tekst(Gods(g)), x2 - 24 + g * 53.0, y, 50, 18, !q.gods[g], FLATE, "We are sending that", q.vil == g); y += 24; }
	}
	t.Flate(x, y, br, 1, STREK); y += 8;
	t.Ord(q.side == Ark::Angrep ? "How many go?" : "How many carry?", x, y + 4, GULL); t.Ord(std::to_string(vi.voksne) + " adults at home", x + 110, y + 4, SVAK); t.Teller(FOLK_, x2, y, q.folk, MestFolk(vi), false); y += 24;
	if (q.side == Ark::Angrep)
	{
		t.Ord("Guards among them", x, y + 4, GULL); t.Ord("We have " + std::to_string(vi.vakter), x + 124, y + 4, SVAK); t.Teller(VAKTER, x2, y, q.vakter, std::min(q.folk, vi.vakter), false); y += 24;
		t.Ord("Children and elders", x, y + 4, GULL); t.Knapp(SKAAN, "Must be left alone", x2 - 128, y, 126, 18, true, FLATE, {}, q.skaan); t.Knapp(SKAAN_IKKE, "No one is spared", x2 + 4, y, 128, 18, true, FLATE, {}, !q.skaan); y += 24;
		y = t.Avsnitt(q.skaan ? "In a fight, some people still lose control." : "Their families will hate us for years, and so will other towns.", x, y, br, q.skaan ? SVAK : ROSA) + 4;
		t.Flate(x, y, br, 1, STREK); y += 8; const int siden = vi.dag - k.dag;
		y = t.Avsnitt((siden > 0 ? Dager(siden) + " ago they had" : std::string("They have")) + " about " + Antall(k.krigere, "person", "people") + " who can fight. We send " + std::to_string(q.folk) + (t.o.utstyr > 20 ? ", well equipped." : "."), x, y, br, KREM);
		y = t.Avsnitt("Those who go can die. While they are away, " + Antall(std::max(0, vi.voksne - q.folk), "adult is", "adults are") + " left to defend the town.", x, y, br, ROSA);
	}
	else
	{
		const int s = Sum(q.gods); t.Ord("They carry " + std::to_string(s) + " of " + std::to_string(Plass(q)), x, y, s > Plass(q) ? ROSA : KREM); y += 15;
		if (q.side == Ark::Handel) { y = t.Avsnitt(s ? "A fair price is about " + std::to_string(Anslag(q)) + " " + Tekst(q.vil) + ". They give more for what they lack, and less for what they have plenty of." : "They only trade when they have enough themselves.", x, y, br, SVAK); if (k.lever && k.forraad == 0) y = t.Avsnitt(q.vil == Mat ? "They are short of food, and will hardly sell any." : "They are short of food, so food is worth a lot there.", x, y, br, GULL); }
		else if (q.side == Ark::Gave) y = t.Avsnitt("A gift makes them trust us more, most of all if they lack it. Friends send help when we go hungry.", x, y, br, SVAK);
		else y = t.Avsnitt("If they accept, they leave us alone for a year. The angrier and stronger they are, the more they want. If they say no, the goods come back.", x, y, br, SVAK);
	}
	const double bunn = t.s.y + t.s.h - 32; const std::string nei = Hvorfor(vi, q); t.Knapp(TILBAKE, "Back", x, bunn, 70, 22); t.Ord(nei.empty() ? "There in " + Dager(reise) + ", home in " + Dager(reise * 2) : nei, x + 82, bunn + 6, nei.empty() ? SVAK : GULL);
	t.Knapp(SEND, q.side == Ark::Angrep ? "Attack" : "Send them", x + br - 100, bunn, 100, 22, nei.empty(), q.side == Ark::Angrep ? KRIG : JA_, nei);
}

// kortene når noen kommer med et tilbud eller et krav. De står oppe til høyre, så man ser bygda mens man velger
static void Besok(Tegner& t, const Verden& v, const Bygda& vi)
{
	const Tilbud& a = v.tilbud; const Flokk* f = Besoket(v); const By& b = v.byer[size_t(a.by)]; const double br = 276, x = t.o.bredde - 12 - br; const int utenfor = std::max(0, a.faarAntall - std::max(0, t.o.rom[a.faar])); t.Ramme(x, 170, br, utenfor ? 180 : 152, REISE); double y = t.s.y + 10; t.Ord("Traders from " + b.navn, x + 12, y, REISE); t.Knapp(LUKK, "x", x + br - 24, t.s.y + 6, 18, 18); y += 18;
	if (f) { const int n = std::min(4, int(f->hvem.size())); for (int i = 0; i < n; ++i) t.Ansikt(f->hvem[size_t(i)], x + 12 + i * 30.0, y, 26); if (n) t.Ord(t.Navn(f->hvem[0]), x + 18 + n * 30.0, y + 2, HVIT); if (n) t.Ord(f->folk > 1 ? "and " + Antall(f->folk - 1, "other", "others") : "alone", x + 18 + n * 30.0, y + 14, SVAK); } y += 34;
	int faar[GODS] = {}, gir[GODS] = {}; faar[a.faar] = a.faarAntall; gir[a.gir] = a.girAntall; t.Ord("We get", x + 12, y, SVAK); t.Varer(faar, x + 62, y, BRA); y += 18; t.Ord("We give", x + 12, y, SVAK); t.Varer(gir, x + 62, y); t.Ord("of " + std::to_string(vi.lager[a.gir]), x + br - 12, y, SVAK, 1); y += 18; if (utenfor) y = t.Avsnitt((utenfor == a.faarAntall ? std::string("Storage is full. All of it") : "Storage is almost full. " + std::to_string(utenfor) + " of it") + " will lie on the ground by the campfire", x + 12, y, br - 24, GULL) + 2;
	const int igjen = std::max(0, a.frist - vi.dag); const bool kan = vi.lager[a.gir] >= a.girAntall && f; t.Ord(!kan ? std::string("We do not have enough ") + Tekst(Gods(a.gir)) : igjen ? "They leave in " + Dager(igjen) : "They leave tomorrow morning", x + 12, y, kan ? SVAK : GULL); t.Knapp(JA, "Trade", x + 12, t.s.y + t.s.h - 30, 122, 22, kan, JA_, std::string("Not enough ") + Tekst(Gods(a.gir))); t.Knapp(NEI, "Not now", x + 142, t.s.y + t.s.h - 30, 122, 22);
}
static void Kravet(Tegner& t, const Verden& v, const Bygda& vi)
{
	const Krav& k = v.krav; const By& b = v.byer[size_t(k.by)]; const double br = 276, x = t.o.bredde - 12 - br; t.Ramme(x, 170, br, 172, ROD); double y = t.s.y + 10; t.Ord(b.navn + " threatens us", x + 12, y, ROSA); t.Knapp(LUKK, "x", x + br - 24, t.s.y + 6, 18, 18); y += 18;
	t.Ord(k.svart ? "We have said no. They wanted:" : "They want:", x + 12, y, KREM); y += 15; t.Varer(k.gods, x + 12, y); y += 18; const int igjen = std::max(0, k.frist - vi.dag); bool kan = true; for (int g = 0; g < GODS; ++g) kan = kan && vi.lager[g] >= k.gods[g];
	y = t.Avsnitt(k.svart ? "They can come from day " + std::to_string(k.frist) + ". Everyone who can fight should be ready." : (igjen ? "Answer within " + Dager(igjen) + ". " : std::string("Answer today. ")) + "If we pay, they leave us alone for a year. If not, they may come to burn and steal.", x + 12, y, br - 24, SVAK) + 2;
	t.Ord((kan || k.svart ? "" : "We do not have that much. ") + Antall(vi.vakter, "guard", "guards") + ", " + Antall(vi.voksne, "adult", "adults"), x + 12, y, vi.vakter ? KREM : ROSA); if (k.svart) return;
	t.Knapp(JA, "Pay", x + 12, t.s.y + t.s.h - 30, 122, 22, kan, FLATE, "We do not have that much"); t.Knapp(NEI, "Refuse", x + 142, t.s.y + t.s.h - 30, 122, 22, true, KRIG);
}

// En reisende som vil noe. Teksten kommer fra Reisende.cpp, og knappene står under hverandre når det er tre
static void Reisende(Tegner& t, const reisende::Side& r)
{
	const double br = 276, x = t.o.bredde - 12 - br, bx = br - 24; const bool to = r.knapper.size() == 2; double h = 34 + 16 + (to ? 30 : 26 * double(r.knapper.size())); { Tegner m{{}, t.o}; for (const std::string& l : r.linjer) h = m.Avsnitt(l, 0, h, bx, KREM) + 3; }
	t.Ramme(x, 170, br, h, REISE); double y = t.s.y + 10; t.Ord(r.tittel, x + 12, y, REISE); t.Knapp(LUKK, "x", x + br - 24, t.s.y + 6, 18, 18); y += 18; for (const std::string& l : r.linjer) y = t.Avsnitt(l, x + 12, y, bx, &l == &r.linjer[0] ? KREM : SVAK) + 3;
	std::string nei; for (const reisende::Knapp& k : r.knapper) if (!k.kan) nei = k.hvorfor; t.Ord(!nei.empty() ? nei : r.dager ? "They wait for " + Dager(r.dager) : std::string("They leave tomorrow morning"), x + 12, y, nei.empty() ? SVAK : GULL); y += 18;
	for (size_t i = 0; i < r.knapper.size(); ++i) { const reisende::Knapp& k = r.knapper[i]; const uint32_t f = i + 1 < r.knapper.size() ? JA_ : FLATE; if (to) t.Knapp(int(REISE_SVAR) + int(i), k.tekst, x + 12 + 130.0 * double(i), y, 122, 22, k.kan, f, k.hvorfor); else t.Knapp(int(REISE_SVAR) + int(i), k.tekst, x + 12, y + 26.0 * double(i), bx, 22, k.kan, f, k.hvorfor); }
}

// En allianse: hva som skal til og hva den gir til venstre, og hva hver voksen mener til høyre
constexpr double PAKTB = 580, PAKTH = 320; constexpr int STEMMER = 13;
static int Stemmeplass(int n) { return n > STEMMER ? STEMMER - 1 : n; } // den siste linjen går til knappen når det er flere
// hva hver voksen mener, til høyre på siden
static void Stemmene(Tegner& t, double xh, double brh, const std::vector<Paktside::Stemme>& stemmer, int ja, int nei_, int stemme, const char* tittel = "What the adults say")
{
	t.Flate(xh - 10, t.s.y + 38, 1, t.s.h - 84, STREK); double y = t.s.y + 38; t.Ord(tittel, xh, y, GULL); t.Ord(std::to_string(ja) + " yes, " + std::to_string(nei_) + " no", xh + brh, y, ja > nei_ ? BRA : ROSA, 1); y += 13;
	if (const int alle = ja + nei_) { t.Flate(xh, y, brh, 3, ROSA); t.Flate(xh, y, brh * ja / alle, 3, GRONN); } y += 9;
	// er de for mange, vises de som er imot først, men også noen av dem som er for
	const int n = int(stemmer.size()), plass = Stemmeplass(n), nei = std::min(nei_, std::max(plass - ja, plass * 2 / 3)), foerste = std::clamp(stemme, 0, n - plass); std::vector<int> rekke; for (int i = 0; i < nei; ++i) rekke.push_back(i); for (int i = nei_; i < nei_ + plass - nei; ++i) rekke.push_back(i); for (int i = nei; i < nei_; ++i) rekke.push_back(i); for (int i = nei_ + plass - nei; i < n; ++i) rekke.push_back(i);
	for (int i = 0; i < plass; ++i, y += 15)
	{
		const Paktside::Stemme& s = stemmer[size_t(rekke[size_t(foerste + i)])]; t.Flate(xh, y + 3, 3, 7, s.ja ? GRONN : ROSA); t.Ord(s.navn, xh + 8, y, KREM); t.Ord(s.hvorfor, xh + brh, y, s.ja ? BRA : ROSA, 1);
	}
	if (const int igjen = n - plass - foerste; n > plass) // knappen eller musehjulet viser resten
	{
		t.Knapp(FLERE, igjen ? "Show " + std::to_string(std::min(igjen, plass)) + " more" : "Back to the first", xh, y, 110, 18, true); const double h = plass * 15 - 4, del = h * plass / n; t.Flate(xh + brh + 5, y - plass * 15, 2, h, STREK); t.Flate(xh + brh + 5, y - plass * 15 + (h - del) * foerste / (n - plass), 2, del, SVAK);
	}
}
static void Alliansen(Tegner& t, const Verden& v, const Bygda& vi, const Valg& q, const Paktside& p)
{
	const Vet& k = v.vet[size_t(q.by)]; const double x = t.s.x + 14, br = 290, xh = x + br + 18, brh = t.s.x + t.s.b - 14 - xh; double y = t.s.y + 38;
	const auto punkt = [&](const std::string& ord, uint32_t f, int hake = -1) // hake: 0 mangler, 1 i orden, -1 bare en prikk
	{
		if (hake < 0) t.Flate(x + 2, y + 4, 3, 3, f); else { t.Flate(x, y + 1, 9, 9, hake ? GRONN : STREK); if (hake) for (const auto& [a, b] : {std::pair{1, 4}, {2, 5}, {3, 6}, {4, 5}, {5, 4}, {6, 3}, {7, 2}}) t.Flate(x + a, y + b, 1, 2, HVIT); }
		y = t.Avsnitt(ord, x + 13, y, br - 13, f) + 2;
	};
	const auto liste = [&] { std::string s; for (size_t i = 0; i < std::min<size_t>(2, p.uvenner.size()); ++i) s += (i ? " and " : "") + p.uvenner[i]; return s; }(); const int siden = vi.dag - k.dag; const std::string sist = siden > 0 ? ", last we heard" : "";
	if (p.alliert)
	{
		t.Ord("Allies since day " + std::to_string(p.siden), x, y, ALLIERT); y += 16; const bool lite = k.tillit < VENN;
		punkt(lite ? "They trust us less than before. Trade with them or bring a gift, or it will end" : "They trust us" + sist, lite ? ROSA : KREM); if (siden > tall::AARSDAGER) punkt("No news for " + Dager(siden) + ". It may be over without us knowing", GULL);
		if (p.bytter) punkt("We have traded with their enemy " + (p.bytter == 1 ? std::string("once") : p.bytter == 2 ? "twice" : std::to_string(p.bytter) + " times") + (p.bytter + 1 >= p.byttegrense ? ". Once more and it is over" : ""), ROSA);
		punkt(p.styrer, KREM);
	}
	else
	{
		t.Ord(p.tilbud ? "They ask us for an alliance" : "What it takes", x, y, GULL); y += 16; punkt(p.kjenner ? "They know us" : "They must know us", p.kjenner ? KREM : SVAK, p.kjenner); const bool nok = k.tillit >= p.krever || p.tilbud;
		punkt((nok ? "They trust us enough" : "They must trust us more: " + std::to_string(k.tillit) + " of " + std::to_string(p.krever)) + sist, nok ? KREM : SVAK, nok); if (!nok && p.krever > VENN) punkt("They have heard that we broke our word before", ROSA);
		const bool venn = !p.vaar.empty(); punkt(venn ? p.vaar + " and " + p.deres + " are friends" : "Someone here must have a friend there. People meet when they trade", venn ? KREM : SVAK, venn);
	}
	y += 5; t.Ord("What it gives", x, y, GULL); y += 16; punkt("Their traders come more often, and both sides give a better price", KREM); punkt("They tell us how the towns around them are doing, and warn us when someone is coming to attack", KREM);
	y += 5; t.Ord("What we promise", x, y, GULL); y += 16; punkt("Not to attack them or their friends, and to come when they ask for help", KREM); punkt(liste.empty() ? "Not to trade with their enemies. We know of none now" : "Not to trade with their enemies: " + liste, liste.empty() ? KREM : ORANSJE);
	Stemmene(t, xh, brh, p.stemmer, p.ja, p.nei, q.stemme, p.alliert ? "Who wants to stay allies" : "What the adults say");
	const double bunn = t.s.y + t.s.h - 32; t.Knapp(TILBAKE, "Back", x, bunn, 70, 22);
	if (p.alliert)
	{
		t.Ord(p.sluttom >= 0 ? p.blir.empty() ? "It ends " + (p.sluttom > 1 ? "in " + Dager(p.sluttom) : std::string(p.sluttom ? "tomorrow" : "today")) + ". A sign can change minds" : "They have had second thoughts. We stay allies" : p.blir.empty() ? "It ends at once. They will trust us less" : p.blir, x + 82, bunn + 6, p.sluttom >= 0 && p.blir.empty() ? ROSA : p.blir.empty() ? SVAK : GULL);
		t.Knapp(SIOPP, "End it", t.s.x + t.s.b - 114, bunn, 100, 22, p.blir.empty(), ROD, p.blir); return;
	}
	const std::string nei_ = !p.hvorfor.empty() ? p.hvorfor : !p.tilbud && vi.voksne < 2 ? "Someone has to stay at home" : ""; const int reise = Reise(v, VI, q.by, vi);
	t.Ord(!nei_.empty() ? nei_ : p.tilbud ? (p.frist ? "They wait " + Dager(p.frist) + " for our answer" : "They want an answer today") : "One of us goes to ask. Back in " + Dager(reise * 2), x + 82, bunn + 6, nei_.empty() ? SVAK : GULL);
	t.Knapp(p.tilbud ? ENIG : BUD, p.tilbud ? "Say yes" : "Ask them", t.s.x + t.s.b - 114, bunn, 100, 22, nei_.empty(), JA_, nei_);
}

// En alliert ber om hjelp: hva som truer dem og hva et nei koster til venstre, og hvem som vil gå til høyre. Her er det ingenting å si ja til, for hver bestemmer for seg selv
static void Hjelpen(Tegner& t, const Valg& q, const Hjelpside& p)
{
	const double x = t.s.x + 14, br = 290, xh = x + br + 18, brh = t.s.x + t.s.b - 14 - xh, bunn = t.s.y + t.s.h - 32; double y = t.s.y + 38;
	const auto punkt = [&](const std::string& ord, uint32_t f) { t.Flate(x + 2, y + 4, 3, 3, f); y = t.Avsnitt(ord, x + 13, y, br - 13, f) + 2; };
	if (!p.venter) { t.Ord("They have had their answer", x, y, KREM); t.Knapp(TILBAKE, "Back", x, bunn, 70, 22); return; }
	t.Ord("They are in danger", x, y, GULL); y += 16; punkt(p.mot + " is gathering fighters. They think the attack comes in " + Dager(std::max(1, p.angrep)), ROSA); punkt("It takes " + Dager(p.reise) + " to walk there. Those who go come home when it is over", KREM);
	y += 5; t.Ord("Who goes", x, y, GULL); y += 16; std::string hvem; for (size_t i = 0; i < p.gaar.size(); ++i) hvem += (i ? i + 1 == p.gaar.size() ? " and " : ", " : "") + p.gaar[i];
	if (p.truet) punkt("No one can leave while we are in danger ourselves. They will understand", ORANSJE); else punkt(hvem.empty() ? p.ja == 1 ? "No one. One wants to, but no one goes alone" : "No one, as things are now" : hvem, hvem.empty() ? ROSA : BRA); punkt("Everyone decides for themselves. They fight beside our allies, and some may not come back", KREM);
	y += 5; t.Ord("What it means", x, y, GULL); y += 16; punkt("If someone goes, they will trust us more, but " + p.mot + " will like us less", KREM); if (!p.truet) punkt(p.siste ? "We have said no before. If no one goes this time, the alliance is over" : "If no one goes, they will trust us less. If it happens again, the alliance is over", p.siste ? ROSA : ORANSJE);
	Stemmene(t, xh, brh, p.stemmer, p.ja, p.nei, q.stemme, "Who wants to go");
	t.Knapp(TILBAKE, "Back", x, bunn, 70, 22); t.Ord(p.frist ? "They decide in " + Dager(p.frist) + ". A sign can change minds" : "They decide tonight. A sign can change minds", x + 82, bunn + 6, SVAK); t.Knapp(TEGNET, "Send a sign", t.s.x + t.s.b - 114, bunn, 100, 22, !p.truet, JA_, "No one can leave now");
}

#include "Krigssider.inl"

// En fast handel: hva vi gir og får hver årstid til venstre, og hva hver voksen mener til høyre
static void Fasthandel(Tegner& t, const Verden& v, const Bygda& vi, const Valg& q, const Handelsside& p)
{
	const double x = t.s.x + 14, br = 290, xh = x + br + 18, brh = t.s.x + t.s.b - 14 - xh, bunn = t.s.y + t.s.h - 32; double y = t.s.y + 38; const std::string gir = std::to_string(p.v.girAntall) + " " + Tekst(p.v.gir); const int reise = Reise(v, VI, q.by, vi), igjen = p.neste - vi.dag;
	const auto punkt = [&](const std::string& ord, uint32_t f) { t.Flate(x + 2, y + 4, 3, 3, f); y = t.Avsnitt(ord, x + 13, y, br - 13, f) + 2; };
	const auto bytte = [&] // de to varene ved siden av hverandre
	{
		t.Panel(x, y, br, 44, FLATE, 0.8f); const auto en = [&](double bx, const char* ord, int n, Gods g, uint32_t f) { t.Ord(ord, bx, y + 7, SVAK); t.Ikon(IKON[g], bx + 9, y + 29, 1.1); t.Ord(std::to_string(n) + " " + Tekst(g), bx + 27, y + 24, f); };
		en(x + 14, "We give", p.v.girAntall, p.v.gir, HVIT); en(x + 160, "They bring", p.v.faarAntall, p.v.faar, BRA); for (int i = 0; i < 5; ++i) t.Flate(x + 128 + i, y + 18 + i, 2, 9 - 2 * i, GULL); t.Flate(x + 116, y + 21, 12, 3, GULL); y += 52;
	};
	if (p.avtale)
	{
		t.Ord("Every season since day " + std::to_string(p.siden), x, y, GULL); y += 17; bytte();
		punkt(p.venter ? "They are here, and wait until tomorrow morning. We must find " + gir : igjen > 0 ? "They come in " + Dager(igjen) : "They come today", p.venter ? ROSA : KREM);
		punkt(p.kan ? "We have what we promised" : "We have " + std::to_string(vi.lager[p.v.gir]) + " " + Tekst(p.v.gir) + (p.v.gir == Mat && vi.lager[Mat] >= p.v.girAntall ? ", but need it ourselves" : ". That is not enough"), p.kan ? BRA : ROSA);
		if (p.handler) punkt("We have traded " + (p.handler == 1 ? std::string("once") : std::to_string(p.handler) + " times"), KREM); if (p.uteblitt) punkt("Last season no one came. If it happens again, the deal is over", GULL); if (p.slutt) punkt("The next trade is the last one", GULL);
	}
	else
	{
		t.Ord("What we give", x, y + 4, GULL); for (int g = 0; g < GODS; ++g) t.Knapp(int(FAST_GIR) + g, Tekst(Gods(g)), x + br - 156 + g * 53.0, y, 50, 18, true, FLATE, {}, p.v.gir == g); y += 23;
		t.Ord("How much", x, y + 4, GULL); t.Ord("We have " + std::to_string(vi.lager[p.v.gir]), x + br - 156, y + 4, SVAK); t.Knapp(FAST_ANTALL, "-", x + br - 74, y, 18, 18, p.v.girAntall > byhandel::MINST); t.Ord(std::to_string(p.v.girAntall), x + br - 37, y + 4, HVIT, 0.5); t.Knapp(FAST_ANTALL + 1, "+", x + br - 18, y, 18, 18, p.v.girAntall < byhandel::MEST); y += 23;
		t.Ord("What they bring", x, y + 4, GULL); for (int g = 0; g < GODS; ++g) t.Knapp(int(FAST_FAAR) + g, Tekst(Gods(g)), x + br - 156 + g * 53.0, y, 50, 18, p.v.gir != g, FLATE, "We are giving that", p.v.faar == g); y += 26; bytte();
		const int siden = vi.dag - p.vet.dag; const std::string naar = siden > 0 ? " " + Dager(siden) + " ago" : "";
		if (p.vet.dag < 0) punkt("We don't know what they lack now. Go there, or ask travellers, to make a better deal", SVAK);
		else if (p.vet.mangler < 0 && p.vet.mye < 0) punkt("They had enough of everything" + naar, SVAK);
		if (p.vet.mangler >= 0) punkt(std::string(siden > 0 ? "They were" : "They are") + " short of " + Tekst(Gods(p.vet.mangler)) + naar + ", so it is worth more there", p.vet.mangler == p.v.gir ? BRA : KREM);
		if (p.vet.mye >= 0) punkt(std::string(siden > 0 ? "They had" : "They have") + " plenty of " + Tekst(Gods(p.vet.mye)) + naar + ", so it is worth less there", p.vet.mye == p.v.faar ? BRA : p.vet.mye == p.v.gir ? GULL : KREM);
	}
	y += 5; t.Ord("What we promise", x, y, GULL); y += 16; punkt("To have " + gir + " ready every time they come", KREM); punkt("If we break the deal, they and their friends will not trust us for a long time", ORANSJE);
	t.Flate(xh - 10, t.s.y + 38, 1, t.s.h - 84, STREK); Stemmene(t, xh, brh, p.stemmer, p.ja, p.nei, q.stemme); t.Knapp(TILBAKE, "Back", x, bunn, 70, 22);
	if (p.avtale) { t.Knapp(FAST_SLUTT, p.slutt ? "Keep the deal" : "End the deal", t.s.x + t.s.b - 114, bunn, 100, 22, true, p.slutt ? JA_ : FLATE); t.Ord(p.slutt ? "They will be told when they come" : "It can end after the next trade", x + 82, bunn + 6, SVAK); return; }
	const std::string nei = !p.hvorfor.empty() ? p.hvorfor : vi.voksne < 2 ? "Someone has to stay at home" : ""; t.Ord(nei.empty() ? "One of us goes to ask. Back in " + Dager(reise * 2) : nei, x + 82, bunn + 6, nei.empty() ? SVAK : GULL); t.Knapp(FAST_SEND, "Ask them", t.s.x + t.s.b - 114, bunn, 100, 22, nei.empty(), JA_, nei);
}

Skjerm Lag(const Verden& v, const Bygda& vi, const Dagbok& d, const Valg& q, const Omgivelser& o)
{
	Tegner t{{}, o}; const auto finnes = [&] { return q.by >= 0 && q.by < int(v.byer.size()) && v.vet[size_t(q.by)].dag >= 0; };
	if (q.side == Ark::Besok) { if (v.tilbud.by >= 0) Besok(t, v, vi); }
	else if (q.side == Ark::Krav) { if (v.krav.by >= 0) Kravet(t, v, vi); }
	else if (q.side == Ark::Reisende) { if (o.reisende) for (const reisende::Side& r : o.reisende()) if (r.nr == q.by) Reisende(t, r); }
	else if (q.side == Ark::Allianse) { if (finnes() && o.pakt) { t.Ramme((o.bredde - PAKTB) / 2, TOPP + 14, PAKTB, PAKTH, ALLIERT); Hode(t, q, ("Alliance with " + v.byer[size_t(q.by)].navn).c_str()); Alliansen(t, v, vi, q, o.pakt(q.by)); } }
	else if (q.side == Ark::Hjelp) { if (finnes() && o.hjelp) { t.Ramme((o.bredde - PAKTB) / 2, TOPP + 14, PAKTB, PAKTH, ALLIERT); Hode(t, q, (v.byer[size_t(q.by)].navn + " asks for help").c_str()); Hjelpen(t, q, o.hjelp(q.by)); } }
	else if (q.side == Ark::Krig) { if (finnes() && o.krig) { t.Ramme((o.bredde - PAKTB) / 2, TOPP + 14, PAKTB, PAKTH, ROD); Hode(t, q, ("Go to war with " + v.byer[size_t(q.by)].navn).c_str()); Krigen(t, q, o.krig(q.by, q.maal)); } }
	else if (q.side == Ark::Skatt) { if (finnes() && o.skatt) { t.Ramme((o.bredde - PAKTB) / 2, TOPP + 14, PAKTB, PAKTH, GULL); Hode(t, q, ("Tribute from " + v.byer[size_t(q.by)].navn).c_str()); Skatten(t, q, o.skatt(q.by)); } }
	else if (q.side == Ark::Fast) { if (finnes() && o.handel) { t.Ramme((o.bredde - PAKTB) / 2, TOPP + 14, PAKTB, PAKTH); Hode(t, q, ("Trade every season with " + v.byer[size_t(q.by)].navn).c_str()); Fasthandel(t, v, vi, q, o.handel(q.by, q.fast, true)); } }
	else if (FlokkUt(q.side)) { if (finnes()) { const double br = 440, h = q.side == Ark::Angrep ? 262 : q.side == Ark::Handel ? 292 : 250; t.Ramme((o.bredde - br) / 2, TOPP + 20, br, h, q.side == Ark::Angrep ? ROD : GULL); const std::string n = (q.side == Ark::Handel ? "Trade with " : q.side == Ark::Gave ? "A gift to " : q.side == Ark::Fred ? "Peace with " : "Attack ") + v.byer[size_t(q.by)].navn; Hode(t, q, n.c_str()); Sending(t, v, vi, q); } }
	else if (q.side != Ark::Lukket) { t.Ramme((o.bredde - B) / 2, TOPP, B, H); Hode(t, q, "Other towns"); if (q.side == Ark::Nytt) Nytt(t, vi, d, q); else { Listen(t, v, vi, q); Byen(t, v, vi, finnes() ? q : Valg{q.side, -1}); } }
	return t.s;
}

// ------------------------------------------------ det spilleren gjør
void Apne(const Verden& v, const Bygda& vi, Valg& q, Ark s, int by)
{
	const auto kjent = [&](int b) { return b >= 0 && b < int(v.byer.size()) && v.vet[size_t(b)].dag >= 0; }; const std::vector<int> k = Kjente(v, vi); const int foer = q.by; q.side = s; q.rull = q.stemme = 0; q.by = kjent(by) ? by : kjent(foer) ? foer : k.empty() ? -1 : k[0]; if (s == Ark::Reisende) { q.by = by; return; }
	if (s == Ark::Byer && q.by >= 0) // den valgte skal synes
	{
		if (!v.vet[size_t(q.by)].lever) q.tomme = true; const std::vector<Listerad> l = Byliste(v, vi, q); int her = 0; while (her < int(l.size()) && l[size_t(her)].by != q.by) ++her;
		double h = 0; for (int i = 0; i <= her && i < int(l.size()); ++i) h += l[size_t(i)].Hoyde(); while (h > LISTEH) h -= l[size_t(q.rull++)].Hoyde();
	}
	if (!FlokkUt(s)) return; std::fill_n(q.gods, int(GODS), 0); q.vakter = 0; q.skaan = true; q.folk = std::min(s == Ark::Angrep ? MestFolk(vi) / 2 : 2, MestFolk(vi)); if (s == Ark::Angrep) q.vakter = std::min(q.folk, vi.vakter);
	q.vil = vi.lager[Mat] < vi.folk * MAT_VOKSEN * 6 ? Mat : vi.lager[Ved] <= vi.lager[Stein] ? Ved : Stein; // det bygda har minst av
}

Svar Klikk(Verden& v, const Bygda& vi, const Dagbok& d, Valg& q, const Omgivelser& o)
{
	const Skjerm s = Lag(v, vi, d, q, o); Svar u; if (!s.Har(o.musx, o.musy)) return u;
	const Knapp* t = nullptr; for (const Knapp& k : s.knapper) if (k.kan && k.Har(o.musx, o.musy)) t = &k; if (!t) return u;
	const int nr = t->nr; u.hva = Svar::Klikk; u.by = q.by; const auto teller = [&](int forst, int& n, int maks) { static constexpr int STEG[] = {-10, -1, 1, 10}; if (nr < forst || nr >= forst + 4) return false; n = std::clamp(n + STEG[nr - forst], 0, std::max(0, maks)); return true; };
	if (nr >= REISE_SVAR && nr < FLERE) { u.hva = Svar::Reisende; u.folk = nr - REISE_SVAR; q.side = Ark::Lukket; return u; }
	if (nr >= BY) { q.by = nr - BY; u.by = q.by; return u; }
	if (nr == TOMME) { q.tomme = !q.tomme; q.rull = q.tomme ? std::max(q.rull, Nederst(Byliste(v, vi, q))) : 0; Rull(v, vi, d, q, 0); return u; }
	if (nr == LUKK) { q.side = Ark::Lukket; u.hva = Svar::Lukket; return u; }
	if (nr == FANE_BYER || nr == TILBAKE) { Apne(v, vi, q, Ark::Byer, q.by); return u; } if (nr == FANE_NYTT) { q.side = Ark::Nytt; q.rull = 0; return u; }
	if (nr == KART) { const By& b = v.byer[size_t(q.by)]; u.hva = Svar::Vis; u.x = b.x; u.y = b.y; q.side = Ark::Lukket; return u; }
	if (nr == ANGREP && o.krig) { q.side = Ark::Krig; q.maal = q.stemme = 0; return u; } if (nr >= KRIG_MAAL && nr < KRIG_DRA) { q.maal = nr - KRIG_MAAL; q.stemme = 0; return u; } if (nr == KRIG_DRA) { u.hva = Svar::Krig; u.folk = q.maal; q.side = Ark::Lukket; return u; }
	if (nr == SKATT) { q.side = Ark::Skatt; q.stemme = 0; return u; } if (nr >= SKATT_TRINN && nr <= SKATT_SLUTT) { u.hva = Svar::Skatt; u.folk = nr == SKATT_SLUTT ? -1 : nr - SKATT_TRINN; q.stemme = 0; if (nr == SKATT_SLUTT) q.side = Ark::Byer; return u; }
	if (nr >= HANDEL && nr <= ANGREP) { Apne(v, vi, q, nr == HANDEL ? Ark::Handel : nr == GAVE ? Ark::Gave : nr == FRED_ ? Ark::Fred : Ark::Angrep, q.by); return u; }
	if (nr == ALLIANSE) { q.side = Ark::Allianse; q.stemme = 0; return u; } if (nr == FLERE) { const int foer = q.stemme; Rull(v, vi, d, q, STEMMER - 1, o); if (q.stemme == foer) q.stemme = 0; return u; } if (nr == ENIG) { u.hva = Svar::Enig; return u; } if (nr == SIOPP) { u.hva = Svar::Siopp; return u; } if (nr == TEGNET) { u.hva = Svar::Tegn; u.folk = q.side == Ark::Krig ? 1 : q.side == Ark::Skatt ? 2 : 0; return u; }
	if (nr == BUD) { const int id = v.nesteFlokk; if (!Bud(v, vi, q.by)) return u; u.hva = Svar::Sendt; u.flokk = id; u.folk = 1; q.side = Ark::Lukket; return u; }
	if (nr == FAST) { q.side = Ark::Fast; q.stemme = 0; const byhandel::Mangel m = o.handel(q.by, q.fast, false).vet; q.fast.gir = m.mangler >= 0 ? Gods(m.mangler) : vi.lager[Ved] >= vi.lager[Stein] ? Ved : Stein; q.fast.faar = q.fast.gir != Mat ? Mat : Ved; q.fast.girAntall = 2 * byhandel::STEG; return u; } // det de mangler, er det første forslaget
	if (nr == FAST_ANTALL || nr == FAST_ANTALL + 1) { q.fast.girAntall = std::clamp(q.fast.girAntall + (nr == FAST_ANTALL ? -byhandel::STEG : byhandel::STEG), byhandel::MINST, byhandel::MEST); return u; }
	if (nr >= FAST_FAAR && nr < FAST_ANTALL) { q.fast.faar = Gods(nr - FAST_FAAR); return u; } if (nr >= FAST_GIR && nr < FAST_FAAR) { const Gods g = Gods(nr - FAST_GIR); if (g == q.fast.faar) q.fast.faar = q.fast.gir; q.fast.gir = g; return u; }
	if (nr == FAST_SLUTT) { u.hva = Svar::Avslutt; return u; }
	if (nr == FAST_SEND) { u.v = o.handel(q.by, q.fast, false).v; const int id = v.nesteFlokk; if (!Bud(v, vi, q.by)) return u; u.hva = Svar::Sendt; u.fast = true; u.flokk = id; u.folk = 1; q.side = Ark::Lukket; return u; }
	if (nr == SKAAN || nr == SKAAN_IKKE) { q.skaan = nr == SKAAN; return u; }
	if (teller(FOLK_, q.folk, MestFolk(vi))) { q.vakter = std::min(q.vakter, std::min(q.folk, vi.vakter)); return u; } if (teller(VAKTER, q.vakter, std::min(q.folk, vi.vakter))) return u;
	if (nr >= VIL && nr < int(VIL) + GODS) { q.vil = Gods(nr - VIL); return u; }
	for (int g = 0; g < GODS; ++g) if (teller(VARE + g * 4, q.gods[g], vi.lager[g])) { if (q.gods[g] && q.vil == g) for (int k = 0; k < GODS; ++k) if (!q.gods[k]) q.vil = Gods(k); q.folk = std::clamp((Sum(q.gods) + BAERER - 1) / BAERER, std::min(q.folk, MestFolk(vi)), MestFolk(vi)); return u; } // flere varer trenger flere til å bære
	if (nr == JA && q.side == Ark::Besok) { const Tilbud a = v.tilbud; if (!TaImot(v, vi)) return u; u.hva = Svar::Byttet; u.by = a.by; u.tar[a.gir] = a.girAntall; u.faar[a.faar] = a.faarAntall; q.side = Ark::Lukket; return u; }
	if (nr == JA && q.side == Ark::Krav) { const Krav k = v.krav; if (!Betal(v, vi)) return u; u.hva = Svar::Betalt; u.by = k.by; std::copy_n(k.gods, int(GODS), u.tar); q.side = Ark::Lukket; return u; }
	if (nr == NEI) { if (q.side == Ark::Krav) { u.by = v.krav.by; if (Nekt(v)) u.hva = Svar::Nektet; } else u.hva = Svar::Lukket; q.side = Ark::Lukket; return u; }
	if (nr == SEND)
	{
		const int id = v.nesteFlokk; const bool ok = q.side == Ark::Handel ? Handle(v, vi, q.by, q.gods, q.folk, q.vil) : q.side == Ark::Gave ? Gave(v, vi, q.by, q.gods, q.folk) : q.side == Ark::Fred ? SluttFred(v, vi, q.by, q.gods, q.folk) : Angrip(v, vi, q.by, q.folk, q.vakter, o.utstyr, q.skaan); if (!ok) return u;
		u.hva = Svar::Sendt; u.flokk = id; u.folk = q.folk; if (q.side == Ark::Angrep) u.vakter = q.vakter; else std::copy_n(q.gods, int(GODS), u.tar); q.side = Ark::Lukket;
	}
	return u;
}
void Rull(const Verden& v, const Bygda& vi, const Dagbok& d, Valg& q, int linjer, const Omgivelser& o)
{
	if (q.side == Ark::Allianse || q.side == Ark::Fast || q.side == Ark::Hjelp || q.side == Ark::Krig || q.side == Ark::Skatt) { const int n = q.by < 0 ? 0 : q.side == Ark::Skatt ? (o.skatt ? int(o.skatt(q.by).stemmer.size()) : 0) : q.side == Ark::Krig ? (o.krig ? int(o.krig(q.by, q.maal).stemmer.size()) : 0) : q.side == Ark::Hjelp ? (o.hjelp ? int(o.hjelp(q.by).stemmer.size()) : 0) : q.side == Ark::Fast ? (o.handel ? int(o.handel(q.by, q.fast, true).stemmer.size()) : 0) : o.pakt ? int(o.pakt(q.by).stemmer.size()) : 0; q.stemme = std::clamp(q.stemme + linjer, 0, n - Stemmeplass(n)); return; }
	q.rull = std::clamp(q.rull + linjer, 0, std::max(0, q.side == Ark::Nytt ? int(d.linjer.size()) - 1 : q.side == Ark::Byer ? Nederst(Byliste(v, vi, q)) : 0));
}
}
