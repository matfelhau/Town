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
static const Land LAND[ALLE_BIOMER] = {{13, 120, 80}, {20, 60, 70}, {9, 70, 220}, {10, 80, 50}, {16, 110, 80}, {18, 60, 90}, {7, 35, 110}, {18, 70, 70}, {8, 40, 200}, {6, 40, 180}, {13, 170, 70}};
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

int By::Barn() const { int n = 0; for (int i = 0; i < VOKSEN; ++i) n += alder[i]; return n; }
int By::Voksne() const { int n = 0; for (int i = VOKSEN; i < GAMMEL; ++i) n += alder[i]; return n; }
int By::Gamle() const { int n = 0; for (int i = GAMMEL; i < ALDRE; ++i) n += alder[i]; return n; }
int By::Folk() const { return Barn() + Voksne() + Gamle(); }
int By::MatPerDag() const { return ((Folk() * 2 - Barn()) * MAT_VOKSEN + 1) / 2; }

int Verdi(const By& b, Gods g)
{
	const int trenger = std::max(20, g == Mat ? b.MatPerDag() * MAT_MAAL : g == Ved ? b.hus * tall::VED_HUS * tall::AARSDAGER + 40 : 60);
	return VERDI[g] * std::clamp(200 - 100 * b.lager[g] / trenger, 40, 200) / 100;
}

int Reise(const Verden& v, int fra, int til, const Bygda& vi)
{
	const int ax = fra == VI ? vi.x : v.byer[size_t(fra)].x, ay = fra == VI ? vi.y : v.byer[size_t(fra)].y, bx = til == VI ? vi.x : v.byer[size_t(til)].x, by = til == VI ? vi.y : v.byer[size_t(til)].y;
	const int a = std::abs(ax - bx), b = std::abs(ay - by); return std::max(1, (std::max(a, b) + std::min(a, b) / 2 + DAGSREISE - 1) / DAGSREISE);
}

void Hvor(const Verden& v, const Flokk& f, const Bygda& vi, int promille, int& x, int& y)
{
	const int fra = f.hjem ? f.til : f.fra, til = f.hjem ? f.fra : f.til; const long long hel = std::max(1, f.framme - f.gikk) * 1000LL, gaatt = std::clamp((vi.dag - f.gikk) * 1000LL + promille, 0LL, hel);
	const auto mellom = [&](int a, int b) { return a + int((b - a) * gaatt / hel); };
	x = mellom(fra == VI ? vi.x : v.byer[size_t(fra)].x, til == VI ? vi.x : v.byer[size_t(til)].x); y = mellom(fra == VI ? vi.y : v.byer[size_t(fra)].y, til == VI ? vi.y : v.byer[size_t(til)].y);
}

// ------------------------------------------------ folk og varer inn og ut
static void Lag(Verden& v, By& b, Gods g, int n) { b.lager[g] += n; v.laget[g] += n; }
static int Bruk(Verden& v, By& b, Gods g, int n) { n = std::clamp(n, 0, b.lager[g]); b.lager[g] -= n; v.brukt[g] += n; return n; }

// Tar ut n personer. Voksne først når de skal dra, ellers de svakeste først. Gir tilbake hvor mange det ble, og alderen deres i hvem
static int TaUt(Verden& v, By& b, int n, bool voksne, int* hvem = nullptr)
{
	int tatt = 0;
	while (tatt < n)
	{
		int sum = 0; const auto vekt = [&](int i) { return b.alder[i] * (voksne ? (i >= VOKSEN && i < GAMMEL ? 1 : 0) : i >= GAMMEL ? 6 : i < 2 ? 3 : i < VOKSEN ? 1 : 2); };
		for (int i = 0; i < ALDRE; ++i) sum += vekt(i);
		if (!sum) break;
		int k = Slump(v.rng, sum), i = 0; while ((k -= vekt(i)) >= 0) ++i;
		--b.alder[i]; ++tatt; if (hvem) ++hvem[i];
	}
	return tatt;
}
static void Dor(Verden& v, By& b, int n) { v.doede += TaUt(v, b, n, false); }
static void Tilbake(Verden& v, By& b, int n, int borte) { b.ute = std::max(0, b.ute - borte); for (int i = 0; i < n; ++i) ++b.alder[VOKSEN + 8 + Slump(v.rng, 36)]; } // de som var ute, husker ikke alderen sin nøyaktig

static int Naermeste(const Verden& v, int fra, bool lever)
{
	int best = -1, bd = 1 << 30; const By& a = v.byer[size_t(fra)];
	for (int i = 0; i < int(v.byer.size()); ++i) { const By& b = v.byer[size_t(i)]; if (i == fra || b.lever != lever) continue; const int d = std::abs(a.x - b.x) + std::abs(a.y - b.y); if (d < bd) { bd = d; best = i; } }
	return best;
}

static int Forraad(const By& b) { const int d = b.lager[Mat] / std::max(1, b.MatPerDag()); return b.sult || d < 2 ? 0 : d < MAT_MAAL ? 1 : 2; }
static Vet Bilde(const By& b, int dag, bool sett) { return {dag, sett, b.lever, b.Folk() + b.ute, b.hus, b.Krigere(), b.lever ? Forraad(b) : 0}; }
static bool Laer(Verden& v, int by, Vet nytt) { Vet& k = v.vet[size_t(by)]; const bool ukjent = k.dag < 0; if (nytt.dag >= k.dag) { nytt.sett |= k.sett; k = nytt; } return ukjent; } // gammelt nytt erstatter aldri nyere
static Nyhet Nytt(Nyhet::Slag s, int by, int dag) { Nyhet n; n.slag = s; n.by = by; n.dag = dag; return n; }

static void Fortell(Verden& v, int by, const Vet& nytt, std::vector<Nyhet>& ut) { if (Laer(v, by, nytt)) ut.push_back(Nytt(Nyhet::Hort, by, nytt.dag)); }

static void Folkesett(Verden& v, By& b, int n) { for (int i = 0; i < n; ++i) ++b.alder[i % 3 == 2 ? Slump(v.rng, VOKSEN) : VOKSEN + Slump(v.rng, 40)]; }

static void Lynne(Verden& v, int i)
{
	By& b = v.byer[size_t(i)]; b.stridslyst = Slump(v.rng, 101); b.handel = 20 + Slump(v.rng, 81); b.tillit = 10 - b.stridslyst / 5; b.kjenner = false; b.fred = b.skatt = 0;
	for (int j = 0; j < int(v.byer.size()); ++j) if (j != i) v.Venn(i, j) = v.Venn(j, i) = Slump(v.rng, 41) - 10;
}

static void Doer(Verden& v, int i, int dag)
{
	By& b = v.byer[size_t(i)]; const int til = Naermeste(v, i, true);
	if (til >= 0) for (int a = 0; a < ALDRE; ++a) { v.byer[size_t(til)].alder[a] += b.alder[a]; b.alder[a] = 0; }
	else { v.dro += b.Folk(); std::fill(std::begin(b.alder), std::end(b.alder), 0); }
	for (int g = 0; g < GODS; ++g) Bruk(v, b, Gods(g), b.lager[g]);
	b.lever = false; b.forlatt = dag; b.sult = b.kulde = b.syk = b.skatt = 0; v.rykter.push_back(Nytt(Nyhet::Forlatt, i, dag));
	if (v.krav.by == i) v.krav = {};
	if (v.tilbud.by == i) v.tilbud = {};
}

// ------------------------------------------------ en dag i en by
static void Dag(Verden& v, int nr, const Bygda& vi)
{
	By& b = v.byer[size_t(nr)]; const Land& land = LAND[int(b.biom)]; const bool vinter = vi.tid == 3;
	// alle blir en dag eldre, og de gamle dør litt etter litt
	v.doede += b.alder[ALDRE - 1]; for (int i = ALDRE - 1; i > 0; --i) b.alder[i] = b.alder[i - 1];
	b.alder[0] = 0; for (int i = GAMMEL + AAR; i < ALDRE; ++i) for (int k = b.alder[i]; k > 0; --k) if (Slump(v.rng, 1000) < (i - GAMMEL - AAR) * 3 / 2) { --b.alder[i]; ++v.doede; }

	// arbeid: mat først, så ved til vinteren, og resten på stein og hus. En syk by får gjort mindre
	const int trenger = b.MatPerDag(), dager = b.lager[Mat] / std::max(1, trenger), folk = b.Folk(); int hender = b.Voksne() + b.Gamle() / 2; if (b.syk) hender = hender * 2 / 3;
	const long long god = 1LL * SESONG[vi.tid] * b.avling * b.jord; // 100 * 100 * 1000 er en vanlig dag
	const int vil = int(trenger * (dager < MAT_MAAL ? 140LL : dager < MAT_MAAL * 2 ? 80LL : 0LL) * 100000 / std::max(1LL, GIR_MAT * god)) + 1;
	const int paaMat = std::min(vil, dager < 3 ? hender * 9 / 10 : hender * 7 / 10), godt = std::min(paaMat, land.jord), daarlig = paaMat - godt; // det er ikke god jord til alle
	Lag(v, b, Mat, Rund(v.rng, GIR_MAT * god * (3 * godt + daarlig) / 30000, 1000));
	b.jord = std::clamp(b.jord + (paaMat * 10 > land.jord * 9 ? -4 : 5), 450, 1050); // jord som aldri får hvile, blir dårlig
	int igjen = hender - paaMat; const int iBruk = std::min(b.hus, (folk + tall::SENGER - 1) / tall::SENGER), vedMaal = iBruk * tall::VED_HUS * (tall::AARSDAGER + 1) + 3 * tall::HUS_VED;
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
		int hvem[ALDRE] = {}; const int n = TaUt(v, b, Rund(v.rng, 6LL * folk, 100), true, hvem), til = Naermeste(v, nr, true);
		if (n && til >= 0 && !v.byer[size_t(til)].sult) { for (int i = 0; i < ALDRE; ++i) v.byer[size_t(til)].alder[i] += hvem[i]; }
		else if (n) { v.dro += n; if (b.kjenner) { Nyhet f = Nytt(Nyhet::Flyktninger, nr, vi.dag); f.tall = n; v.rykter.push_back(f); } }
	}

	// barn når det er mat og senger, og hus når det blir trangt. Tomme hus faller sammen
	const int senger = b.hus * tall::SENGER, naa = b.Folk();
	if (!b.sult && !vinter && dager >= 3 && naa < senger + 4) { const int n = Rund(v.rng, b.Voksne() * (dager >= MAT_MAAL ? 5LL : 3LL), 120); b.alder[0] += n; v.fodt += n; }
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

// ------------------------------------------------ flokkene
static Flokk& Send(Verden& v, const Bygda& vi, Aerend a, int fra, int til, int folk)
{
	Flokk f; f.id = v.nesteFlokk++; f.aerend = a; f.fra = fra; f.til = til; f.folk = folk; f.gikk = vi.dag; f.framme = vi.dag + Reise(v, fra, til, vi); f.sett = fra == VI;
	if (fra != VI && til == VI)
	{
		f.nytt.push_back({fra, Bilde(v.byer[size_t(fra)], vi.dag, false)}); const int i = Slump(v.rng, int(v.byer.size())); // av og til vet de noe om en by til
		if (i != fra && v.byer[size_t(i)].lever && v.Venn(fra, i) > 0 && Reise(v, fra, i, vi) <= NAER) f.nytt.push_back({i, Bilde(v.byer[size_t(i)], vi.dag - Reise(v, fra, i, vi), false)});
	}
	v.flokker.push_back(f); return v.flokker.back();
}
static void Snu(const Verden& v, Flokk& f, const Bygda& vi) { if (f.fra == VI) f.nytt = {{f.til, Bilde(v.byer[size_t(f.til)], vi.dag, true)}}; f.hjem = true; f.gikk = vi.dag; f.framme = vi.dag + Reise(v, f.til, f.fra, vi); }
static void Last(By& b, Flokk& f, Gods g, int n) { n = std::clamp(n, 0, b.lager[g]); b.lager[g] -= n; f.gods[g] += n; }

// Bytter alt flokken har med mot det den vil ha. En by gir aldri bort mat den trenger selv
static void Bytt(By& b, Flokk& f)
{
	long long verdi = 0; int plass = f.folk * BAERER; for (int g = 0; g < GODS; ++g) { verdi += 1LL * f.gods[g] * Verdi(b, Gods(g)); }
	const int har = f.vil == Mat ? b.lager[Mat] - b.MatPerDag() * 3 : b.lager[f.vil] - 20, n = int(std::min<long long>({verdi * 9 / 10 / Verdi(b, f.vil), std::max(0, har), plass}));
	if (n <= 0) return; // ingen handel. Flokken tar varene med hjem igjen
	const int igjen = f.gods[f.vil]; for (int g = 0; g < GODS; ++g) { b.lager[g] += f.gods[g]; f.gods[g] = 0; }
	b.lager[f.vil] -= std::min(n + igjen, b.lager[f.vil]); f.gods[f.vil] = n + igjen;
}

// En flokk fra bygda, eller en flokk på vei til den, er framme. Gir false når flokken er ferdig
static bool Framme(Verden& v, Flokk& f, const Bygda& vi, std::vector<Nyhet>& ut)
{
	if (f.hjem)
	{
		if (f.fra == VI)
		{
			Nyhet n = Nytt(f.aerend == Aerend::Fred && f.vant ? Nyhet::Fred : Nyhet::Hjem, f.til, vi.dag); n.flokk = f.id; n.tall = f.folk; n.doede = f.doede; n.skadde = f.skadde; n.vant = f.vant; for (int g = 0; g < GODS; ++g) { n.gods[g] = f.gods[g]; v.ut[g] += f.gods[g]; }
			for (const auto& [by, nytt] : f.nytt) Fortell(v, by, nytt, ut);
			ut.push_back(n); return false;
		}
		By& b = v.byer[size_t(f.fra)]; if (!b.lever) { const int ny = Naermeste(v, f.fra, true); if (ny < 0) { v.dro += f.folk; for (int g = 0; g < GODS; ++g) v.brukt[g] += f.gods[g]; } else { Tilbake(v, v.byer[size_t(ny)], f.folk, 0); for (int g = 0; g < GODS; ++g) v.byer[size_t(ny)].lager[g] += f.gods[g]; } b.ute = 0; return false; }
		Tilbake(v, b, f.folk, f.folk + f.doede); for (int g = 0; g < GODS; ++g) b.lager[g] += f.gods[g];
		return false;
	}
	if (f.aerend == Aerend::Nybyggere)
	{
		By& b = v.byer[size_t(f.til)]; By& fra = v.byer[size_t(f.fra)]; fra.ute = std::max(0, fra.ute - f.folk); const bool ny = !b.lever;
		if (ny) { const int gammel = b.forlatt; std::fill(std::begin(b.alder), std::end(b.alder), 0); b.lever = true; b.grunnlagt = vi.dag; b.forlatt = gammel; b.hus = 1; b.jord = 1000; b.sult = b.kulde = b.syk = b.ute = 0; Lynne(v, f.til); b.kjenner = fra.kjenner; v.Venn(f.fra, f.til) = v.Venn(f.til, f.fra) = 50; }
		Tilbake(v, b, f.folk, 0); for (int g = 0; g < GODS; ++g) b.lager[g] += f.gods[g];
		return false;
	}
	if (f.til != VI)
	{
		By& b = v.byer[size_t(f.til)];
		if (f.fra == VI)
		{
			if (!b.lever) { Snu(v, f, vi); return true; } // tomme hus. Det får man vite når de kommer hjem
			b.kjenner = true;
			if (f.aerend == Aerend::Hjelp) { long long verdi = 0; for (int g = 0; g < GODS; ++g) { verdi += 1LL * f.gods[g] * Verdi(b, Gods(g)); b.lager[g] += f.gods[g]; f.gods[g] = 0; } b.tillit = Klem(b.tillit + int(std::min(40LL, verdi / (20LL * std::max(10, b.Folk())))) + 2); }
			else if (f.aerend == Aerend::Fred) // de vil ha mer jo sintere og sterkere de er. Sier de nei, tar flokken varene med hjem
			{
				long long verdi = 0; for (int g = 0; g < GODS; ++g) verdi += 1LL * f.gods[g] * Verdi(b, Gods(g));
				if ((f.vant = verdi >= 100LL * b.Krigere() * std::max(1, 2 - b.tillit / 25))) { for (int g = 0; g < GODS; ++g) { b.lager[g] += f.gods[g]; f.gods[g] = 0; } b.fred = std::max(b.fred, vi.dag + AAR); b.tillit = std::max(b.tillit, UVENN + 5); if (v.krav.by == f.til) v.krav = {}; }
			}
			else if (f.aerend == Aerend::Handel) { int foer[GODS]; std::copy_n(f.gods, int(GODS), foer); Bytt(b, f); if (!std::equal(foer, foer + GODS, f.gods)) b.tillit = Klem(b.tillit + 3); }
			else
			{
				const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, Forsvar(b), uint32_t(Slump(v.rng, 1 << 30))); f.vant = k.vant; f.doede = k.doedeA; f.skadde = k.skaddeA; f.folk -= k.doedeA; v.doede += TaUt(v, b, k.doedeB, true);
				b.tillit = Klem(b.tillit - 60); b.fred = 0; b.skatt = 0; // de andre byene hører om det, og liker det dårligere jo bedre venner de er med byen
				for (int i = 0; i < int(v.byer.size()); ++i) if (i != f.til && v.byer[size_t(i)].lever) { By& c = v.byer[size_t(i)]; const int venn = v.Venn(i, f.til); c.tillit = Klem(c.tillit - (venn > VENN ? 25 : venn < UVENN ? -10 : 10)); }
				if (k.vant) { int tar[GODS]; Plyndre(b.lager, f.folk * BAERER, 50, tar); for (int g = 0; g < GODS; ++g) { b.lager[g] -= tar[g]; f.gods[g] += tar[g]; } b.skatt = vi.dag + AAR; b.fred = vi.dag + AAR; }
			}
			Snu(v, f, vi); return true;
		}
		By& a = v.byer[size_t(f.fra)]; if (!b.lever) { Snu(v, f, vi); return true; }
		if (f.aerend == Aerend::Handel) { Bytt(b, f); v.Venn(f.fra, f.til) = v.Venn(f.til, f.fra) = Klem(v.Venn(f.fra, f.til) + 4); if (Slump(v.rng, 6) == 0) a.kjenner = b.kjenner = a.kjenner || b.kjenner; }
		else if (f.aerend == Aerend::Angrep)
		{
			const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, Forsvar(b), uint32_t(Slump(v.rng, 1 << 30))); f.vant = k.vant; f.doede += k.doedeA; f.folk -= k.doedeA; v.doede += k.doedeA + TaUt(v, b, k.doedeB, true);
			if (k.vant) { int tar[GODS]; Plyndre(b.lager, f.folk * BAERER, 50, tar); for (int g = 0; g < GODS; ++g) { b.lager[g] -= tar[g]; f.gods[g] += tar[g]; } }
			v.Venn(f.fra, f.til) = v.Venn(f.til, f.fra) = Klem(v.Venn(f.fra, f.til) - 25); Nyhet n = Nytt(Nyhet::Krig, f.fra, vi.dag); n.annen = f.til; n.vant = k.vant; v.rykter.push_back(n);
		}
		Snu(v, f, vi); return true;
	}
	// framme i bygda. Den som kommer, har nytt om sin egen by og om de byene den kjenner best
	By& a = v.byer[size_t(f.fra)]; f.sett = true;
	if (f.aerend != Aerend::Angrep)
	{
		for (const auto& [by, nytt] : f.nytt) Fortell(v, by, nytt, ut);
		// gamle nyheter fra byer spilleren har hørt om
		std::erase_if(v.rykter, [&](const Nyhet& n) { if (n.dag > f.gikk || v.vet[size_t(n.by)].dag < 0 || (n.annen >= 0 && v.vet[size_t(n.annen)].dag < 0)) return false; if (n.slag == Nyhet::Forlatt) Laer(v, n.by, {n.dag, false, false, 0, 0, 0, 0}); ut.push_back(n); return true; });
	}
	if (f.aerend == Aerend::Hjelp) { Nyhet n = Nytt(Nyhet::Hjelper, f.fra, vi.dag); for (int g = 0; g < GODS; ++g) { n.gods[g] = f.gods[g]; v.ut[g] += f.gods[g]; f.gods[g] = 0; } ut.push_back(n); }
	else if (f.aerend == Aerend::Handel)
	{
		// de har med det de har for mye av, og vil ha det bygda har mest av. Varene er med tilbake hvis ingen vil handle
		int har = 0, vil = -1; for (int g = 1; g < GODS; ++g) if (f.gods[g] > f.gods[har]) har = g;
		for (int g = 0; g < GODS; ++g) if (g != har && vi.lager[g] > (g == Mat ? vi.folk * MAT_VOKSEN * 6 : 30) && (vil < 0 || Verdi(a, Gods(g)) > Verdi(a, Gods(vil)))) vil = g;
		if (vil >= 0 && f.gods[har] > 0 && v.tilbud.by < 0)
		{
			const int gir = int(1LL * f.gods[har] * Verdi(a, Gods(har)) * (a.tillit > VENN ? 100 : 115) / (100 * Verdi(a, Gods(vil)))); const int tak = std::min({vi.lager[vil] / 3, f.folk * BAERER, std::max(1, gir)});
			if (tak > 0) { Tilbud t; t.by = f.fra; t.faar = har; t.faarAntall = std::max(1, f.gods[har] * tak / std::max(1, gir)); t.gir = vil; t.girAntall = tak; t.frist = vi.dag + 1; t.faarAntall = std::min(t.faarAntall, f.gods[har]); v.tilbud = t; Nyhet n = Nytt(Nyhet::Handler, f.fra, vi.dag); n.flokk = f.id; n.tall = f.folk; n.gods[har] = t.faarAntall; n.gods[vil] = -t.girAntall; ut.push_back(n); f.framme = vi.dag + 1; return true; }
		}
		if (v.tilbud.by == f.fra) v.tilbud = {};
	}
	else
	{
		const Kamp k = Slaass({f.folk, f.vakter, f.utstyr}, {vi.voksne, vi.vakter, vi.vern + (vi.varslet || f.sett ? 0 : -20), std::max(0, vi.voksne - tall::MINST_FOLK)}, uint32_t(Slump(v.rng, 1 << 30)));
		Nyhet n = Nytt(Nyhet::Angrepet, f.fra, vi.dag); n.flokk = f.id; n.tall = f.folk; n.vant = !k.vant; n.doede = k.doedeB; n.skadde = k.skaddeB; f.doede += k.doedeA; f.folk -= k.doedeA; f.vant = k.vant; v.doede += k.doedeA;
		if (k.vant) { int tar[GODS]; Plyndre(vi.lager, f.folk * BAERER, 35, tar); for (int g = 0; g < GODS; ++g) { n.gods[g] = -tar[g]; f.gods[g] += tar[g]; v.inn[g] += tar[g]; } }
		a.fred = vi.dag + FRED; a.tillit = Klem(a.tillit + (k.vant ? 10 : 5)); ut.push_back(n);
	}
	Snu(v, f, vi); return true;
}

// ------------------------------------------------ byene mot hverandre
static void Mellom(Verden& v, int nr, const Bygda& vi)
{
	By& a = v.byer[size_t(nr)]; const int antall = int(v.byer.size()), til = Slump(v.rng, antall), vinter = vi.tid == 3; if (a.Voksne() < 6 || a.syk) return;
	const bool trangt = a.Folk() >= DELE && (a.jord < 800 || a.Voksne() > LAND[int(a.biom)].jord);
	if (trangt && !vinter && vi.tid < 2 && Slump(v.rng, 8) == 0) // noen drar ut og bygger nytt, gjerne der noen har bodd før
	{
		const int ny = Naermeste(v, nr, false); bool tatt = ny < 0; for (const Flokk& f : v.flokker) tatt |= f.aerend == Aerend::Nybyggere && f.til == ny;
		if (!tatt) { const int n = TaUt(v, a, NYE, true); a.ute += n; Flokk& f = Send(v, vi, Aerend::Nybyggere, nr, ny, n); Last(a, f, Mat, a.lager[Mat] / 3); Last(a, f, Ved, a.lager[Ved] / 4); Last(a, f, Stein, 12); return; }
	}
	if (til == nr || !v.byer[size_t(til)].lever || a.ute || Reise(v, nr, til, vi) > NAER) return;
	By& b = v.byer[size_t(til)]; int& venn = v.Venn(nr, til); if (venn && Slump(v.rng, 6) == 0) venn += venn < 0 ? 1 : -1;
	v.Venn(til, nr) = venn;
	if (!vinter && venn > UVENN && Slump(v.rng, 300) < a.handel) // handel: gir av det de har mest av, og ber om det de trenger mest
	{
		int har = 0, vil = 0; for (int g = 1; g < GODS; ++g) { if (Verdi(a, Gods(g)) * 100 / VERDI[g] < Verdi(a, Gods(har)) * 100 / VERDI[har]) har = g; if (Verdi(a, Gods(g)) * 100 / VERDI[g] > Verdi(a, Gods(vil)) * 100 / VERDI[vil]) vil = g; }
		if (har != vil && Verdi(a, Gods(har)) < VERDI[har]) { const int n = std::min(4, a.Voksne() / 5); if (n > 0) { a.ute += TaUt(v, a, n, true); Flokk& f = Send(v, vi, Aerend::Handel, nr, til, n); f.vil = Gods(vil); Last(a, f, Gods(har), std::min(n * BAERER, a.lager[har] / 3)); } }
	}
	else if (Slump(v.rng, 700) < (a.stridslyst > 60 ? a.stridslyst - 50 : 0) + (a.sult || Forraad(a) == 0 ? 25 : 0) + (venn < UVENN ? 15 : 0) && venn < VENN && Forraad(b) > 0)
	{
		const int n = a.Krigere(); if (n * 2 < b.Voksne()) return; // går ikke mot noen som er mye sterkere
		a.ute += TaUt(v, a, n, true); Send(v, vi, Aerend::Angrep, nr, til, n).vakter = n * (50 + a.stridslyst / 2) / 100;
	}
}

// ------------------------------------------------ byene mot bygda
static void MotBygda(Verden& v, int nr, const Bygda& vi, std::vector<Nyhet>& ut)
{
	By& a = v.byer[size_t(nr)]; if (Reise(v, nr, VI, vi) > NAER + 1) return; // for langt til at noen orker
	if (!a.kjenner) { if (vi.dag > AAR / 2 && Reise(v, nr, VI, vi) <= 2 && Slump(v.rng, 40) == 0) a.kjenner = true; return; } // før eller siden ser noen røyken fra bygda
	const int vanlig = 10 - a.stridslyst / 5; if (a.tillit != vanlig && Slump(v.rng, 4) == 0) a.tillit += a.tillit < vanlig ? 1 : -1; // gammelt nag og gammel takk blekner
	if (a.skatt > vi.dag && vi.dag % tall::AARSDAGER == 0 && !a.sult) { Nyhet n = Nytt(Nyhet::Skatt, nr, vi.dag); for (int g = 0; g < GODS; ++g) { n.gods[g] = a.lager[g] / 12; a.lager[g] -= n.gods[g]; v.ut[g] += n.gods[g]; } a.tillit = Klem(a.tillit - 2); if (n.gods[Mat] + n.gods[Ved] + n.gods[Stein]) ut.push_back(n); }
	bool ute = a.ute > 0 || a.syk > 0 || a.Voksne() < 6; for (const Flokk& f : v.flokker) ute |= f.til == VI && f.fra == nr; if (ute) return;
	const bool nod = vi.lager[Mat] < vi.folk * MAT_VOKSEN;
	if (nod && a.tillit >= VENN && Forraad(a) == 2) { const int n = std::min(6, a.Voksne() / 3); a.ute += TaUt(v, a, n, true); Flokk& f = Send(v, vi, Aerend::Hjelp, nr, VI, n); Last(a, f, Mat, std::min(n * BAERER, a.lager[Mat] / 3)); return; }
	if (vi.tid != 3 && a.tillit > UVENN && v.tilbud.by < 0 && Slump(v.rng, 900) < a.handel + a.tillit / 2)
	{
		int har = 0; for (int g = 1; g < GODS; ++g) if (Verdi(a, Gods(g)) * 100 / VERDI[g] < Verdi(a, Gods(har)) * 100 / VERDI[har]) har = g;
		const int n = std::min(4, a.Voksne() / 5); if (n > 0 && a.lager[har] > 30) { a.ute += TaUt(v, a, n, true); Flokk& f = Send(v, vi, Aerend::Handel, nr, VI, n); Last(a, f, Gods(har), std::min(n * BAERER, a.lager[har] / 3)); return; }
	}
	// krav: bare fra noen med en grunn, bare ett om gangen, og aldri det første året
	const int grunn = (a.tillit < 2 * UVENN ? 150 : a.tillit < UVENN ? 40 : 0) + (Forraad(a) == 0 ? 25 : 0) + (a.stridslyst > 60 ? a.stridslyst - 55 : 0);
	if (v.krav.by >= 0 || vi.dag < RO_START || vi.dag < a.fred || vi.dag < v.sistTrussel + AAR / 2 || a.tillit >= VENN || !grunn || vi.folk < 6 || Slump(v.rng, 1200) >= grunn) return;
	Krav k; k.by = nr; k.frist = vi.dag + FRIST; int sum = 0; for (int g = 0; g < GODS; ++g) sum += k.gods[g] = std::min(vi.lager[g] / 5, a.Krigere() * BAERER / 2); if (!sum) return;
	v.krav = k; v.sistTrussel = vi.dag; Fortell(v, nr, Bilde(a, vi.dag, false), ut);
	Nyhet n = Nytt(Nyhet::Krever, nr, vi.dag); n.tall = FRIST; for (int g = 0; g < GODS; ++g) n.gods[g] = -k.gods[g]; ut.push_back(n);
}

std::vector<Nyhet> NyMorgen(Verden& v, const Bygda& vi)
{
	std::vector<Nyhet> ut; const int antall = int(v.byer.size());
	if (vi.tid == 0 && vi.dag % tall::AARSDAGER == 0) { const int felles = 75 + Slump(v.rng, 46); for (By& b : v.byer) b.avling = std::clamp(felles + Slump(v.rng, 41) - 20, 55, 135); } // gode og dårlige år rammer alle, men ikke likt
	for (int i = 0; i < antall; ++i) if (v.byer[size_t(i)].lever) Dag(v, i, vi);
	// de som er framme. Send legger til flokker, så gå etter plassen
	for (size_t i = 0; i < v.flokker.size();) { Flokk f = v.flokker[i]; if (f.framme > vi.dag) { ++i; continue; } const bool mer = Framme(v, f, vi, ut); if (mer) v.flokker[i++] = f; else v.flokker.erase(v.flokker.begin() + long(i)); }
	if (v.krav.by >= 0 && vi.dag >= v.krav.frist) // fristen er ute, eller bygda sa nei. Nå går de
	{
		By& a = v.byer[size_t(v.krav.by)]; const int n = std::min(a.Krigere(), std::max(3, vi.voksne * 2 / 3)); // aldri så mange at bygda ikke har en sjanse
		if (n >= 3) { a.ute += TaUt(v, a, n, true); Flokk& f = Send(v, vi, Aerend::Angrep, v.krav.by, VI, n); f.vakter = n * (50 + a.stridslyst / 2) / 100; Nyhet t = Nytt(Nyhet::Truer, v.krav.by, vi.dag); t.tall = f.framme - vi.dag; ut.push_back(t); }
		a.tillit = Klem(a.tillit - 10); a.fred = std::max(a.fred, vi.dag + AAR / 2); v.krav = {};
	}
	const int forst = Slump(v.rng, antall); for (int k = 0; k < antall; ++k) { const int i = (forst + k) % antall; if (!v.byer[size_t(i)].lever) continue; Mellom(v, i, vi); MotBygda(v, i, vi, ut); }
	// et tomt land fylles igjen, men sakte
	int lever = 0; for (const By& b : v.byer) lever += b.lever;
	if (lever < 3 && vi.tid < 2 && Slump(v.rng, 12) == 0) { const int i = Slump(v.rng, antall); By& b = v.byer[size_t(i)]; if (!b.lever) { b.lever = true; b.grunnlagt = vi.dag; b.hus = 2; b.jord = 1000; b.ute = 0; Lynne(v, i); Folkesett(v, b, NYE); v.kom += NYE; Lag(v, b, Mat, 120); Lag(v, b, Ved, 100); Lag(v, b, Stein, 12); } }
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
bool Angrip(Verden& v, const Bygda& vi, int by, int folk, int vakter, int utstyr)
{
	if (!Kan(v, vi, by, folk) || vakter < 0 || vakter > std::min(folk, vi.vakter) || utstyr < 0 || utstyr > 200) return false;
	Flokk& f = Send(v, vi, Aerend::Angrep, VI, by, folk); f.vakter = vakter; f.utstyr = utstyr; return true;
}
bool SluttFred(Verden& v, const Bygda& vi, int by, const int gods[GODS], int folk) { return Baer(v, vi, by, gods, folk, Aerend::Fred, Mat); }

bool TaImot(Verden& v, const Bygda& vi)
{
	const Tilbud t = v.tilbud; if (t.by < 0 || vi.dag > t.frist || vi.lager[t.gir] < t.girAntall) return false;
	for (Flokk& f : v.flokker) if (f.fra == t.by && f.til == VI && !f.hjem && f.aerend == Aerend::Handel && f.gods[t.faar] >= t.faarAntall) { f.gods[t.faar] -= t.faarAntall; v.ut[t.faar] += t.faarAntall; f.gods[t.gir] += t.girAntall; v.inn[t.gir] += t.girAntall; By& a = v.byer[size_t(t.by)]; a.tillit = Klem(a.tillit + 4); v.tilbud = {}; Snu(v, f, vi); return true; }
	return false;
}
bool Betal(Verden& v, const Bygda& vi)
{
	const Krav k = v.krav; if (k.by < 0 || k.svart) return false; for (int g = 0; g < GODS; ++g) if (vi.lager[g] < k.gods[g]) return false;
	By& a = v.byer[size_t(k.by)]; for (int g = 0; g < GODS; ++g) { a.lager[g] += k.gods[g]; v.inn[g] += k.gods[g]; } a.fred = vi.dag + FRED; a.tillit = Klem(a.tillit + 5); v.krav = {}; return true;
}
bool Nekt(Verden& v) { if (v.krav.by < 0 || v.krav.svart) return false; v.krav.svart = true; return true; } // fristen gjelder fortsatt, så det er tid til å gjøre seg klar

// ------------------------------------------------ steder å bo
static const char* NAVN[ALLE_BIOMER][3] = {{"Alderholt", "Fernwick", "Oakrest"}, {"Barleyford", "Larkfield", "Haymoor"}, {"Stonegarth", "Highcairn", "Greyledge"}, {"Reedwater", "Mistfen", "Heronsedge"}, {"Birchley", "Amberwood", "Hazelcombe"}, {"Saltmouth", "Gullhaven", "Shellwick"}, {"Frostholm", "Whitemere", "Coldharbour"}, {"Lilac Hollow", "Bloomstead", "Honeydale"}, {"Redgate", "Copperfall", "Dustwell"}, {"Cinderhope", "Emberfall", "Ashwick"}, {"Greatroot", "Mossgate", "Tallbarrow"}};
static const char* FLERE[] = {"Eastmere", "Northwold", "Kettlebrook", "Wrenfield", "Marlstead", "Thornby", "Winterbourne", "Longhythe", "Millrace", "Foxley", "Dunmarsh", "Crowhurst", "Elmsworth", "Ravenscar"};

Verden NyeByer(const Kart& start, uint32_t fro, int rundt)
{
	Verden v; v.rng = fro ^ 0x4E41424Fu; const int kant = std::max(6, rundt - 1); int brukt[ALLE_BIOMER] = {}, flere = 0;
	for (int forsok = 0; int(v.byer.size()) < STEDER && forsok < 1500; ++forsok)
	{
		// de første ligger nærmest, så den første byen kan finnes tidlig
		const int nr = int(v.byer.size()), ytre = std::min(kant, 4 + nr + forsok / 60), fx = Slump(v.rng, 2 * ytre + 1) - ytre, fy = Slump(v.rng, 2 * ytre + 1) - ytre;
		if (std::max(std::abs(fx), std::abs(fy)) < 3) continue;
		const int x0 = (fx + 1) * FELTB, y0 = (fy + 1) * FELTH; bool naer = false; for (const By& b : v.byer) naer |= std::abs(b.x - x0 - FELTB / 2) < 3 * FELTB && std::abs(b.y - y0 - FELTH / 2) < 3 * FELTH; if (naer) continue;
		const Felt f = LagFelt(start, fx, fy); int best = -1, vaatt = 1 << 20; // det tørreste stedet i feltet
		for (int y = 11; y < FELTH - 11; y += 3) for (int x = 15; x < FELTB - 15; x += 3) { int n = 0; for (int b = y - 10; b <= y + 10; ++b) for (int a = x - 14; a <= x + 14; ++a) n += f.vann[size_t(b) * FELTB + a] || f.vad[size_t(b) * FELTB + a]; if (n < vaatt) { vaatt = n; best = y * FELTB + x; } }
		if (best < 0 || vaatt > 40) continue;
		By b; b.x = x0 + best % FELTB; b.y = y0 + best / FELTB; b.biom = f.Paa(best % FELTB, best / FELTB); int& n = brukt[int(b.biom)]; b.navn = n < 3 ? NAVN[int(b.biom)][n++] : FLERE[flere++]; v.byer.push_back(b);
	}
	const int antall = int(v.byer.size()); v.vet.resize(size_t(antall)); v.vennskap.assign(size_t(antall) * antall, 0);
	for (int i = 0; i < antall; ++i) { Lynne(v, i); By& b = v.byer[size_t(i)]; if (i % 2 || i / 2 >= BYER_START) continue; b.lever = true; const int n = 14 + Slump(v.rng, 16); Folkesett(v, b, n); v.kom += n; b.hus = (n + 3) / 4; b.grunnlagt = -AAR * (1 + Slump(v.rng, 12)); Lag(v, b, Mat, b.MatPerDag() * 7); Lag(v, b, Ved, b.hus * 30); Lag(v, b, Stein, 20); }
	return v;
}

// ------------------------------------------------ lagring. Navnene kan ha mellomrom, så de lagres med understrek
static void Tall(std::ostream& o, const int* t, int n) { for (int i = 0; i < n; ++i) o << t[i] << ' '; }
static void Tall(std::istream& i, int* t, int n) { for (int k = 0; k < n; ++k) i >> t[k]; }
constexpr int UTGAVE = 1;

static void Skriv(std::ostream& o, const Vet& k) { o << k.dag << ' ' << k.sett << ' ' << k.lever << ' ' << k.folk << ' ' << k.hus << ' ' << k.krigere << ' ' << k.forraad << ' '; }
static bool Les(std::istream& i, Vet& k) { i >> k.dag >> k.sett >> k.lever >> k.folk >> k.hus >> k.krigere >> k.forraad; return i && k.forraad >= 0 && k.forraad <= 2; }
static void Skriv(std::ostream& o, const Nyhet& n) { o << int(n.slag) << ' ' << n.by << ' ' << n.annen << ' ' << n.dag << ' ' << n.tall << ' ' << n.flokk << ' ' << n.doede << ' ' << n.skadde << ' ' << n.vant << ' '; Tall(o, n.gods, GODS); }

void Skriv(std::ostream& o, const Verden& v)
{
	o << UTGAVE << ' ' << v.rng << ' ' << v.nesteFlokk << ' ' << v.sistTrussel << ' ' << v.byer.size() << ' ';
	for (size_t i = 0; i < v.byer.size(); ++i)
	{
		const By& b = v.byer[i]; const Vet& k = v.vet[i]; std::string navn = b.navn; std::replace(navn.begin(), navn.end(), ' ', '_');
		o << navn << ' ' << b.x << ' ' << b.y << ' ' << int(b.biom) << ' ' << b.lever << ' ' << b.grunnlagt << ' ' << b.forlatt << ' ' << b.hus << ' ' << b.jord << ' ' << b.avling << ' ' << b.sult << ' ' << b.kulde << ' ' << b.syk << ' ' << b.stridslyst << ' ' << b.handel << ' ' << b.tillit << ' ' << b.kjenner << ' ' << b.fred << ' ' << b.skatt << ' ' << b.ute << ' ';
		Tall(o, b.alder, ALDRE); Tall(o, b.lager, GODS); Skriv(o, k);
	}
	Tall(o, v.vennskap.data(), int(v.vennskap.size())); o << v.flokker.size() << ' ';
	for (const Flokk& f : v.flokker) { o << f.id << ' ' << int(f.aerend) << ' ' << f.fra << ' ' << f.til << ' ' << f.hjem << ' ' << f.folk << ' ' << f.vakter << ' ' << f.utstyr << ' ' << f.gikk << ' ' << f.framme << ' ' << int(f.vil) << ' ' << f.sett << ' ' << f.doede << ' ' << f.skadde << ' ' << f.vant << ' '; Tall(o, f.gods, GODS); o << f.nytt.size() << ' '; for (const auto& [by, k] : f.nytt) { o << by << ' '; Skriv(o, k); } }
	o << v.krav.by << ' ' << v.krav.frist << ' ' << v.krav.svart << ' '; Tall(o, v.krav.gods, GODS); const Tilbud& t = v.tilbud; o << t.by << ' ' << t.faar << ' ' << t.faarAntall << ' ' << t.gir << ' ' << t.girAntall << ' ' << t.frist << ' ';
	o << v.rykter.size() << ' '; for (const Nyhet& n : v.rykter) Skriv(o, n);
	for (int g = 0; g < GODS; ++g) o << v.laget[g] << ' ' << v.brukt[g] << ' ' << v.inn[g] << ' ' << v.ut[g] << ' ';
	o << v.fodt << ' ' << v.doede << ' ' << v.kom << ' ' << v.dro << ' ';
}

bool Les(std::istream& i, Verden& ut)
{
	Verden v; int utgave = 0, n = 0; i >> utgave >> v.rng >> v.nesteFlokk >> v.sistTrussel >> n; if (!i || utgave != UTGAVE || n < 0 || n > 200) return false;
	v.byer.resize(size_t(n)); v.vet.resize(size_t(n)); v.vennskap.resize(size_t(n) * n); const auto by = [&](int b) { return b >= -1 && b < n; }; const auto gods = [](int g) { return g >= 0 && g < GODS; };
	for (int j = 0; j < n; ++j)
	{
		By& b = v.byer[size_t(j)]; Vet& k = v.vet[size_t(j)]; int biom = 0; i >> b.navn >> b.x >> b.y >> biom >> b.lever >> b.grunnlagt >> b.forlatt >> b.hus >> b.jord >> b.avling >> b.sult >> b.kulde >> b.syk >> b.stridslyst >> b.handel >> b.tillit >> b.kjenner >> b.fred >> b.skatt >> b.ute;
		Tall(i, b.alder, ALDRE); Tall(i, b.lager, GODS); if (!Les(i, k) || biom < 0 || biom >= ALLE_BIOMER) return false;
		if (*std::min_element(b.alder, b.alder + ALDRE) < 0 || *std::min_element(b.lager, b.lager + GODS) < 0) return false;
		b.biom = Biom(biom); std::replace(b.navn.begin(), b.navn.end(), '_', ' ');
	}
	Tall(i, v.vennskap.data(), n * n); int m = 0; i >> m; if (!i || m < 0 || m > 10000) return false;
	for (int j = 0; j < m; ++j) { Flokk f; int a = 0, vil = 0; i >> f.id >> a >> f.fra >> f.til >> f.hjem >> f.folk >> f.vakter >> f.utstyr >> f.gikk >> f.framme >> vil >> f.sett >> f.doede >> f.skadde >> f.vant; Tall(i, f.gods, GODS); if (!i || a < 0 || a >= int(Aerend::Antall) || !by(f.fra) || !by(f.til) || f.fra == f.til || !gods(vil)) return false; f.aerend = Aerend(a); f.vil = Gods(vil);
		int antall = 0; i >> antall; if (!i || antall < 0 || antall > n) return false; for (int q = 0; q < antall; ++q) { int b = 0; Vet k; i >> b; if (!Les(i, k) || b < 0 || !by(b)) return false; f.nytt.push_back({b, k}); }
		v.flokker.push_back(f); }
	i >> v.krav.by >> v.krav.frist >> v.krav.svart; Tall(i, v.krav.gods, GODS); Tilbud& t = v.tilbud; i >> t.by >> t.faar >> t.faarAntall >> t.gir >> t.girAntall >> t.frist >> m; if (!i || !by(v.krav.by) || !by(t.by) || !gods(t.faar) || !gods(t.gir) || m < 0 || m > 1000) return false;
	for (int j = 0; j < m; ++j) { Nyhet r; int s = 0; i >> s >> r.by >> r.annen >> r.dag >> r.tall >> r.flokk >> r.doede >> r.skadde >> r.vant; Tall(i, r.gods, GODS); if (!i || s < 0 || s >= Nyhet::Antall || r.by < 0 || !by(r.by) || !by(r.annen)) return false; r.slag = Nyhet::Slag(s); v.rykter.push_back(r); }
	for (int g = 0; g < GODS; ++g) i >> v.laget[g] >> v.brukt[g] >> v.inn[g] >> v.ut[g];
	i >> v.fodt >> v.doede >> v.kom >> v.dro; if (!i) return false; ut = std::move(v); return true;
}

// ------------------------------------------------ tekst
const char* Tekst(Gods g) { return g == Mat ? "food" : g == Ved ? "wood" : "stone"; }
static std::string Antall(int n, const char* en, const char* flere) { return std::to_string(n) + " " + (n == 1 ? en : flere); }
static std::string Varer(const Nyhet& n, int fortegn)
{
	std::vector<std::string> d; for (int g = 0; g < GODS; ++g) if (n.gods[g] * fortegn > 0) d.push_back(std::to_string(n.gods[g] * fortegn) + " " + Tekst(Gods(g)));
	std::string s; for (size_t i = 0; i < d.size(); ++i) s += (i ? i + 1 == d.size() ? " and " : ", " : "") + d[i]; return s.empty() ? "nothing" : s;
}
static std::string Tap(const Nyhet& n) { return n.doede + n.skadde == 0 ? " No one was hurt." : " " + std::to_string(n.doede) + " died and " + std::to_string(n.skadde) + (n.skadde == 1 ? " was wounded." : " were wounded."); }

std::string Tekst(const Verden& v, const Nyhet& n)
{
	const std::string by = v.byer[size_t(n.by)].navn;
	switch (n.slag)
	{
	case Nyhet::Funnet: return "You found " + by;
	case Nyhet::Hort: return "Travellers speak of a town called " + by;
	case Nyhet::Handler: return "Traders from " + by + " offer " + Varer(n, 1) + " for " + Varer(n, -1);
	case Nyhet::Krever: return by + " demands " + Varer(n, -1) + " within " + Antall(n.tall, "day", "days") + ", or they will come and take it";
	case Nyhet::Truer: return "Fighters from " + by + " are on their way. They can be here in " + Antall(n.tall, "day", "days");
	case Nyhet::Paavei: return Antall(n.tall, "stranger", "strangers") + " from " + by + " seen on the way here";
	case Nyhet::Angrepet: return (n.vant ? "You drove off the attack from " + by + "." : by + " raided the village and took " + Varer(n, -1) + ".") + Tap(n);
	case Nyhet::Hjelper: return by + " heard you were hungry and sent " + Varer(n, 1);
	case Nyhet::Fred: return by + " agreed to keep the peace for a year";
	case Nyhet::Hjem: if (!n.tall) return "No one came back from " + by;
		return "Your group is back from " + by + " with " + Varer(n, 1) + (n.doede + n.skadde ? "." + Tap(n) : std::string());
	case Nyhet::Skatt: return by + " paid tribute: " + Varer(n, 1);
	case Nyhet::Flyktninger: return Antall(n.tall, "person", "people") + " fled the hunger in " + by;
	case Nyhet::Forlatt: return by + " has been abandoned";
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
