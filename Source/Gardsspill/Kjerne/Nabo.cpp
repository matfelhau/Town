#include "Nabo.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::nabo
{
static_assert(FRIST >= 2 && RO_START >= AAR, "bygda skal alltid få tid til å gjøre seg klar");

// Hvor mange som får god jord, og hvor lett det er å finne ved og stein, i prosent. Samme rekkefølge som Biom
struct Land { int jord, ved, stein; };
static const Land LAND[ALLE_BIOMER] = {{13, 120, 80}, {20, 60, 70}, {9, 70, 220}, {10, 80, 50}, {16, 110, 80}, {18, 60, 90}, {7, 35, 110}, {18, 70, 70}, {8, 40, 200}, {6, 40, 180}, {13, 170, 70}, {7, 30, 150}, {15, 160, 50}, {10, 60, 160}, {6, 25, 170}};
constexpr int GIR_MAT = 8, GIR_VED = 28, GIR_STEIN = 8; // per arbeider om dagen
constexpr int SESONG[4] = {95, 125, 150, 35};   // hvor mye mat årstiden gir, i prosent
constexpr int MAT_MAAL = 9;                     // så mange dager med mat vil byen ha liggende
constexpr int DELE = 34;                        // når det bor så mange der og jorda er full, drar noen ut og lager en ny by
constexpr int NYE = 10;                         // så mange drar da
constexpr int NAER = 2;                         // byer som er lenger fra hverandre enn så mange dager, har ikke noe med hverandre å gjøre
constexpr int VERDI[GODS] = {200, 100, 200};

static int Slump(uint32_t& s, int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(std::max(1, n))); }
static int Rund(uint32_t& s, long long teller, int nevner) { return int(teller / nevner) + (Slump(s, nevner) < int(teller % nevner)); } // riktig i snitt, også for små tall
static int Klem(int n, int a = -100, int b = 100) { return std::clamp(n, a, b); }

int By::Barn() const { int n = 0; for (const Innbygger& p : folk) n += p.alder < VOKSEN; return n; }
int By::Gamle() const { int n = 0; for (const Innbygger& p : folk) n += p.alder >= GAMMEL; return n; }
int By::Voksne() const { int n = 0; for (const Innbygger& p : folk) n += p.alder >= VOKSEN && p.alder < GAMMEL; return n; }
int By::Folk() const { return int(folk.size()); }
int By::MatPerDag() const { return ((Folk() * 2 - Barn()) * MAT_VOKSEN + 1) / 2; }

int Vanlig(Gods g) { return VERDI[g]; }
int Verdi(const By& b, Gods g, int vinter)
{
	const int trenger = std::max(20, g == Mat ? b.MatPerDag() * MAT_MAAL : g == Ved ? b.hus * tall::VED_HUS * vinter + 40 : 60);
	return VERDI[g] * std::clamp(200 - 100 * b.lager[g] / trenger, 40, 200) / 100;
}

int Reise(const Verden& v, int fra, int til, const Bygda& vi)
{
	const int ax = fra == VI ? vi.x : v.byer[size_t(fra)].x, ay = fra == VI ? vi.y : v.byer[size_t(fra)].y, bx = til == VI ? vi.x : v.byer[size_t(til)].x, by = til == VI ? vi.y : v.byer[size_t(til)].y;
	const int a = std::abs(ax - bx), b = std::abs(ay - by); return std::max(1, (std::max(a, b) + std::min(a, b) / 2 + DAGSREISE - 1) / DAGSREISE);
}

double Gaatt(const Flokk& f, const Bygda& vi, double dogn) { return f.vist && !f.hjem && f.til != VI ? 1 : std::clamp((vi.dag - f.gikk + dogn) / std::max(1, f.framme - f.gikk), 0.0, 1.0); }

// ------------------------------------------------ folk og varer inn og ut
static void Lag(Verden& v, By& b, Gods g, int n) { b.lager[g] += n; v.laget[g] += n; }
static int Bruk(Verden& v, By& b, Gods g, int n) { n = std::clamp(n, 0, b.lager[g]); b.lager[g] -= n; v.brukt[g] += n; return n; }

// Tar ut n personer. Voksne når de skal dra eller har slåss, ellers de svakeste først. Gir tilbake hvor mange det ble, og hvem
static int TaUt(Verden& v, By& b, int n, bool voksne, Folkeflokk* hvem = nullptr)
{
	int tatt = 0; const auto vekt = [&](const Innbygger& p) { const int i = p.alder; return voksne ? (i >= VOKSEN && i < GAMMEL ? 1 : 0) : i >= GAMMEL ? 6 : i < 2 ? 3 : i < VOKSEN ? 1 : 2; };
	for (; tatt < n; ++tatt)
	{
		int sum = 0; for (const Innbygger& p : b.folk) sum += vekt(p);
		if (!sum) break;
		int k = Slump(v.rng, sum); size_t i = 0; while ((k -= vekt(b.folk[i])) >= 0) ++i;
		if (hvem) hvem->push_back(b.folk[i]);
		b.folk.erase(b.folk.begin() + long(i));
	}
	return tatt;
}
static void Dor(Verden& v, By& b, int n) { v.doede += TaUt(v, b, n, false); }
static void Tilbake(By& b, const Folkeflokk& hvem, int borte) { b.ute = std::max(0, b.ute - borte); b.folk.insert(b.folk.end(), hvem.begin(), hvem.end()); }
static void Fjern(Verden& v, Folkeflokk& f, int n) { while (n-- > 0 && !f.empty()) f.erase(f.begin() + Slump(v.rng, int(f.size()))); }

static int Naermeste(const Verden& v, int fra, bool lever)
{
	int best = -1, bd = 1 << 30; const By& a = v.byer[size_t(fra)];
	for (int i = 0; i < int(v.byer.size()); ++i) { const By& b = v.byer[size_t(i)]; if (i == fra || b.lever != lever) continue; const int d = std::abs(a.x - b.x) + std::abs(a.y - b.y); if (d < bd) { bd = d; best = i; } }
	return best;
}

static int Forraad(const By& b) { const int d = b.lager[Mat] / std::max(1, b.MatPerDag()); return b.sult || d < 2 ? 0 : d < MAT_MAAL ? 1 : 2; }
static Vet Bilde(const By& b, int dag, bool sett) { return {dag, sett, b.lever, b.Folk() + b.ute, b.hus, b.Krigere(), b.lever ? Forraad(b) : 0, b.tillit, b.hat, b.kjenner}; }
static bool Laer(Verden& v, int by, Vet nytt) { nytt.dag = std::max(0, nytt.dag); Vet& k = v.vet[size_t(by)]; const bool ukjent = k.dag < 0; if (nytt.dag >= k.dag) { nytt.sett |= k.sett; nytt.alliert = k.alliert; k = nytt; } return ukjent; } // gammelt nytt erstatter aldri nyere -1 betyr ukjent, og det første nyttet kan være eldre enn bygda
static Nyhet Nytt(Nyhet::Slag s, int by, int dag) { Nyhet n; n.slag = s; n.by = by; n.dag = dag; return n; }

static void Mener(Verden& v, int by) { const By& b = v.byer[size_t(by)]; Vet& k = v.vet[size_t(by)]; if (k.dag >= 0) { k.tillit = b.tillit; k.hat = b.hat; k.kjenner = b.kjenner; } } // etter at vi har møtt dem her hjemme
static void Fortell(Verden& v, int by, const Vet& nytt, std::vector<Nyhet>& ut) { if (Laer(v, by, nytt)) ut.push_back(Nytt(Nyhet::Hort, by, nytt.dag)); }

static bool Naer(const By& a, const By& b) { const int x = std::abs(a.x - b.x), y = std::abs(a.y - b.y); return std::max(x, y) + std::min(x, y) / 2 <= NAER * DAGSREISE; }
static void Naboer(Verden& v, int nr) { By& a = v.byer[size_t(nr)]; for (int i = 0; i < nr; ++i) if (By& b = v.byer[size_t(i)]; Naer(a, b)) { a.naboer.push_back(i); b.naboer.push_back(nr); } } // for den som er satt inn sist

static void Nytt(By& b, int alder) { b.folk.push_back({b.fro, b.nesteNr++, alder, b.biom}); }
static void Folkesett(Verden& v, By& b, int n) { for (int i = 0; i < n; ++i) Nytt(b, i % 3 == 2 ? Slump(v.rng, VOKSEN) : VOKSEN + Slump(v.rng, 40)); }

static void Lynne(Verden& v, int i)
{
	By& b = v.byer[size_t(i)]; b.stridslyst = Slump(v.rng, 101); b.handel = 20 + Slump(v.rng, 81); b.tillit = 10 - b.stridslyst / 5; b.kjenner = false; b.hat = b.fred = b.skatt = b.angrep = 0;
	for (int j : b.naboer) v.Venn(i, j) = Slump(v.rng, 41) - 10;
}

static void Doer(Verden& v, int i, int dag)
{
	By& b = v.byer[size_t(i)]; const int til = Naermeste(v, i, true);
	if (til >= 0) Tilbake(v.byer[size_t(til)], b.folk, 0); else v.dro += b.Folk();
	b.folk.clear();
	for (int g = 0; g < GODS; ++g) Bruk(v, b, Gods(g), b.lager[g]);
	b.lever = false; b.forlatt = dag; b.sult = b.kulde = b.syk = b.skatt = 0; if (v.vet[size_t(i)].dag >= 0) v.rykter.push_back(Nytt(Nyhet::Forlatt, i, dag));
	if (v.krav.by == i) v.krav = {};
	if (v.tilbud.by == i) v.tilbud = {};
}

// ------------------------------------------------ en dag i en by
static void Dag(Verden& v, int nr, const Bygda& vi)
{
	By& b = v.byer[size_t(nr)]; const Land& land = LAND[int(b.biom)]; const bool vinter = vi.tid == 3;
	// alle blir en dag eldre, og de gamle dør litt etter litt
	v.doede += (long long)std::erase_if(b.folk, [&](Innbygger& p) { ++p.alder; const int over = p.alder - GAMMEL - AAR; return p.alder >= ALDRE || (over >= 0 && Slump(v.rng, 1000) < over * 3 / 2); });

	// arbeid: mat først, så ved til vinteren, og resten på stein og hus. En syk by får gjort mindre
	const int trenger = b.MatPerDag(), dager = b.lager[Mat] / std::max(1, trenger), folk = b.Folk(); int hender = b.Voksne() + b.Gamle() / 2; if (b.syk) hender = hender * 2 / 3;
	const int lang = std::max(vi.vinter, tall::AARSDAGER), matMaal = MAT_MAAL + 2 * (lang - tall::AARSDAGER); // en lang vinter krever mer på lager, og de får mer ut av dagene før den. Uten det dør halvparten av byene
	const long long god = 1LL * SESONG[vi.tid] * b.avling * b.jord * (vinter ? 1 : AAR - tall::AARSDAGER) / (vinter ? 1 : AAR - lang); // 100 * 100 * 1000 er en vanlig dag
	const int vil = int(trenger * (dager < matMaal ? 140LL : dager < matMaal * 2 ? 80LL : 0LL) * 100000 / std::max(1LL, GIR_MAT * god)) + 1;
	const int paaMat = std::min(vil, dager < 3 ? hender * 9 / 10 : hender * 7 / 10), godt = std::min(paaMat, land.jord), daarlig = paaMat - godt; // det er ikke god jord til alle
	Lag(v, b, Mat, Rund(v.rng, GIR_MAT * god * (3 * godt + daarlig) / 30000, 1000));
	b.jord = std::clamp(b.jord + (paaMat * 10 > land.jord * 9 ? -4 : 5), 450, 1050); // jord som aldri får hvile, blir dårlig
	int igjen = hender - paaMat; const int iBruk = std::min(b.hus, (folk + tall::SENGER - 1) / tall::SENGER), vedMaal = iBruk * tall::VED_HUS * (vi.vinter + 1) + 3 * tall::HUS_VED;
	const int paaVed = b.lager[Ved] < vedMaal ? std::min(igjen, (vedMaal - b.lager[Ved]) * 100 / (GIR_VED * land.ved) + 1) : 0; igjen -= paaVed; Lag(v, b, Ved, Rund(v.rng, 1LL * paaVed * GIR_VED * land.ved, 100));
	if (b.lager[Stein] < 90) Lag(v, b, Stein, Rund(v.rng, 1LL * std::min(igjen, 6) * GIR_STEIN * land.stein, 100));

	// mat og varme
	const int spist = Bruk(v, b, Mat, trenger), mangler = trenger - spist; b.sult = mangler * 5 > trenger ? b.sult + 1 : std::max(0, b.sult - 1);
	if (vinter) { const int ved = iBruk * tall::VED_HUS; b.kulde = Bruk(v, b, Ved, ved) * 5 < ved * 4 || folk > b.hus * tall::SENGER * 2 ? b.kulde + 1 : std::max(0, b.kulde - 1); } else b.kulde = 0;
	if (b.sult >= 3) Dor(v, b, Rund(v.rng, 4LL * folk * mangler, 100 * trenger));
	if (b.kulde >= 2) Dor(v, b, Rund(v.rng, 3LL * folk, 100));
	if (b.syk) { --b.syk; Dor(v, b, Rund(v.rng, 2LL * folk, 100)); } else if (folk > 12 && Slump(v.rng, 6000) < folk / 2 + (b.sult ? 60 : 0)) b.syk = 3 + Slump(v.rng, 4);
	if (b.hus > 3 && Slump(v.rng, 260) == 0) { b.hus -= 1 + Slump(v.rng, 2); for (int g = 0; g < 2; ++g) Bruk(v, b, Gods(g), b.lager[g] / 4); } // brann

	// noen går fra en by som sulter: til en by som har det bedre, eller til bygda
	if (b.sult >= 2 && folk > 4)
	{
		Folkeflokk hvem; int n = TaUt(v, b, Rund(v.rng, 6LL * folk, 100), true, &hvem); const int til = Naermeste(v, nr, true);
		for (int i = n; i > 0; --i) if (!Slump(v.rng, 3)) if (const auto barn = std::find_if(b.folk.begin(), b.folk.end(), [](const Innbygger& p) { return p.alder < VOKSEN; }); barn != b.folk.end()) { hvem.push_back(*barn); b.folk.erase(barn); ++n; } // noen har barn med seg
		if (n && til >= 0 && !v.byer[size_t(til)].sult) Tilbake(v.byer[size_t(til)], hvem, 0);
		else if (n) { v.dro += n; if (b.kjenner) { Nyhet f = Nytt(Nyhet::Flyktninger, nr, vi.dag); f.tall = n; f.hvem = hvem; v.rykter.push_back(f); } }
	}

	// barn når det er mat og senger, og hus når det blir trangt. Tomme hus faller sammen
	const int senger = b.hus * tall::SENGER, naa = b.Folk();
	if (!b.sult && !vinter && dager >= 3 && naa < senger + 4) { const int n = Rund(v.rng, b.Voksne() * (dager >= MAT_MAAL ? 5LL : 3LL) * (AAR - tall::AARSDAGER) / (AAR - lang), 120); for (int i = 0; i < n; ++i) Nytt(b, 0); v.fodt += n; }
	if (naa + 3 > senger && b.lager[Ved] >= tall::HUS_VED + (vinter ? vedMaal / 2 : 0) && b.lager[Stein] >= tall::HUS_STEIN && igjen > 1) { Bruk(v, b, Ved, tall::HUS_VED); Bruk(v, b, Stein, tall::HUS_STEIN); ++b.hus; }
	else if (b.hus > 2 && naa + 8 < senger && Slump(v.rng, 12) == 0) --b.hus;
	// det som ikke får plass, blir dårlig
	Bruk(v, b, Mat, (b.lager[Mat] - trenger * MAT_MAAL * 3) / 4); Bruk(v, b, Ved, (b.lager[Ved] - 800) / 4);
	// noen få folk på vei gjennom landet slår seg ned der det er plass og mat
	if (!vinter && !b.sult && naa < 16 && dager >= 3 && Slump(v.rng, 10) == 0) { const int n = 1 + Slump(v.rng, 3); Folkesett(v, b, n); v.kom += n; }
	if (b.Voksne() + b.ute < 2) Doer(v, nr, vi.dag);
}

// ------------------------------------------------ slag
Kamp Slaass(const Side& a, const Side& b, uint32_t slump)
{
	Kamp k; int ute[2] = {}, doede[2] = {}; const Side* s[2] = {&a, &b}; if (a.folk <= 0) return k; if (b.folk <= 0) { k.vant = true; return k; }
	const int grense[2] = {std::max(1, (a.folk + 2) / 3), std::max(1, (b.folk + 1) / 2)};
	// en vakt teller som to. Vernet gjør det både lettere å treffe og vanskeligere å bli truffet
	const auto styrke = [&](int i) { const int igjen = s[i]->folk - ute[i]; return (igjen + std::min(igjen, s[i]->vakter)) * (100 + s[i]->vern); };
	for (int runde = 0; runde < 200 && ute[0] < grense[0] && ute[1] < grense[1]; ++runde)
	{
		const int sa = styrke(0), sb = styrke(1), taper = Slump(slump, std::max(1, sa + sb)) < sa ? 1 : 0; ++ute[taper];
		if (Slump(slump, 100) < 35 && doede[taper] < s[taper]->tapbare) ++doede[taper];
	}
	k.vant = ute[1] >= grense[1]; k.doedeA = doede[0]; k.skaddeA = ute[0] - doede[0]; k.doedeB = doede[1]; k.skaddeB = ute[1] - doede[1]; return k;
}

static Side Forsvar(const By& b) { const int n = (b.Voksne() * 3 + 4) / 5; return {n, n * b.stridslyst / 250, 10 + std::min(20, b.hus), // to av fem er ute på jordene og rekker ikke hjem
	 std::max(0, b.Voksne() - 2)}; }

// Tar med det de kan bære, mat først
static void Plyndre(const int fra[GODS], int plass, int prosent, int ut[GODS]) { for (int g = 0; g < GODS; ++g) { ut[g] = std::min(plass, fra[g] * prosent / 100); plass -= ut[g]; } }

// Noen hus brenner ned når angriperne kommer inn. De bygger dem opp igjen med ved og tid, som andre hus
static int Brenn(Verden& v, int hus, bool vant) { return std::min(std::max(0, hus - 1), vant ? 1 + Slump(v.rng, 1 + hus / 3) : Slump(v.rng, 3) == 0); }

// ------------------------------------------------ rivaler
static bool Samme(const Innbygger& a, const Innbygger& b) { return a.fro == b.fro && a.nr == b.nr; }
static bool Voksen(const Innbygger& p) { return p.alder >= VOKSEN && p.alder < GAMMEL; }
static bool Med(const Folkeflokk& f, const Innbygger& p) { return std::any_of(f.begin(), f.end(), [&](const Innbygger& q) { return Samme(p, q); }); }
const Rival* ErRival(const Verden& v, const Innbygger& hvem) { for (const Rival& r : v.rivaler) if (Samme(r.hvem, hvem)) return &r; return nullptr; }
static void NyRival(Verden& v, const Rival& ny)
{
	for (Rival& r : v.rivaler) if (Samme(r.hvem, ny.hvem)) { r.drap += ny.drap; r.uskyldige += ny.uskyldige; return; }
	const auto vekt = [](const Rival& r) { return r.uskyldige * 4 + r.drap * 2 + r.besok; }; int n = 0; Rival* svakest = nullptr; for (Rival& r : v.rivaler) if (r.by == ny.by) { ++n; if (!svakest || vekt(r) < vekt(*svakest)) svakest = &r; }
	if (n < RIVALER) v.rivaler.push_back(ny); else if (vekt(ny) > vekt(*svakest)) *svakest = ny;
}
// Noen i byen mistet noen de var glad i. Helst et barn, for de har livet foran seg
static void Etterlatte(Verden& v, int by, int antall, int dag)
{
	const Folkeflokk& f = v.byer[size_t(by)].folk; for (; antall > 0 && !f.empty(); --antall) { const Innbygger* p = &f[size_t(Slump(v.rng, int(f.size())))]; for (int i = 0; i < 6 && p->alder >= VOKSEN; ++i) p = &f[size_t(Slump(v.rng, int(f.size())))]; if (p->alder < GAMMEL) { Rival r; r.grunn = Rival::Etterlatt; r.hvem = *p; r.by = by; r.siden = dag; NyRival(v, r); } }
}
// Hver morgen: følger dem når de flytter og blir eldre, og glemmer dem som er døde
static void Rivaler(Verden& v, const Bygda& vi, std::vector<Nyhet>& ut)
{
	std::erase_if(v.rivaler, [&](Rival& r)
	{
		const auto se = [&](const Folkeflokk& f) { for (const Innbygger& p : f) if (Samme(p, r.hvem)) { const bool barn = r.hvem.alder < VOKSEN; r.hvem.alder = p.alder; if (barn && p.alder >= VOKSEN && v.vet[size_t(r.by)].dag >= 0) { Nyhet n = Nytt(Nyhet::Sverger, r.by, vi.dag); n.hvem = {r.hvem}; ut.push_back(n); } return true; } return false; };
		if (se(v.byer[size_t(r.by)].folk)) return false;
		for (const Flokk& f : v.flokker) if (se(f.hvem)) return false;
		for (size_t i = 0; i < v.byer.size(); ++i) if (int(i) != r.by && se(v.byer[i].folk)) { r.by = int(i); return false; }
		return true;
	});
}
// Rivalene som kan slåss, blir med når byen angriper bygda. De tar plassen til noen andre
static void TaMed(Verden& v, Flokk& f, const Bygda& vi, std::vector<Nyhet>& ut, bool varsel)
{
	By& b = v.byer[size_t(f.fra)]; size_t plass = 0; for (Rival& r : v.rivaler) if (r.by == f.fra && Voksen(r.hvem))
	{
		if (!Med(f.hvem, r.hvem))
		{
			const auto p = std::find_if(b.folk.begin(), b.folk.end(), [&](const Innbygger& q) { return Samme(q, r.hvem); }); while (plass < f.hvem.size() && ErRival(v, f.hvem[plass])) ++plass;
			if (p == b.folk.end() || plass >= f.hvem.size()) continue;
			std::swap(*p, f.hvem[plass]);
		}
		++r.besok; f.vakter = std::min(f.folk, f.vakter + 1); if (!varsel) continue; Nyhet n = Nytt(Nyhet::Hevner, r.by, vi.dag); n.flokk = f.id; n.hvem = {r.hvem}; ut.push_back(n);
	}
}
static int RamSvake(Verden& v, By& b, int n) { int d = 0; for (; d < n; ++d) { std::vector<size_t> hvor; for (size_t i = 0; i < b.folk.size(); ++i) if (!Voksen(b.folk[i])) hvor.push_back(i); if (hvor.empty()) break; b.folk.erase(b.folk.begin() + long(hvor[size_t(Slump(v.rng, int(hvor.size())))])); } v.doede += d; return d; }
static int Uskyldige(const Folkeflokk& f) { return int(std::count_if(f.begin(), f.end(), [](const Innbygger& p) { return !Voksen(p); })); }
// Barn og gamle som ble rammet i et slag ingen så. Skjer sjelden, og bare når angriperne kom inn
static int Rammet(Verden& v, bool vant, bool skaan) { return vant && !skaan && Slump(v.rng, 5) == 0 ? 1 + (Slump(v.rng, 4) == 0) : 0; }

// ------------------------------------------------ flokkene
// En alliert by forteller alt den vet om byene rundt seg
static void Omegn(const Verden& v, Flokk& f, int by, int dag, const Bygda& vi) { for (const int i : v.byer[size_t(by)].naboer) if (v.byer[size_t(i)].lever) f.nytt.push_back({i, Bilde(v.byer[size_t(i)], dag - Reise(v, by, i, vi), false)}); }
static Flokk& Send(Verden& v, const Bygda& vi, Aerend a, int fra, int til, int folk)
{
	Flokk f; f.id = v.nesteFlokk++; f.aerend = a; f.fra = fra; f.til = til; f.folk = folk; f.gikk = vi.dag; f.framme = vi.dag + Reise(v, fra, til, vi); f.sett = fra == VI; if (fra != VI) { By& b = v.byer[size_t(fra)]; f.folk = TaUt(v, b, folk, true, &f.hvem); b.ute += f.folk; }
	if (fra != VI && til == VI)
	{
		f.nytt.push_back({fra, Bilde(v.byer[size_t(fra)], vi.dag, false)}); const auto& n = v.byer[size_t(fra)].naboer; const int i = n.empty() ? fra : n[size_t(Slump(v.rng, int(n.size())))]; // av og til vet de noe om en by til
		if (v.byer[size_t(fra)].alliert) Omegn(v, f, fra, vi.dag, vi);
		else if (i != fra && v.byer[size_t(i)].lever && v.Venn(fra, i) > 0) f.nytt.push_back({i, Bilde(v.byer[size_t(i)], vi.dag - Reise(v, fra, i, vi), false)});
	}
	v.flokker.push_back(f); return v.flokker.back();
}
static void Snu(const Verden& v, Flokk& f, const Bygda& vi) { if (f.fra == VI) { f.nytt = {{f.til, Bilde(v.byer[size_t(f.til)], vi.dag, true)}}; if (v.byer[size_t(f.til)].alliert) Omegn(v, f, f.til, vi.dag, vi); } f.hjem = true; f.gikk = vi.dag; f.framme = vi.dag + Reise(v, f.til, f.fra, vi); }
static void Last(By& b, Flokk& f, Gods g, int n) { n = std::clamp(n, 0, b.lager[g]); b.lager[g] -= n; f.gods[g] += n; }

// Bytter alt flokken har med mot det den vil ha. En by gir aldri bort mat den trenger selv
static void Bytt(By& b, Flokk& f, const Bygda& vi)
{
	long long verdi = 0; int plass = f.folk * BAERER; for (int g = 0; g < GODS; ++g) { verdi += 1LL * f.gods[g] * Verdi(b, Gods(g), vi.vinter); }
	const int har = f.vil == Mat ? b.lager[Mat] - b.MatPerDag() * 3 : b.lager[f.vil] - 20, n = int(std::min<long long>({verdi * (f.fra == VI && b.alliert ? BYTTE_ALLIERT : BYTTE) / 100 / Verdi(b, f.vil, vi.vinter), std::max(0, har), plass}));
	if (n <= 0) return; // ingen handel. Flokken tar varene med hjem igjen
	const int igjen = f.gods[f.vil]; for (int g = 0; g < GODS; ++g) { b.lager[g] += f.gods[g]; f.gods[g] = 0; }
	b.lager[f.vil] -= std::min(n + igjen, b.lager[f.vil]); f.gods[f.vil] = n + igjen;
}

// Bygda har angrepet en by
static void Uvenner(Verden& v, int by, int uskyldige) // uskyldige: barn og gamle bygda drepte. Det glemmer ingen
{
	By& b = v.byer[size_t(by)]; b.tillit = Klem(b.tillit - 60 - uskyldige * 20); b.hat = std::min(100, b.hat + uskyldige * 40); b.fred = 0; b.skatt = 0; // de andre byene hører om det, og liker det dårligere jo bedre venner de er med byen
	for (int i : b.naboer) if (v.byer[size_t(i)].lever) { By& c = v.byer[size_t(i)]; const int venn = v.Venn(i, by); c.tillit = Klem(c.tillit - (venn > VENN ? 25 : venn < UVENN && !uskyldige ? -10 : 10) - std::min(40, uskyldige * 15)); c.hat = std::min(100, c.hat + std::min(20, uskyldige * 8)); } // også uvennene deres synes det går for langt
}
static void Underkastet(By& b, const Bygda& vi) { b.skatt = vi.dag + AAR; b.fred = vi.dag + AAR; }
static void Forsynt(By& a, const Bygda& vi, bool vant) { a.fred = vi.dag + FRED; a.angrep = vi.dag; a.tillit = Klem(a.tillit + (vant ? 10 : 5)); }
static void Angriper(Flokk& f, const Bygda& vi, int by, std::vector<Nyhet>& ut) { f.slaass = f.sett = true; Nyhet n = Nytt(Nyhet::Angriper, by, vi.dag); n.flokk = f.id; n.tall = f.folk; n.hvem = f.hvem; ut.push_back(n); }

// En flokk fra bygda, eller en flokk på vei til den, er framme. Gir false når flokken er ferdig
static bool Framme(Verden& v, Flokk& f, const Bygda& vi, std::vector<Nyhet>& ut)
{
	if (f.hjem)
	{
		if (f.fra == VI)
		{
			Nyhet n = Nytt(f.aerend == Aerend::Fred && f.vant ? Nyhet::Fred : Nyhet::Hjem, f.til, vi.dag); n.flokk = f.id; n.tall = f.folk; n.doede = f.doede; n.skadde = f.skadde; n.brent = f.brent; n.uskyldige = f.uskyldige; n.vant = f.vant; n.ranet = f.ranet; for (int g = 0; g < GODS; ++g) { n.gods[g] = f.gods[g]; v.ut[g] += f.gods[g]; }
			const bool levde = v.vet[size_t(f.til)].lever; for (const auto& [by, nytt] : f.nytt) Fortell(v, by, nytt, ut);
			ut.push_back(n); if (levde && !v.vet[size_t(f.til)].lever) ut.push_back(Nytt(Nyhet::Forlatt, f.til, v.vet[size_t(f.til)].dag)); // de kom til tomme hus
			return false;
		}
		By& b = v.byer[size_t(f.fra)]; if (!b.lever) { const int ny = Naermeste(v, f.fra, true); if (ny < 0) { v.dro += f.folk; for (int g = 0; g < GODS; ++g) v.brukt[g] += f.gods[g]; } else { Tilbake(v.byer[size_t(ny)], f.hvem, 0); for (int g = 0; g < GODS; ++g) v.byer[size_t(ny)].lager[g] += f.gods[g]; } b.ute = 0; return false; }
		Tilbake(b, f.hvem, f.folk + f.doede); for (int g = 0; g < GODS; ++g) b.lager[g] += f.gods[g];
		return false;
	}
	if (f.aerend == Aerend::Nybyggere)
	{
		By& b = v.byer[size_t(f.til)]; By& fra = v.byer[size_t(f.fra)]; fra.ute = std::max(0, fra.ute - f.folk); const bool ny = !b.lever;
		if (ny) { const int gammel = b.forlatt; b.lever = true; b.grunnlagt = vi.dag; b.forlatt = gammel; b.hus = 1; b.jord = 1000; b.sult = b.kulde = b.syk = b.ute = 0; Lynne(v, f.til); b.kjenner = fra.kjenner; v.Venn(f.fra, f.til) = 50; }
		Tilbake(b, f.hvem, 0); for (int g = 0; g < GODS; ++g) b.lager[g] += f.gods[g];
		return false;
	}
	if (f.til != VI)
	{
		By& b = v.byer[size_t(f.til)];
		if (f.fra == VI)
		{
			if (!b.lever) { Snu(v, f, vi); return true; } // tomme hus. Det får man vite når de kommer hjem
			b.kjenner = true; if (f.aerend == Aerend::Bud) { Snu(v, f, vi); return true; }
			if (f.aerend == Aerend::Vern) // de venter på angrepet, og slåss når det kommer, se under
			{
				if (vi.dag < f.gikk + Reise(v, VI, f.til, vi) + BLIR || std::any_of(v.flokker.begin(), v.flokker.end(), [&](const Flokk& q) { return q.aerend == Aerend::Angrep && q.til == f.til && !q.hjem; })) { f.vist = true; f.framme = vi.dag + 1; return true; }
				b.tillit = Klem(b.tillit + VERNET / 3); Snu(v, f, vi); return true;
			}
			if (f.aerend == Aerend::Laan)
			{
				if (!f.vist) { f.vist = true; f.framme = vi.dag + LAAN_DAGER; return true; }
				const int n = f.folk * LAAN_MAT * LAAN_DAGER; b.lager[Mat] += n; v.laget[Mat] += n; b.tillit = Klem(b.tillit + LAAN_TILLIT); Snu(v, f, vi); return true;
			}
			if (f.aerend == Aerend::Hjelp) { long long verdi = 0; for (int g = 0; g < GODS; ++g) { verdi += 1LL * f.gods[g] * Verdi(b, Gods(g), vi.vinter); b.lager[g] += f.gods[g]; f.gods[g] = 0; } b.tillit = Klem(b.tillit + int(std::min(40LL, verdi / (20LL * std::max(10, b.Folk())))) + 2); }
			else if (f.aerend == Aerend::Fred) // de vil ha mer jo sintere og sterkere de er. Sier de nei, tar flokken varene med hjem
			{
				long long verdi = 0; for (int g = 0; g < GODS; ++g) verdi += 1LL * f.gods[g] * Verdi(b, Gods(g), vi.vinter);
				if ((f.vant = verdi >= 100LL * b.Krigere() * std::max(1, 2 - b.tillit / 25) * (100 + b.hat) / 100)) { for (int g = 0; g < GODS; ++g) { b.lager[g] += f.gods[g]; f.gods[g] = 0; } b.fred = std::max(b.fred, vi.dag + AAR); b.angrep = 0; b.tillit = std::max(b.tillit, UVENN + 5); if (v.krav.by == f.til) v.krav = {}; }
			}
			else if (f.aerend == Aerend::Handel && b.tillit <= 2 * UVENN && !(b.skatt > vi.dag)) { f.ranet = true; for (int g = 0; g < GODS; ++g) { b.lager[g] += f.gods[g]; f.gods[g] = 0; } } // de tar varene og jager dem hjem. En gave eller en bønn om fred får komme fram
			else if (f.aerend == Aerend::Handel) { int foer[GODS]; std::copy_n(f.gods, int(GODS), foer); Bytt(b, f, vi); if (!std::equal(foer, foer + GODS, f.gods)) b.tillit = Klem(b.tillit + 3); }
			else if (vi.kart) { Angriper(f, vi, f.til, ut); return true; }
			else
			{
				const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, Forsvar(b), uint32_t(Slump(v.rng, 1 << 30))); f.vant = k.vant; f.doede = k.doedeA; f.skadde = k.skaddeA; f.folk -= k.doedeA; v.doede += TaUt(v, b, k.doedeB, true); f.uskyldige = RamSvake(v, b, Rammet(v, k.vant, f.skaan));
				Uvenner(v, f.til, f.uskyldige); if (k.doedeB + f.uskyldige) Etterlatte(v, f.til, 1 + (f.uskyldige > 0), vi.dag); f.brent = Brenn(v, b.hus, k.vant); b.hus -= f.brent;
				if (k.vant) { int tar[GODS]; Plyndre(b.lager, f.folk * BAERER, 50, tar); for (int g = 0; g < GODS; ++g) { b.lager[g] -= tar[g]; f.gods[g] += tar[g]; } Underkastet(b, vi); }
			}
			Snu(v, f, vi); return true;
		}
		By& a = v.byer[size_t(f.fra)]; if (!b.lever) { Snu(v, f, vi); return true; }
		if (f.aerend == Aerend::Handel) { Bytt(b, f, vi); { int& n = v.Venn(f.fra, f.til); n = Klem(n + 4); } if (Slump(v.rng, 6) == 0) a.kjenner = b.kjenner = a.kjenner || b.kjenner; }
		else if (f.aerend == Aerend::Angrep)
		{
			// de fra bygda som er der for å hjelpe, står sammen med dem, og kan falle som de andre
			Side vern = Forsvar(b); Flokk* vaare = nullptr; for (Flokk& q : v.flokker) if (q.fra == VI && q.til == f.til && q.aerend == Aerend::Vern && !q.hjem && (q.vist || q.framme <= vi.dag) && q.folk > 0) vaare = &q;
			if (vaare) { vern.folk += vaare->folk; vern.vakter += vaare->folk / 2; vern.tapbare += vaare->folk; }
			const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, vern, uint32_t(Slump(v.rng, 1 << 30))); int falt = 0, saaret = 0;
			if (vaare) { int igjen = vern.folk; for (int i = 0; i < k.doedeB + k.skaddeB; ++i, --igjen) if (Slump(v.rng, igjen) < vaare->folk - falt - saaret) ++(i < k.doedeB && falt < vaare->folk / 2 ? falt : saaret); } // aldri mer enn halvparten av dem
			f.vant = k.vant; f.doede += k.doedeA; f.folk -= k.doedeA; Fjern(v, f.hvem, k.doedeA); v.doede += k.doedeA + TaUt(v, b, k.doedeB - falt, true); RamSvake(v, b, Rammet(v, k.vant, false));
			const int brent = Brenn(v, b.hus, k.vant); b.hus -= brent;
			if (vaare || b.alliert) { Nyhet h = Nytt(Nyhet::Hosdem, f.fra, vi.dag); h.annen = f.til; h.vant = k.vant; h.brent = brent; h.doede = falt; h.skadde = saaret; if (vaare) h.flokk = vaare->id; ut.push_back(h); }
			if (vaare) { vaare->folk -= falt; vaare->doede += falt; vaare->skadde += saaret; vaare->vant = !k.vant; b.tillit = Klem(b.tillit + VERNET); if (a.kjenner) a.tillit = Klem(a.tillit - FIENDENS); Snu(v, *vaare, vi); }
			if (k.vant) { int tar[GODS]; Plyndre(b.lager, f.folk * BAERER, 50, tar); for (int g = 0; g < GODS; ++g) { b.lager[g] -= tar[g]; f.gods[g] += tar[g]; } }
			int& venn = v.Venn(f.fra, f.til); venn = Klem(venn - 25); Nyhet n = Nytt(Nyhet::Krig, f.fra, vi.dag); n.annen = f.til; n.vant = k.vant; if (v.vet[size_t(f.fra)].dag >= 0 && v.vet[size_t(f.til)].dag >= 0) v.rykter.push_back(n);
		}
		Snu(v, f, vi); return true;
	}
	// framme i bygda. Den som kommer, har nytt om sin egen by og om de byene den kjenner best
	By& a = v.byer[size_t(f.fra)]; f.sett = true;
	if (f.aerend != Aerend::Angrep)
	{
		for (const auto& [by, nytt] : f.nytt) Fortell(v, by, nytt, ut);
		// gamle nyheter fra byer spilleren har hørt om
		std::erase_if(v.rykter, [&](const Nyhet& n) { if (n.dag > f.gikk || v.vet[size_t(n.by)].dag < 0 || (n.annen >= 0 && v.vet[size_t(n.annen)].dag < 0)) return false; if (n.slag == Nyhet::Forlatt) { const bool levde = v.vet[size_t(n.by)].lever; Laer(v, n.by, {n.dag, false, false, 0, 0, 0, 0}); if (!levde || v.vet[size_t(n.by)].lever) return true; /* vi vet det alt, eller noe nyere */ } ut.push_back(n); return true; });
	}
	if (f.aerend == Aerend::Hjelp) { Nyhet n = Nytt(Nyhet::Hjelper, f.fra, vi.dag); for (int g = 0; g < GODS; ++g) { n.gods[g] = f.gods[g]; v.ut[g] += f.gods[g]; f.gods[g] = 0; } ut.push_back(n); }
	else if (f.aerend == Aerend::Handel)
	{
		// de har med det de har for mye av, og vil ha det bygda har mest av. Varene er med tilbake hvis ingen vil handle
		int har = 0, vil = -1; for (int g = 1; g < GODS; ++g) if (f.gods[g] > f.gods[har]) har = g;
		for (int g = 0; g < GODS; ++g) if (g != har && vi.lager[g] > (g == Mat ? vi.folk * MAT_VOKSEN * 3 : 12) && (vil < 0 || Verdi(a, Gods(g), vi.vinter) > Verdi(a, Gods(vil), vi.vinter))) vil = g;
		if (vil >= 0 && f.gods[har] > 0 && v.tilbud.by < 0)
		{
			const int gir = int(1LL * f.gods[har] * Verdi(a, Gods(har), vi.vinter) * (a.alliert ? PRIS_ALLIERT : a.tillit > VENN ? VENNEPRIS : PRIS) / (100 * Verdi(a, Gods(vil), vi.vinter))); const int tak = std::min({vi.lager[vil] / 3, f.folk * BAERER, std::max(1, gir)});
			if (tak > 0) { Tilbud t; t.by = f.fra; t.faar = har; t.faarAntall = std::max(1, f.gods[har] * tak / std::max(1, gir)); t.gir = vil; t.girAntall = tak; t.frist = vi.dag + 1; t.faarAntall = std::min(t.faarAntall, f.gods[har]); v.tilbud = t; Nyhet n = Nytt(Nyhet::Handler, f.fra, vi.dag); n.flokk = f.id; n.tall = f.folk; n.hvem = f.hvem; n.gods[har] = t.faarAntall; n.gods[vil] = -t.girAntall; ut.push_back(n); f.framme = vi.dag + 1; return true; }
		}
		if (v.tilbud.by == f.fra) v.tilbud = {};
		else if (!f.vist) { f.vist = true; f.framme = vi.dag + 1; Nyhet n = Nytt(Nyhet::Besok, f.fra, vi.dag); n.flokk = f.id; n.tall = f.folk; n.hvem = f.hvem; ut.push_back(n); return true; }
	}
	else if (f.aerend == Aerend::Levering) { if (!f.vist) { f.vist = true; f.framme = vi.dag + 1; return true; } } // Byhandel bytter varene. De venter til neste morgen
	else if (f.aerend == Aerend::Laan) { if (!f.vist) { f.vist = true; f.framme = vi.dag + LAAN_DAGER; return true; } }
	else if (f.aerend == Aerend::Vern) { if (std::any_of(v.flokker.begin(), v.flokker.end(), [](const Flokk& q) { return q.aerend == Aerend::Angrep && q.til == VI && !q.hjem; })) { f.vist = true; f.framme = vi.dag + 1; return true; } } // de blir til det er over
	else if (vi.kart) { Angriper(f, vi, f.fra, ut); return true; }
	else
	{
		const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, {vi.voksne, vi.vakter, vi.vern + (vi.varslet || f.sett ? 0 : -20), std::max(0, vi.voksne - tall::MINST_FOLK)}, uint32_t(Slump(v.rng, 1 << 30)));
		Nyhet n = Nytt(Nyhet::Angrepet, f.fra, vi.dag); n.flokk = f.id; n.tall = f.folk; n.vant = !k.vant; n.doede = k.doedeB; n.skadde = k.skaddeB; n.brent = Brenn(v, (vi.folk + 3) / 4, k.vant); n.uskyldige = std::min(Rammet(v, k.vant, false), std::max(0, vi.folk - vi.voksne)); n.doede += n.uskyldige; f.doede += k.doedeA; f.folk -= k.doedeA; Fjern(v, f.hvem, k.doedeA); f.vant = k.vant; v.doede += k.doedeA; n.hvem = f.hvem;
		if (n.doede && !f.hvem.empty()) { Rival q; q.hvem = f.hvem[size_t(Slump(v.rng, int(f.hvem.size())))]; q.by = f.fra; q.siden = vi.dag; q.drap = 1; q.uskyldige = n.uskyldige > 0; NyRival(v, q); }
		if (k.vant) { int tar[GODS]; Plyndre(vi.lager, f.folk * BAERER, 35, tar); for (int g = 0; g < GODS; ++g) { n.gods[g] = -tar[g]; f.gods[g] += tar[g]; v.inn[g] += tar[g]; } }
		Forsynt(a, vi, k.vant); ut.push_back(n);
	}
	Snu(v, f, vi); return true;
}

bool Avgjort(Verden& v, const Bygda& vi, int id, const Utfall& u)
{
	const auto it = std::find_if(v.flokker.begin(), v.flokker.end(), [&](const Flokk& f) { return f.id == id && f.slaass; }); if (it == v.flokker.end()) return false;
	Flokk& f = *it; const bool oss = f.til == VI; By& b = v.byer[size_t(oss ? f.fra : f.til)]; Folkeflokk& hvem = oss ? f.hvem : b.folk;
	Folkeflokk borte = u.doede; borte.insert(borte.end(), u.fanger.begin(), u.fanger.end()); Folkeflokk igjen = hvem; // alle som er borte, må ha vært der, og bare én gang
	for (const Innbygger& p : borte) { const auto q = std::find_if(igjen.begin(), igjen.end(), [&](const Innbygger& c) { return Samme(c, p); }); if (q == igjen.end()) return false; igjen.erase(q); }
	if (u.vaare < 0 || u.saarede < 0 || u.brent < 0 || (!oss && (u.vaare > f.folk || u.brent > b.hus))) return false;
	for (int g = 0; g < GODS; ++g) if (u.gods[g] < 0 || (!oss && u.gods[g] > b.lager[g])) return false;
	for (const Gjerning& g : u.gjort) if (g.drap < 1 || g.uskyldige < 0 || g.uskyldige > g.drap || !Med(hvem, g.hvem)) return false;
	hvem = igjen; v.doede += (long long)(u.doede.size());
	std::erase_if(v.rivaler, [&](const Rival& r) { return Med(borte, r.hvem); }); // falt eller tatt til fange. Det er over
	for (const Gjerning& g : u.gjort) if (!Med(borte, g.hvem)) { Rival r; r.hvem = g.hvem; r.by = oss ? f.fra : f.til; r.siden = vi.dag; r.drap = g.drap; r.uskyldige = g.uskyldige; NyRival(v, r); }
	 v.dro += (long long)(u.fanger.size()); f.vant = u.vant; f.slaass = false;
	if (oss) { f.folk -= int(borte.size()); f.doede += int(borte.size()); for (int g = 0; g < GODS; ++g) { f.gods[g] += u.gods[g]; v.inn[g] += u.gods[g]; } Forsynt(b, vi, u.vant); if (v.vet[size_t(f.fra)].dag < 0) Laer(v, f.fra, Bilde(b, vi.dag, false)); /* nå vet alle hvem de er */ Mener(v, f.fra); }
	else
	{
		f.folk -= u.vaare; f.doede += u.vaare; f.skadde = u.saarede; f.brent = u.brent; b.hus -= u.brent; f.uskyldige = Uskyldige(u.doede); Uvenner(v, f.til, f.uskyldige); if (!u.doede.empty()) Etterlatte(v, f.til, 1 + (f.uskyldige > 0), vi.dag); if (u.vant) Underkastet(b, vi);
		for (int g = 0; g < GODS; ++g) { b.lager[g] -= u.gods[g]; f.gods[g] += u.gods[g]; }
	}
	Snu(v, f, vi); return true;
}

// ------------------------------------------------ byene mot hverandre
static void Mellom(Verden& v, int nr, const Bygda& vi)
{
	By& a = v.byer[size_t(nr)]; const int vinter = vi.tid == 3; if (a.Voksne() < 6 || a.syk) return;
	const bool trangt = a.Folk() >= DELE && (a.jord < 800 || a.Voksne() > LAND[int(a.biom)].jord);
	if (trangt && !vinter && vi.tid < 2 && Slump(v.rng, 8) == 0) // noen drar ut og bygger nytt, gjerne der noen har bodd før
	{
		const int ny = Naermeste(v, nr, false); bool tatt = ny < 0; for (const Flokk& f : v.flokker) tatt |= f.aerend == Aerend::Nybyggere && f.til == ny;
		if (!tatt) { Flokk& f = Send(v, vi, Aerend::Nybyggere, nr, ny, NYE); Last(a, f, Mat, a.lager[Mat] / 3); Last(a, f, Ved, a.lager[Ved] / 4); Last(a, f, Stein, 12); return; }
	}
	if (a.naboer.empty() || a.ute || Slump(v.rng, 3)) return;
	const int til = a.naboer[size_t(Slump(v.rng, int(a.naboer.size())))]; if (!v.byer[size_t(til)].lever) return;
	By& b = v.byer[size_t(til)]; int& venn = v.Venn(nr, til); if (venn && Slump(v.rng, 6) == 0) venn += venn < 0 ? 1 : -1;
	if (!vinter && venn > UVENN && Slump(v.rng, 300) < a.handel) // handel: gir av det de har mest av, og ber om det de trenger mest
	{
		int har = 0, vil = 0; for (int g = 1; g < GODS; ++g) { if (Verdi(a, Gods(g), vi.vinter) * 100 / VERDI[g] < Verdi(a, Gods(har), vi.vinter) * 100 / VERDI[har]) har = g; if (Verdi(a, Gods(g), vi.vinter) * 100 / VERDI[g] > Verdi(a, Gods(vil), vi.vinter) * 100 / VERDI[vil]) vil = g; }
		if (har != vil && Verdi(a, Gods(har), vi.vinter) < VERDI[har]) { const int n = std::min(4, a.Voksne() / 5); if (n > 0) { Flokk& f = Send(v, vi, Aerend::Handel, nr, til, n); f.vil = Gods(vil); Last(a, f, Gods(har), std::min(n * BAERER, a.lager[har] / 3)); } }
	}
	else if (Slump(v.rng, 700) < (a.stridslyst > 60 ? a.stridslyst - 50 : 0) + (a.sult || Forraad(a) == 0 ? 25 : 0) + (venn < UVENN ? 15 : 0) && venn < VENN && Forraad(b) > 0)
	{
		const int n = a.Krigere(); if (n * 2 < b.Voksne()) return; // går ikke mot noen som er mye sterkere
		Send(v, vi, Aerend::Angrep, nr, til, n).vakter = n * (50 + a.stridslyst / 2) / 100;
	}
}

// ------------------------------------------------ byene mot bygda
void KallHjem(Verden& v, const Bygda& vi, int by)
{
	if (v.tilbud.by == by) v.tilbud = {};
	for (Flokk& f : v.flokker) if (f.fra == by && f.til == VI && !f.hjem && f.aerend != Aerend::Angrep)
	{
		if (f.vist || f.gikk + Reise(v, by, VI, vi) <= vi.dag) { Snu(v, f, vi); continue; }
		const int gaatt = vi.dag - f.gikk, igjen = f.framme - vi.dag; f.hjem = true; f.gikk = vi.dag - igjen; f.framme = vi.dag + gaatt; // midt på veien. De er like langt hjemmefra som de har gått
	}
}
static void Drar(Verden& v, int nr, const Bygda& vi, std::vector<Nyhet>& ut, bool varsel)
{
	By& a = v.byer[size_t(nr)]; const int n = std::min(a.Krigere(), std::max(3, vi.voksne * 2 / 3)); // aldri så mange at bygda ikke har en sjanse
	if (n >= 3) { KallHjem(v, vi, nr); Flokk& f = Send(v, vi, Aerend::Angrep, nr, VI, n); f.vakter = n * (50 + a.stridslyst / 2) / 100; if (varsel) { Nyhet t = Nytt(Nyhet::Truer, nr, vi.dag); t.tall = f.framme - vi.dag; ut.push_back(t); } TaMed(v, f, vi, ut, varsel); }
	a.tillit = Klem(a.tillit - 10); a.fred = std::max(a.fred, vi.dag + AAR / 2); if (varsel) Mener(v, nr);
}
static void MotBygda(Verden& v, int nr, const Bygda& vi, std::vector<Nyhet>& ut)
{
	By& a = v.byer[size_t(nr)]; if (Reise(v, nr, VI, vi) > NAER + 1) return; // for langt til at noen orker
	const auto forst = [&] { const auto langt = [&](const By& b) { return std::max(std::abs(b.x - vi.x), std::abs(b.y - vi.y)); }; for (const By& b : v.byer) if (b.lever && (b.kjenner || langt(b) < langt(a))) return false; return true; };
	if (!a.kjenner && vi.dag >= FORSTE && vi.tid != 3 && !a.ute && !a.syk && v.tilbud.by < 0 && forst()) // de i den nærmeste byen kommer og ser hvem som har flyttet inn
	{
		const int n = std::clamp(a.Voksne() / 5, 1, 3); int har = 0; for (int g = 1; g < GODS; ++g) if (a.lager[g] > a.lager[har]) har = g;
		if (a.Voksne() > 3 && a.lager[har] > 12) { a.kjenner = true; Flokk& f = Send(v, vi, Aerend::Handel, nr, VI, n); Last(a, f, Gods(har), std::min(n * BAERER, a.lager[har] / 3)); return; }
	}
	if (!a.kjenner) { if (vi.dag > AAR / 2 && Reise(v, nr, VI, vi) <= 2 && Slump(v.rng, HORER) == 0) a.kjenner = true; return; } // før eller siden ser noen røyken fra bygda
	if (a.hat && Slump(v.rng, AAR / 3) == 0) --a.hat; // omtrent tre i året
	const int vanlig = 10 - a.stridslyst / 5 - a.hat; if (a.tillit != vanlig && Slump(v.rng, 4) == 0) a.tillit += a.tillit < vanlig ? 1 : -1; // gammelt nag og gammel takk blekner
	if (a.skatt > vi.dag && vi.dag % tall::AARSDAGER == 0 && !a.sult) { const auto s = vi.skattdel.find(nr); const int del = s == vi.skattdel.end() ? SKATTDEL : s->second; Nyhet n = Nytt(Nyhet::Skatt, nr, vi.dag); for (int g = 0; g < GODS; ++g) { n.gods[g] = del ? a.lager[g] / del : 0; a.lager[g] -= n.gods[g]; v.ut[g] += n.gods[g]; } a.tillit = Klem(a.tillit - 2); if (n.gods[Mat] + n.gods[Ved] + n.gods[Stein]) { a.kjenner = true; Fortell(v, nr, Bilde(a, vi.dag, false), ut); ut.push_back(n); } } // de som bærer varene hit, forteller hvordan det er der
	bool ute = a.ute > 0 || a.syk > 0 || a.Voksne() < 6; for (const Flokk& f : v.flokker) ute |= f.til == VI && f.fra == nr; if (ute) return;
	const bool nod = vi.lager[Mat] < vi.folk * MAT_VOKSEN;
	if (nod && a.tillit >= VENN && Forraad(a) == 2) { const int n = std::min(6, a.Voksne() / 3); Flokk& f = Send(v, vi, Aerend::Hjelp, nr, VI, n); Last(a, f, Mat, std::min(n * BAERER, a.lager[Mat] / 3)); return; }
	if (a.tillit > UVENN && !a.Angrepnylig(vi.dag) && v.tilbud.by < 0 && v.krav.by != nr /* også om vinteren, for da er det minst å velge */ && Slump(v.rng, BESOK) < a.handel + a.tillit / 2 + (a.alliert ? OFTERE : 0))
	{
		int har = 0; for (int g = 1; g < GODS; ++g) if (Verdi(a, Gods(g), vi.vinter) * 100 / VERDI[g] < Verdi(a, Gods(har), vi.vinter) * 100 / VERDI[har]) har = g;
		const int n = std::min(4, a.Voksne() / 5); if (n > 0 && a.lager[har] > 30) { Flokk& f = Send(v, vi, Aerend::Handel, nr, VI, n); Last(a, f, Gods(har), std::min(n * BAERER, a.lager[har] / 3)); return; }
	}
	// krav: bare fra noen med en grunn, bare ett om gangen, og aldri det første året
	const int grunn = (a.tillit < 2 * UVENN ? 150 : a.tillit < UVENN ? 40 : 0) + (Forraad(a) == 0 ? 25 : 0) + (a.stridslyst > 60 ? a.stridslyst - 55 : 0) + a.hat / 2 + [&] { int n = 0; for (const Rival& r : v.rivaler) n += r.by == nr && Voksen(r.hvem); return n * 40; }();
	if (!vi.krig || v.krav.by >= 0 || vi.dag < RO_START || vi.dag < a.fred || vi.dag < v.sistTrussel + AAR / 2 || a.tillit >= VENN || !grunn || vi.folk < 6 || Slump(v.rng, 1200) >= grunn) return;
	// har ingen fra bygda vært der eller hørt noe på et halvt år, vet de at ingen ser dem komme, og sier ikke fra først
	if (v.vet[size_t(nr)].dag >= 0 && a.tillit <= UVENN && vi.dag - v.vet[size_t(nr)].dag > STILLE) { v.sistTrussel = vi.dag; Drar(v, nr, vi, ut, false); return; }
	Krav k; k.by = nr; k.frist = vi.dag + FRIST; int sum = 0; for (int g = 0; g < GODS; ++g) sum += k.gods[g] = std::min(vi.lager[g] / 5, a.Krigere() * BAERER / 2); if (!sum) return;
	v.krav = k; v.sistTrussel = vi.dag; Fortell(v, nr, Bilde(a, vi.dag, false), ut);
	Nyhet n = Nytt(Nyhet::Krever, nr, vi.dag); n.tall = FRIST; for (int g = 0; g < GODS; ++g) n.gods[g] = -k.gods[g]; ut.push_back(n);
}

// Folk utenfra slår seg ned der det er tomt
static void Slaaned(Verden& v, int i, int dag) { By& b = v.byer[size_t(i)]; b.lever = true; b.grunnlagt = dag; b.hus = 3; b.jord = 1000; b.sult = b.kulde = b.syk = b.ute = 0; Lynne(v, i); Folkesett(v, b, NYE); v.kom += NYE; Lag(v, b, Mat, 160); Lag(v, b, Ved, 120); Lag(v, b, Stein, 12); }
static void Aaret(Verden& v) { const int felles = 75 + Slump(v.rng, 46); for (By& b : v.byer) b.avling = std::clamp(felles + Slump(v.rng, 41) - 20, 55, 135); } // gode og dårlige år rammer alle, men ikke likt

std::vector<Nyhet> NyMorgen(Verden& v, const Bygda& vi)
{
	std::vector<Nyhet> ut; const int antall = int(v.byer.size()); if (!antall) return ut;
	if (vi.tid == 0 && vi.dag % tall::AARSDAGER == 0) Aaret(v);
	for (int i = 0; i < antall; ++i) if (v.byer[size_t(i)].lever) Dag(v, i, vi);
	for (Flokk& f : v.flokker) for (Innbygger& p : f.hvem) ++p.alder;
	Rivaler(v, vi, ut);
	// de som er framme. Send legger til flokker, så gå etter plassen
	for (size_t i = 0; i < v.flokker.size();) { Flokk f = v.flokker[i]; if (f.framme > vi.dag || f.slaass) { ++i; continue; } const bool mer = Framme(v, f, vi, ut); if (mer) v.flokker[i++] = f; else v.flokker.erase(v.flokker.begin() + long(i)); }
	if (v.krav.by >= 0 && vi.dag >= v.krav.frist) // fristen er ute, eller bygda sa nei. Nå går de
	{
		Drar(v, v.krav.by, vi, ut, true); v.krav = {};
	}
	const int forst = Slump(v.rng, antall); for (int k = 0; k < antall; ++k) { const int i = (forst + k) % antall; if (!v.byer[size_t(i)].lever) continue; Mellom(v, i, vi); MotBygda(v, i, vi, ut); }
	// et tomt land fylles igjen, men sakte
	int lever = 0; for (const By& b : v.byer) lever += b.lever;
	if (vi.tid < 2 && Slump(v.rng, 80) < antall - 2 * lever) { const int i = Slump(v.rng, antall); if (!v.byer[size_t(i)].lever) Slaaned(v, i, vi.dag); }
	if (v.rykter.size() > 40) v.rykter.erase(v.rykter.begin(), v.rykter.end() - 40);
	// flyktninger kommer selv til bygda og sier hva som skjer
	std::erase_if(v.rykter, [&](const Nyhet& n) { if (n.slag != Nyhet::Flyktninger) return false; Fortell(v, n.by, Bilde(v.byer[size_t(n.by)], n.dag, false), ut); ut.push_back(n); return true; });
	return ut;
}

// ------------------------------------------------ det spilleren gjør
static bool Finnes(const Verden& v, int by) { return by >= 0 && by < int(v.byer.size()); }
static bool Kan(const Verden& v, const Bygda& vi, int by, int folk) { return Finnes(v, by) && v.vet[size_t(by)].dag >= 0 && folk > 0 && folk < vi.voksne; } // noen må bli hjemme

bool Se(Verden& v, int by, int dag) { if (!Finnes(v, by)) return false; const bool ny = !v.vet[size_t(by)].sett; Laer(v, by, Bilde(v.byer[size_t(by)], dag, true)); if (v.byer[size_t(by)].lever) v.byer[size_t(by)].kjenner = true; return ny; }
bool SeFlokk(Verden& v, int id) { for (Flokk& f : v.flokker) if (f.id == id && !f.sett) { f.sett = true; return true; } return false; }

static bool Baer(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk, Aerend a, Gods vil)
{
	int sum = 0; for (int g = 0; g < GODS; ++g) { if (gods[g] < 0 || gods[g] > vi.lager[g]) return false; sum += gods[g]; }
	if (!Kan(v, vi, by, folk) || !sum || sum > folk * BAERER) return false;
	Flokk& f = Send(v, vi, a, VI, by, folk); f.vil = vil; for (int g = 0; g < GODS; ++g) { f.gods[g] = gods[g]; v.inn[g] += gods[g]; } return true;
}
bool Gave(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk) { return Baer(v, vi, by, gods, folk, Aerend::Hjelp, Mat); }
bool Handle(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk, Gods vil) { return vil >= 0 && vil < GODS && !gods[vil] && Baer(v, vi, by, gods, folk, Aerend::Handel, vil); }
bool Angrip(Verden& v, const Bygda& vi, int by, int folk, int vakter, int utstyr, bool skaan)
{
	if (!Kan(v, vi, by, folk) || vakter < 0 || vakter > std::min(folk, vi.vakter) || utstyr < 0 || utstyr > 200 || !vi.krig || !vi.angrep) return false;
	Flokk& f = Send(v, vi, Aerend::Angrep, VI, by, folk); f.vakter = vakter; f.utstyr = utstyr; f.skaan = skaan; return true;
}
bool SluttFred(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk) { return Baer(v, vi, by, gods, folk, Aerend::Fred, Mat); }

bool Bud(Verden& v, const Bygda& vi, int by) { if (!Kan(v, vi, by, 1)) return false; Send(v, vi, Aerend::Bud, VI, by, 1); return true; }

int SendAvtalt(Verden& v, const Bygda& vi, int by, Gods g, int antall)
{
	if (!Finnes(v, by) || antall <= 0) return -1; By& b = v.byer[size_t(by)]; const int n = (antall + BAERER - 1) / BAERER;
	if (!b.lever || b.syk || b.sult || b.tillit <= UVENN || b.Voksne() < n + 4 || b.lager[g] - antall < (g == Mat ? b.MatPerDag() * 3 : 0)) return -1;
	Flokk& f = Send(v, vi, Aerend::Levering, by, VI, n); Last(b, f, g, antall); return f.id;
}
int SendLaan(Verden& v, const Bygda& vi, int by, int antall)
{
	if (!Finnes(v, by) || antall <= 0) return 0; const By& b = v.byer[size_t(by)]; if (!b.lever || b.Voksne() < antall + 4) return 0;
	Flokk& f = Send(v, vi, Aerend::Laan, by, VI, antall); f.sett = true; return f.folk;
}
bool SendArbeid(Verden& v, const Bygda& vi, int by, int antall) { if (!Kan(v, vi, by, antall)) return false; Send(v, vi, Aerend::Laan, VI, by, antall); return true; }
int SendVern(Verden& v, const Bygda& vi, int by, int antall)
{
	if (!Finnes(v, by) || antall <= 0 || !v.byer[size_t(by)].lever || antall > v.byer[size_t(by)].Krigere()) return 0;
	Flokk& f = Send(v, vi, Aerend::Vern, by, VI, antall); f.vakter = f.folk; f.sett = true; return f.folk;
}
void Opproer(Verden& v, const Bygda& vi, int by, std::vector<Nyhet>& ut) { if (!Finnes(v, by) || !v.byer[size_t(by)].lever) return; By& b = v.byer[size_t(by)]; b.skatt = b.fred = 0; b.tillit = std::min(b.tillit, 2 * UVENN); Drar(v, by, vi, ut, true); }
void Frigi(Verden& v, int by, int tillit) { if (!Finnes(v, by)) return; By& b = v.byer[size_t(by)]; b.skatt = 0; b.tillit = Klem(b.tillit + tillit); }
int SendMot(Verden& v, const Bygda& vi, int fra, int til)
{
	if (!Finnes(v, fra) || !Finnes(v, til) || fra == til) return -1; By& a = v.byer[size_t(fra)]; const int n = a.Krigere(); if (!a.lever || a.syk || a.Voksne() < 6 || !v.byer[size_t(til)].lever) return -1;
	Flokk& f = Send(v, vi, Aerend::Angrep, fra, til, n); f.vakter = n * (50 + a.stridslyst / 2) / 100; return f.id;
}
int SendBistand(Verden& v, const Bygda& vi, int by, int antall)
{
	if (!Kan(v, vi, by, antall)) return -1;
	Flokk& f = Send(v, vi, Aerend::Vern, VI, by, antall); f.vakter = f.folk; return f.id;
}
bool FaltHosOss(Verden& v, int by, const Innbygger& hvem)
{
	for (Flokk& f : v.flokker) if (f.aerend == Aerend::Vern && f.fra == by) for (size_t i = 0; i < f.hvem.size(); ++i) if (Samme(f.hvem[i], hvem)) { f.hvem.erase(f.hvem.begin() + long(i)); --f.folk; f.vakter = f.folk; ++f.doede; ++v.doede; return true; }
	return false;
}
bool Lever(Verden& v, const Bygda& vi, int flokk, Gods gir, int antall)
{
	if (antall <= 0 || vi.lager[gir] < antall) return false;
	for (Flokk& f : v.flokker) if (f.id == flokk && f.aerend == Aerend::Levering && f.til == VI && !f.hjem && f.vist)
	{
		for (int g = 0; g < GODS; ++g) { v.ut[g] += f.gods[g]; f.gods[g] = 0; } f.gods[gir] = antall; v.inn[gir] += antall; By& a = v.byer[size_t(f.fra)]; a.tillit = Klem(a.tillit + 3); Mener(v, f.fra); Snu(v, f, vi); return true;
	}
	return false;
}
void Mistet(Verden& v, int by, int tillit) { By& b = v.byer[size_t(by)]; b.tillit = Klem(b.tillit - tillit); Mener(v, by); }
bool TaImot(Verden& v, const Bygda& vi)
{
	const Tilbud t = v.tilbud; if (t.by < 0 || vi.dag > t.frist || vi.lager[t.gir] < t.girAntall) return false;
	for (Flokk& f : v.flokker) if (f.fra == t.by && f.til == VI && !f.hjem && f.aerend == Aerend::Handel && f.gods[t.faar] >= t.faarAntall) { f.gods[t.faar] -= t.faarAntall; v.ut[t.faar] += t.faarAntall; f.gods[t.gir] += t.girAntall; v.inn[t.gir] += t.girAntall; By& a = v.byer[size_t(t.by)]; a.tillit = Klem(a.tillit + 4); Mener(v, t.by); v.tilbud = {}; Snu(v, f, vi); return true; }
	return false;
}
bool Betal(Verden& v, const Bygda& vi)
{
	const Krav k = v.krav; if (k.by < 0 || k.svart) return false; for (int g = 0; g < GODS; ++g) if (vi.lager[g] < k.gods[g]) return false;
	By& a = v.byer[size_t(k.by)]; for (int g = 0; g < GODS; ++g) { a.lager[g] += k.gods[g]; v.inn[g] += k.gods[g]; } a.fred = vi.dag + FRED; a.tillit = Klem(a.tillit + 5); Mener(v, k.by); v.krav = {}; return true;
}
std::optional<Innbygger> Flytt(Verden& v, int by, uint32_t slump, const Folkeflokk& bli)
{
	if (by < 0 || by >= int(v.byer.size()) || !v.byer[size_t(by)].lever) return {};
	Folkeflokk& f = v.byer[size_t(by)].folk; std::vector<size_t> kan;
	for (size_t i = 0; i < f.size(); ++i) if (f[i].alder >= VOKSEN && f[i].alder < GAMMEL / 2 && !ErRival(v, f[i]) && std::none_of(bli.begin(), bli.end(), [&](const Innbygger& p) { return p.fro == f[i].fro && p.nr == f[i].nr; })) kan.push_back(i);
	if (kan.empty()) return {};
	const size_t i = kan[slump % kan.size()]; const Innbygger ut = f[i]; f.erase(f.begin() + long(i)); ++v.dro; return ut;
}
int TaMed(Verden& v, int by, Gods g, int n) { int& l = v.byer[size_t(by)].lager[g]; n = std::clamp(n, 0, l / 10); l -= n; v.ut[g] += n; return n; }
void FlyttTilbake(Verden& v, int by, const Innbygger& hvem) { v.byer[size_t(by)].folk.push_back(hvem); ++v.kom; }

bool Besok(Verden& v, const Bygda& vi, int by, Aerend a, int folk, std::vector<Nyhet>& ut, bool underveis)
{
	if (!Finnes(v, by) || folk < 1 || (a == Aerend::Handel && v.tilbud.by >= 0)) return false;
	By& b = v.byer[size_t(by)]; if (!b.lever || b.Voksne() <= folk) return false;
	if (a == Aerend::Angrep) KallHjem(v, vi, by); b.kjenner = true; Flokk f = Send(v, vi, a, by, VI, folk); if (!underveis) f.framme = vi.dag;
	if (a == Aerend::Angrep) f.vakter = folk / 2;
	else { int har = Mat; for (int g = 1; g < GODS; ++g) if (a == Aerend::Handel && b.lager[g] > b.lager[har]) har = g; Last(b, f, Gods(har), std::min(folk * BAERER, b.lager[har] / 3)); }
	if (underveis || Framme(v, f, vi, ut)) v.flokker.back() = f; else v.flokker.pop_back();
	return true;
}

bool Unnskyld(Verden& v, const Bygda& vi, int by)
{
	if (by < 0 || by >= int(v.byer.size())) return false;
	By& b = v.byer[size_t(by)]; if (!b.lever || !b.kjenner || b.hat >= 50 || b.tillit <= -90) return false; // så mye kan ikke ett vennskap rette opp
	b.tillit = Klem(b.tillit + 15); b.hat = std::max(0, b.hat - 10); b.fred = std::max(b.fred, vi.dag + FRED); b.angrep = 0; if (v.krav.by == by) v.krav = {}; return true;
}
bool Nekt(Verden& v) { if (v.krav.by < 0 || v.krav.svart) return false; v.krav.svart = true; return true; } // fristen gjelder fortsatt, så det er tid til å gjøre seg klar

// ------------------------------------------------ steder å bo
static const char* NAVN[ALLE_BIOMER][3] = {{"Alderholt", "Fernwick", "Oakrest"}, {"Barleyford", "Larkfield", "Haymoor"}, {"Stonegarth", "Highcairn", "Greyledge"}, {"Reedwater", "Mistfen", "Heronsedge"}, {"Birchley", "Amberwood", "Hazelcombe"}, {"Saltmouth", "Gullhaven", "Shellwick"}, {"Frostholm", "Whitemere", "Coldharbour"}, {"Lilac Hollow", "Bloomstead", "Honeydale"}, {"Redgate", "Copperfall", "Dustwell"}, {"Cinderhope", "Emberfall", "Ashwick"}, {"Greatroot", "Mossgate", "Tallbarrow"}, {"Sandhaven", "Palmwell", "Sunrest"}, {"Vinehollow", "Rainmere", "Parrotwood"}, {"Warmwell", "Steamford", "Sulphur Springs"}, {"Whitepan", "Saltwick", "Flamingo Flats"}};
static const char* FORST[] = {"East", "North", "Kettle", "Wren", "Marl", "Thorn", "Winter", "Long", "Mill", "Fox", "Dun", "Crow", "Elm", "Raven", "Hollow", "Bright", "Goose", "Iron", "Willow", "Stag", "Candle", "Badger", "Clover", "Harrow", "Silver", "Tinder", "Otter", "Bramble", "Quarry", "Summer"};
static const char* SIST[] = {"mere", "wold", "brook", "field", "stead", "by", "bourne", "ford", "ridge", "ley", "marsh", "hurst", "worth", "gate", "well", "bridge", "combe", "holm", "den", "cross"};

static std::string Navn(const Verden& v, Biom biom, uint32_t s) // s er en kopi, så navnet aldri endrer fortiden
{
	const auto brukt = [&](const std::string& n) { return std::any_of(v.byer.begin(), v.byer.end(), [&](const By& b) { return b.navn == n; }); };
	for (int k = Slump(s, 3), i = 0; i < 3; ++i) if (const std::string n = NAVN[int(biom)][(k + i) % 3]; !brukt(n)) return n;
	constexpr int A = int(std::size(FORST)), B = int(std::size(SIST)); const int k = Slump(s, A * B); for (int i = 0; i < A * B; ++i) { const int j = (k + i * 7) % (A * B); if (const std::string n = std::string(FORST[j / B]) + SIST[j % B]; !brukt(n)) return n; }
	return "Town " + std::to_string(v.byer.size() + 1);
}
static uint32_t Miks(uint32_t a, int b) { a ^= uint32_t(b) * 0x9E3779B1u; Slump(a, 2); a = (a ^ (a >> 15)) * 0x2C1B3C6Du; a = (a ^ (a >> 12)) * 0x297A2D39u; return a ^ (a >> 15); }
static int Ned(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); } // deler og runder alltid nedover

// Finner et tørt sted i feltet der x, y ligger. Gir false når det er for vått
static bool Sted(const Kart& start, int x, int y, By& b)
{
	const int fx = Ned(x, FELTB) - 1, fy = Ned(y, FELTH) - 1, x0 = (fx + 1) * FELTB, y0 = (fy + 1) * FELTH; const Felt f = LagFelt(start, fx, fy); int best = -1, vaatt = 1 << 20;
	for (int j = 11; j < FELTH - 11; j += 3) for (int i = 15; i < FELTB - 15; i += 3) { int n = 0; for (int d = j - 10; d <= j + 10; ++d) for (int a = i - 14; a <= i + 14; ++a) n += f.vann[size_t(d) * FELTB + a] || f.vad[size_t(d) * FELTB + a]; if (n < vaatt) { vaatt = n; best = j * FELTB + i; } }
	if (best < 0 || vaatt > 40) return false;
	b.x = x0 + best % FELTB; b.y = y0 + best / FELTB; b.biom = f.Paa(best % FELTB, best / FELTB); return true;
}

// Setter inn en by og lever fortiden dens for seg selv, uten de andre byene. Derfor er den lik uansett når den blir til
static void NyBy(Verden& v, By b, const Bygda& vi, uint32_t s, bool bebodd)
{
	b.navn = Navn(v, b.biom, s); Verden w; w.rng = s; b.fro = Miks(Miks(v.fro, b.x), b.y) | 1u; w.byer = {b}; w.vet.resize(1); Lynne(w, 0); By& c = w.byer[0];
	if (bebodd)
	{
		const int dager = AAR * (4 + Slump(w.rng, 20)), idag = vi.tid == 3 ? AAR - vi.vinter + vi.dag % vi.vinter : vi.tid * tall::AARSDAGER + vi.dag % tall::AARSDAGER; const int n = 14 + Slump(w.rng, 14); c.lever = true; c.grunnlagt = vi.dag - dager; Folkesett(w, c, n); w.kom += n; c.hus = (n + 3) / 4;
		Lag(w, c, Mat, c.MatPerDag() * 7); Lag(w, c, Ved, c.hus * 30); Lag(w, c, Stein, 20);
		for (int d = dager; d > 0; --d) { if (!c.lever) { if (Slump(w.rng, 2 * AAR) == 0) Slaaned(w, 0, vi.dag - d); continue; } Bygda da; da.dag = vi.dag - d; da.vinter = vi.vinter; const int iAar = ((idag - d) % AAR + AAR) % AAR; da.tid = iAar >= AAR - vi.vinter ? 3 : std::min(iAar / tall::AARSDAGER, 2); if (iAar == 0) Aaret(w); Dag(w, 0, da); }
	}
	const int nr = int(v.byer.size()); v.byer.push_back(c); v.vet.push_back({}); for (int g = 0; g < GODS; ++g) { v.laget[g] += w.laget[g]; v.brukt[g] += w.brukt[g]; } v.fodt += w.fodt; v.doede += w.doede; v.kom += w.kom; v.dro += w.dro;
	Naboer(v, nr); for (int j : v.byer[size_t(nr)].naboer) v.Venn(nr, j) = Slump(v.rng, 41) - 10;
}

constexpr int LUFT = 130; // så langt fra kanten av ruten holder byen seg, så to byer aldri ligger oppå hverandre. Naboruten trenger ikke å spørres, så rekkefølgen har ingenting å si
int Vekk(Verden& v, const Kart& start, const Bygda& vi, int x, int y, int hoyst)
{
	int laget = 0; const int ax = Ned(x - VEKKER - v.hx, BYRUTE), bx = Ned(x + VEKKER - v.hx, BYRUTE), ay = Ned(y - VEKKER - v.hy, BYRUTE), by = Ned(y + VEKKER - v.hy, BYRUTE);
	for (int ry = ay; ry <= by; ++ry) for (int rx = ax; rx <= bx; ++rx)
	{
		if (laget >= hoyst) return laget;
		const int x0 = v.hx + rx * BYRUTE, y0 = v.hy + ry * BYRUTE; if (x0 + BYRUTE <= v.hx - v.kantX || x0 >= v.hx + v.kantX || y0 + BYRUTE <= v.hy - v.kantY || y0 >= v.hy + v.kantY || !v.vekket.insert({rx, ry}).second) continue;
		++laget; uint32_t s = Miks(Miks(v.fro ^ 0x42594552u, rx), ry); if (Slump(s, 100) >= 85) continue; // noen ruter er bare villmark
		for (int forsok = 0; forsok < 6; ++forsok)
		{
			By b; const int px = x0 + LUFT + Slump(s, BYRUTE - 2 * LUFT), py = y0 + LUFT + Slump(s, BYRUTE - 2 * LUFT); if (std::abs(px - v.hx) > v.kantX - 60 || std::abs(py - v.hy) > v.kantY - 60 || std::max(std::abs(px - v.hx), std::abs(py - v.hy)) < NAERMEST_MAKS + LUFT) continue; // nærmere enn det ligger bare den første byen
			if (!Sted(start, px, py, b)) continue;
			NyBy(v, b, vi, s, Slump(s, 100) < 75); break;
		}
	}
	return laget;
}

Verden NyeByer(const Kart& start, uint32_t fro, const Bygda& vi, int kantX, int kantY)
{
	Verden v; v.fro = fro; v.rng = fro ^ 0x4E41424Fu; v.kantX = kantX; v.kantY = kantY; v.hx = vi.x; v.hy = vi.y; uint32_t s = fro ^ 0x464F5253u;
	for (int forsok = 0; forsok < 200 && v.byer.empty(); ++forsok) // den første byen. Den har alltid folk
	{
		By b; const int langt = NAERMEST + 40 + Slump(s, NAERMEST_MAKS - NAERMEST - 80), tvers = Slump(s, 2 * langt + 1) - langt, vei = Slump(s, 4); const int px = vi.x + (vei < 2 ? (vei ? langt : -langt) : tvers), py = vi.y + (vei < 2 ? tvers : vei == 2 ? langt : -langt);
		if (!Sted(start, px, py, b)) continue;
		const int dx = std::abs(b.x - vi.x), dy = std::abs(b.y - vi.y), d = std::max(dx, dy); if (d < NAERMEST || d > NAERMEST_MAKS || d + std::min(dx, dy) / 2 > DAGSREISE) continue; // på skrå er veien lengre, og det skal være en dagstur
		for (int k = 0; k < 20; ++k) { Verden w = v; NyBy(w, b, vi, s + uint32_t(k) * 7919u, true); if (w.byer[0].lever && w.byer[0].Folk() >= 12) { v = std::move(w); break; } }
	}
	while (Vekk(v, start, vi, vi.x, vi.y, 1000)) {}
	return v;
}

// ------------------------------------------------ lagring. Navnene kan ha mellomrom, så de lagres med understrek
static void Tall(std::ostream& o, const int* t, int n) { for (int i = 0; i < n; ++i) o << t[i] << ' '; }
static void Tall(std::istream& i, int* t, int n) { for (int k = 0; k < n; ++k) i >> t[k]; }
constexpr int UTGAVE = 5, ELDSTE = 4; // 5: dagen byen sist angrep bygda

// De fleste bor der de er født, så fødebyen skrives bare for de andre
static void Skriv(std::ostream& o, const Folkeflokk& f, uint32_t fro) { o << f.size() << ' '; for (const Innbygger& p : f) { o << (p.fro != fro) << ' ' << p.nr << ' ' << p.alder << ' '; if (p.fro != fro) o << p.fro << ' ' << int(p.biom) << ' '; } }
static bool Les(std::istream& i, Folkeflokk& f, uint32_t fro, Biom biom)
{
	int n = 0; i >> n; if (!i || n < 0 || n > 100000) return false;
	for (int k = 0; k < n; ++k) { Innbygger p{fro, 0, 0, biom}; bool annen = false; i >> annen >> p.nr >> p.alder; if (annen) { int b = 0; i >> p.fro >> b; if (b < 0 || b >= ALLE_BIOMER) return false; p.biom = Biom(b); } if (!i || p.alder < 0 || p.alder >= ALDRE + 100) return false; f.push_back(p); }
	return true;
}
static void Skriv(std::ostream& o, const Vet& k) { o << k.dag << ' ' << k.sett << ' ' << k.lever << ' ' << k.folk << ' ' << k.hus << ' ' << k.krigere << ' ' << k.forraad << ' ' << k.tillit << ' ' << k.hat << ' ' << k.kjenner << ' '; }
static bool Les(std::istream& i, Vet& k) { i >> k.dag >> k.sett >> k.lever >> k.folk >> k.hus >> k.krigere >> k.forraad >> k.tillit >> k.hat >> k.kjenner; return i && k.forraad >= 0 && k.forraad <= 2; }
static void Skriv(std::ostream& o, const Nyhet& n) { o << int(n.slag) << ' ' << n.by << ' ' << n.annen << ' ' << n.dag << ' ' << n.tall << ' ' << n.flokk << ' ' << n.doede << ' ' << n.skadde << ' ' << n.brent << ' ' << n.uskyldige << ' ' << n.vant << ' '; Tall(o, n.gods, GODS); }

void Skriv(std::ostream& o, const Verden& v)
{
	o << UTGAVE << ' ' << v.rng << ' ' << v.nesteFlokk << ' ' << v.sistTrussel << ' ' << v.fro << ' ' << v.kantX << ' ' << v.kantY << ' ' << v.hx << ' ' << v.hy << ' ' << v.byer.size() << ' ';
	for (size_t i = 0; i < v.byer.size(); ++i)
	{
		const By& b = v.byer[i]; const Vet& k = v.vet[i]; std::string navn = b.navn; std::replace(navn.begin(), navn.end(), ' ', '_');
		o << navn << ' ' << b.x << ' ' << b.y << ' ' << int(b.biom) << ' ' << b.lever << ' ' << b.grunnlagt << ' ' << b.forlatt << ' ' << b.hus << ' ' << b.jord << ' ' << b.avling << ' ' << b.sult << ' ' << b.kulde << ' ' << b.syk << ' ' << b.stridslyst << ' ' << b.handel << ' ' << b.tillit << ' ' << b.hat << ' ' << b.kjenner << ' ' << b.fred << ' ' << b.skatt << ' ' << b.ute << ' ' << b.angrep << ' ';
		o << b.fro << ' ' << b.nesteNr << ' '; Skriv(o, b.folk, b.fro); Tall(o, b.lager, GODS); Skriv(o, k);
	}
	o << v.vennskap.size() << ' '; for (const auto& [k, n] : v.vennskap) o << k.first << ' ' << k.second << ' ' << n << ' ';
	o << v.vekket.size() << ' '; for (const auto& [x, y] : v.vekket) o << x << ' ' << y << ' ';
	o << v.flokker.size() << ' ';
	for (const Flokk& f : v.flokker) { o << f.id << ' ' << int(f.aerend) << ' ' << f.fra << ' ' << f.til << ' ' << f.hjem << ' ' << f.folk << ' ' << f.vakter << ' ' << f.utstyr << ' ' << f.gikk << ' ' << f.framme << ' ' << int(f.vil) << ' ' << f.sett << ' ' << f.doede << ' ' << f.skadde << ' ' << f.brent << ' ' << f.uskyldige << ' ' << f.skaan << ' ' << f.vant << ' ' << f.slaass << ' ' << f.vist << ' ' << f.ranet << ' '; Tall(o, f.gods, GODS); Skriv(o, f.hvem, 0); o << f.nytt.size() << ' '; for (const auto& [by, k] : f.nytt) { o << by << ' '; Skriv(o, k); } }
	o << v.krav.by << ' ' << v.krav.frist << ' ' << v.krav.svart << ' '; Tall(o, v.krav.gods, GODS); const Tilbud& t = v.tilbud; o << t.by << ' ' << t.faar << ' ' << t.faarAntall << ' ' << t.gir << ' ' << t.girAntall << ' ' << t.frist << ' ';
	o << v.rykter.size() << ' '; for (const Nyhet& n : v.rykter) Skriv(o, n);
	for (int g = 0; g < GODS; ++g) o << v.laget[g] << ' ' << v.brukt[g] << ' ' << v.inn[g] << ' ' << v.ut[g] << ' ';
	o << v.fodt << ' ' << v.doede << ' ' << v.kom << ' ' << v.dro << ' ';
	o << v.rivaler.size() << ' '; for (const Rival& r : v.rivaler) { o << int(r.grunn) << ' ' << r.by << ' ' << r.siden << ' ' << r.drap << ' ' << r.uskyldige << ' ' << r.besok << ' '; Skriv(o, Folkeflokk{r.hvem}, 0); }
}

bool Les(std::istream& i, Verden& ut)
{
	Verden v; int utgave = 0, n = 0; i >> utgave >> v.rng >> v.nesteFlokk >> v.sistTrussel >> v.fro >> v.kantX >> v.kantY >> v.hx >> v.hy >> n; if (!i || utgave < ELDSTE || utgave > UTGAVE || n < 0 || n > 5000) return false;
	v.byer.resize(size_t(n)); v.vet.resize(size_t(n)); const auto by = [&](int b) { return b >= -1 && b < n; }; const auto gods = [](int g) { return g >= 0 && g < GODS; };
	for (int j = 0; j < n; ++j)
	{
		By& b = v.byer[size_t(j)]; Vet& k = v.vet[size_t(j)]; int biom = 0; i >> b.navn >> b.x >> b.y >> biom >> b.lever >> b.grunnlagt >> b.forlatt >> b.hus >> b.jord >> b.avling >> b.sult >> b.kulde >> b.syk >> b.stridslyst >> b.handel >> b.tillit >> b.hat >> b.kjenner >> b.fred >> b.skatt >> b.ute; if (utgave >= 5) i >> b.angrep;
		i >> b.fro >> b.nesteNr; if (!Les(i, b.folk, b.fro, Biom(std::clamp(biom, 0, ALLE_BIOMER - 1)))) return false;
		Tall(i, b.lager, GODS); if (!Les(i, k) || biom < 0 || biom >= ALLE_BIOMER) return false;
		if (*std::min_element(b.lager, b.lager + GODS) < 0) return false;
		b.biom = Biom(biom); std::replace(b.navn.begin(), b.navn.end(), '_', ' ');
	}
	for (int j = 1; j < n; ++j) { By& a = v.byer[size_t(j)]; for (int k = 0; k < j; ++k) if (By& b = v.byer[size_t(k)]; Naer(a, b)) { a.naboer.push_back(k); b.naboer.push_back(j); } }
	int m = 0; i >> m; if (!i || m < 0 || m > n * 200) return false;
	for (int j = 0; j < m; ++j) { int a = 0, b = 0, t = 0; i >> a >> b >> t; if (!i || a < 0 || a >= b || b >= n) return false; v.vennskap[{a, b}] = t; }
	i >> m; if (!i || m < 0 || m > 100000) return false; for (int j = 0; j < m; ++j) { int x = 0, y = 0; i >> x >> y; v.vekket.insert({x, y}); }
	i >> m; if (!i || m < 0 || m > 10000) return false;
	for (int j = 0; j < m; ++j) { Flokk f; int a = 0, vil = 0; i >> f.id >> a >> f.fra >> f.til >> f.hjem >> f.folk >> f.vakter >> f.utstyr >> f.gikk >> f.framme >> vil >> f.sett >> f.doede >> f.skadde >> f.brent >> f.uskyldige >> f.skaan >> f.vant >> f.slaass >> f.vist >> f.ranet; Tall(i, f.gods, GODS); if (!Les(i, f.hvem, 0, Biom::Skog) || a < 0 || a >= int(Aerend::Antall) || !by(f.fra) || !by(f.til) || f.fra == f.til || !gods(vil)) return false; f.aerend = Aerend(a); f.vil = Gods(vil);
		int antall = 0; i >> antall; if (!i || antall < 0 || antall > n) return false; for (int q = 0; q < antall; ++q) { int b = 0; Vet k; i >> b; if (!Les(i, k) || b < 0 || !by(b)) return false; f.nytt.push_back({b, k}); }
		v.flokker.push_back(f); }
	i >> v.krav.by >> v.krav.frist >> v.krav.svart; Tall(i, v.krav.gods, GODS); Tilbud& t = v.tilbud; i >> t.by >> t.faar >> t.faarAntall >> t.gir >> t.girAntall >> t.frist >> m; if (!i || !by(v.krav.by) || !by(t.by) || !gods(t.faar) || !gods(t.gir) || m < 0 || m > 1000) return false;
	for (int j = 0; j < m; ++j) { Nyhet r; int s = 0; i >> s >> r.by >> r.annen >> r.dag >> r.tall >> r.flokk >> r.doede >> r.skadde >> r.brent >> r.uskyldige >> r.vant; Tall(i, r.gods, GODS); if (!i || s < 0 || s >= Nyhet::Antall || r.by < 0 || !by(r.by) || !by(r.annen)) return false; r.slag = Nyhet::Slag(s); v.rykter.push_back(r); }
	for (int g = 0; g < GODS; ++g) i >> v.laget[g] >> v.brukt[g] >> v.inn[g] >> v.ut[g];
	i >> v.fodt >> v.doede >> v.kom >> v.dro >> m; if (!i || m < 0 || m > n * RIVALER) return false;
	for (int j = 0; j < m; ++j) { Rival r; int g = 0; i >> g >> r.by >> r.siden >> r.drap >> r.uskyldige >> r.besok; Folkeflokk f; if (!Les(i, f, 0, Biom::Skog) || f.size() != 1 || g < 0 || g >= Rival::Antall || r.by < 0 || !by(r.by)) return false; r.grunn = Rival::Grunn(g); r.hvem = f[0]; v.rivaler.push_back(r); }
	ut = std::move(v); return true;
}

// ------------------------------------------------ tekst
const char* Tekst(Gods g) { return g == Mat ? "food" : g == Ved ? "wood" : "stone"; }
static std::string Antall(int n, const char* en, const char* flere) { return std::to_string(n) + " " + (n == 1 ? en : flere); }
static std::string Varer(const Nyhet& n, int fortegn)
{
	std::vector<std::string> d; for (int g = 0; g < GODS; ++g) if (n.gods[g] * fortegn > 0) d.push_back(std::to_string(n.gods[g] * fortegn) + " " + Tekst(Gods(g)));
	std::string s; for (size_t i = 0; i < d.size(); ++i) s += (i ? i + 1 == d.size() ? " and " : ", " : "") + d[i]; return s.empty() ? "nothing" : s;
}
static std::string Svake(const Nyhet& n) { return n.uskyldige == 1 ? " One of the dead was a child or an elder." : n.uskyldige ? " " + std::to_string(n.uskyldige) + " of the dead were children or elders." : ""; }
static std::string Tap(const Nyhet& n) { return (n.brent ? " " + Antall(n.brent, "house", "houses") + " burned down." : std::string()) + (n.doede + n.skadde == 0 ? " No one was hurt." : " " + (n.doede ? std::to_string(n.doede) + DOEDE : std::string()) + (n.doede && n.skadde ? " and " : "") + (n.skadde ? std::to_string(n.skadde) + (n.skadde == 1 ? " was wounded" : " were wounded") : std::string()) + "."); }

std::string Tekst(const Verden& v, const Nyhet& n)
{
	const std::string by = v.byer[size_t(n.by)].navn;
	switch (n.slag)
	{
	case Nyhet::Funnet: return "We found " + by;
	case Nyhet::Hort: return "Travellers speak of a town called " + by;
	case Nyhet::Handler: return "Traders from " + by + " offer " + Varer(n, 1) + " for " + Varer(n, -1);
	case Nyhet::Krever: return by + " demands " + Varer(n, -1) + " within " + Antall(n.tall, "day", "days") + ", or they will come and take it";
	case Nyhet::Angriper: for (const Flokk& f : v.flokker) if (f.id == n.flokk && f.fra == VI) return "Our people have reached " + by + ". The attack begins";
		return "Raiders from " + by + " are here";
	case Nyhet::Sverger: return "A child who lost someone to us in " + by + " has grown up, and wants revenge";
	case Nyhet::Hevner: return "An old enemy from " + by + " is with them";
	case Nyhet::Truer: return "Fighters from " + by + " are on their way. They can be here in " + Antall(n.tall, "day", "days");
	case Nyhet::Paavei: return Antall(n.tall, "stranger", "strangers") + " from " + by + " seen on the way here";
	case Nyhet::Angrepet: return (n.vant ? SEIER + by + "." : by + " raided the town and took " + Varer(n, -1) + ".") + Tap(n) + Svake(n);
	case Nyhet::Besok: return "Traders from " + by + " came by, but found nothing here they wanted to trade for";
	case Nyhet::Hjelper: return by + " heard we were hungry and sent " + Varer(n, 1);
	case Nyhet::Fred: return by + " agreed to keep the peace for a year";
	case Nyhet::Hjem: if (!n.tall) return "No one came back from " + by;
		if (n.ranet) return by + " took everything our group had with them, and sent them home. They are our enemies now";
		return "Our group is back from " + by + " with " + Varer(n, 1) + (n.doede + n.skadde + n.brent ? "." + Tap(n) : std::string()) + (n.uskyldige ? " They killed people who could not fight. No one here will forget it." : "");
	case Nyhet::Skatt: return by + " paid tribute: " + Varer(n, 1);
	case Nyhet::Flyktninger: return Antall(n.tall, "person", "people") + " fled the hunger in " + by;
	case Nyhet::Forlatt: return by + " has been abandoned";
	case Nyhet::Alliert: case Nyhet::Spor: case Nyhet::Brutt: case Nyhet::Varsler: return by; // teksten står i Allianse.cpp
	default: return by + (n.vant ? " raided " : " attacked ") + v.byer[size_t(n.annen)].navn + (n.vant ? "" : " and was driven off");
	}
}

std::string Tekst(const Verden& v, int by, int dag)
{
	const Vet& k = v.vet[size_t(by)]; if (k.dag < 0) return "Unknown";
	const int siden = dag - k.dag; const std::string naar = siden <= 0 ? "today" : siden == 1 ? "yesterday" : std::to_string(siden) + " days ago"; if (!k.lever) return "Abandoned. Last news " + naar;
	return "About " + std::to_string(k.sett ? k.folk : std::max(5, (k.folk + 2) / 5 * 5)) + " people, " + (k.forraad == 0 ? "short of food" : k.forraad == 1 ? "getting by" : "plenty of food") + ". Last news " + naar;
}
}
