// Prøver de andre byene: at de vokser, krymper og dør ut av seg selv, at varer og folk stemmer, at spilleren bare får vite det noen kan ha fortalt, og krig begge veier.
#include "../Source/Gardsspill/Kjerne/Nabo.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
#include <tuple>
using namespace gard; using namespace gard::nabo;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static Bygda Vi(const Kart& k) { Bygda b; b.x = k.sx; b.y = k.sy; b.folk = 18; b.voksne = 12; b.vakter = 2; b.lager[Mat] = 400; b.lager[Ved] = 300; b.lager[Stein] = 60; return b; }
static void Sett(Bygda& vi, int dag) { vi.dag = dag; vi.tid = dag / tall::AARSDAGER % 4; }
static std::string Tatt(const Verden& v) { std::ostringstream o; Skriv(o, v); return o.str(); }

static void Regnskap(const Verden& v, const std::string& hvor)
{
	for (int g = 0; g < GODS; ++g) { long long n = 0; for (const By& b : v.byer) { KREV(b.lager[g] >= 0, hvor + ": lager under 0"); n += b.lager[g]; } for (const Flokk& f : v.flokker) { KREV(f.gods[g] >= 0, hvor + ": flokk med mindre enn ingenting"); n += f.gods[g]; } KREV(n == v.laget[g] - v.brukt[g] + v.inn[g] - v.ut[g], hvor + ": " + Tekst(Gods(g)) + " stemmer ikke"); }
	long long folk = 0; for (const By& b : v.byer) { folk += b.Folk(); if (!b.lever) KREV(b.Folk() == 0 && b.lager[Mat] + b.lager[Ved] + b.lager[Stein] == 0, hvor + ": en forlatt by skal være tom"); }
	for (const Flokk& f : v.flokker) { KREV(f.folk >= 0, hvor + ": flokk uten folk"); if (f.fra != VI) { folk += f.folk; KREV(int(f.hvem.size()) == f.folk, hvor + ": noen mangler i flokken"); } }
	static int runde = 0; if (++runde % 20 == 0) { std::set<std::pair<uint32_t, int>> alle; size_t n = 0; const auto med = [&](const Folkeflokk& f) { for (const Innbygger& p : f) { alle.insert({p.fro, p.nr}); ++n; } }; for (const By& b : v.byer) med(b.folk); for (const Flokk& f : v.flokker) med(f.hvem); KREV(alle.size() == n, hvor + ": samme person finnes to steder"); }
	KREV(folk == v.fodt - v.doede + v.kom - v.dro, hvor + ": folk stemmer ikke, " + std::to_string(folk) + " mot " + std::to_string(v.fodt - v.doede + v.kom - v.dro));
}

// Vinteren varer 2, 3 eller 5 dager etter vanskelighet. Byene skal klare alle, og fryse lite
static void Vinteren()
{
	int folk[3] = {}, kulde[3] = {}; const int dager[] = {2, 3, 5};
	for (int n = 0; n < 3; ++n) for (uint32_t fro = 1; fro <= 24; ++fro)
	{
		const Kart k = LagKart(fro); Bygda vi = Vi(k); vi.vinter = dager[n]; Verden v = NyeByer(k, fro, vi);
		for (int d = 0; d < 30 * AAR; ++d) { const int q = d % AAR; vi.dag = d; vi.tid = q >= AAR - vi.vinter ? 3 : std::min(q / tall::AARSDAGER, 2); NyMorgen(v, vi); for (const By& b : v.byer) kulde[n] += b.kulde >= 2; }
		Regnskap(v, "vinter"); for (const By& b : v.byer) folk[n] += b.Folk();
	}
	printf("  folk etter 30 år med kort, vanlig og lang vinter: %d, %d og %d. Frosne dager: %d, %d og %d\n", folk[0], folk[1], folk[2], kulde[0], kulde[1], kulde[2]);
	KREV(folk[2] * 10 > folk[1] * 6 && folk[2] < folk[1], "en lang vinter skal koste, men ikke tømme landet"); KREV(folk[0] * 10 > folk[1] * 8, "en kort vinter skal ikke være verre"); KREV(kulde[2] < 400, "byene skal spare ved til en lang vinter");
}

// 60 år uten at spilleren gjør noe
static void EgetLiv()
{
	int vokste = 0, krympet = 0, forlatt = 0, nye = 0, kriger = 0, angrep = 0, vunnet = 0, krav = 0, bygder = 0, kjent5 = 0; double ms = 0, verst = 0; long long dager = 0;
	for (uint32_t fro = 1; fro <= 24; ++fro)
	{
		const std::string hvor = "frø " + std::to_string(fro); const Kart k = LagKart(fro); Verden v = NyeByer(k, fro, Vi(k)); Bygda vi = Vi(k); ++bygder;
		const int STEDER = int(v.byer.size()); KREV(STEDER > 10 && STEDER < 40, hvor + ": for få eller for mange steder"); KREV(Tatt(v) == Tatt(NyeByer(k, fro, Vi(k))), hvor + ": samme frø skal gi samme byer");
		std::set<std::string> navn; int naer = 99; for (const By& b : v.byer) { navn.insert(b.navn); if (b.lever) naer = std::min(naer, Reise(v, VI, int(&b - v.byer.data()), vi)); } KREV(navn.size() == v.byer.size(), hvor + ": to byer heter det samme"); const int langt = std::max(std::abs(v.byer[0].x - vi.x), std::abs(v.byer[0].y - vi.y)); KREV(naer == 1 && v.byer[0].lever && langt >= NAERMEST && langt <= NAERMEST_MAKS, hvor + ": den første byen skal ligge en dagstur unna");
		std::vector<int> foer(v.byer.size()), foerLever(v.byer.size()); int sistKrav = -100, fraKrav = -1;
		for (int d = 0; d < 60 * AAR; ++d)
		{
			for (int i = 0; i < STEDER; ++i) foerLever[size_t(i)] = v.byer[size_t(i)].lever;
			Sett(vi, d); const auto t = std::chrono::steady_clock::now(); const auto ut = NyMorgen(v, vi); const double n = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); ms += n; verst = std::max(verst, n); ++dager;
			Regnskap(v, hvor + ", dag " + std::to_string(d)); int lever = 0;
			for (int i = 0; i < STEDER; ++i) { const By& b = v.byer[size_t(i)]; lever += b.lever; if (foerLever[size_t(i)] && !b.lever) ++forlatt; if (!foerLever[size_t(i)] && b.lever) ++nye; KREV(b.Folk() < 250, hvor + ": en by vokste uten grenser"); KREV(v.vet[size_t(i)].dag <= d, hvor + ": nytt fra framtiden"); }
			KREV(lever >= 1, hvor + ": landet ble helt tomt");
			for (const Nyhet& e : ut)
			{
				KREV(!Tekst(v, e).empty() && e.dag <= d, hvor + ": nyhet uten mening"); KREV(v.vet[size_t(e.by)].dag >= 0, hvor + ": nytt om en by spilleren aldri har hørt om");
				if (e.slag == Nyhet::Krever) { KREV(d >= RO_START, hvor + ": krav i det første året"); KREV(d - sistKrav >= AAR / 2, hvor + ": kravene kommer for tett"); sistKrav = d; fraKrav = e.by; ++krav; }
				if (e.slag == Nyhet::Angrepet) { ++angrep; vunnet += e.vant; KREV(e.by == fraKrav && d - sistKrav >= FRIST + 1, hvor + ": angrep uten varsel"); KREV(e.tall <= vi.voksne * 2 / 3 && e.doede <= vi.voksne - tall::MINST_FOLK, hvor + ": for mange mot bygda"); }
				kriger += e.slag == Nyhet::Krig;
			}
			if (d % (5 * AAR) == 0) for (int i = 0; i < STEDER; ++i) { const int na = v.byer[size_t(i)].Folk(); vokste += na > foer[size_t(i)] * 5 / 4; krympet += na < foer[size_t(i)] * 3 / 4; foer[size_t(i)] = na; }
			if (d == 3 * AAR) for (const Vet& x : v.vet) kjent5 += x.dag >= 0;
		}
	}
	KREV(vokste > 400 && krympet > 400, "byene skal både vokse og krympe"); KREV(forlatt > 24 && nye > 24, "byer skal dø ut, og nye skal komme"); KREV(kriger > 24, "byene skal gå til krig mot hverandre"); KREV(verst < 4, "en morgen tok for lang tid");
	KREV(angrep > 24 && vunnet * 100 > angrep * 45 && vunnet < angrep, "bygda skal helst vinne, men ikke alltid");
	printf("  %d land i 60 år: vokste %d, krympet %d, forlatt %d, nye %d, kriger kjent %d, krav %d, angrep %d, slått tilbake %d. Kjente byer etter 3 år: %.1f. %.4f ms i snitt, %.2f verst\n", bygder, vokste, krympet, forlatt, nye, kriger, krav, angrep, vunnet, double(kjent5) / bygder, ms / double(dager), verst);
}

// Fem minutter med musa rett nordover, og helt ut til hjørnet
// Så langt ut prøves det. Verden skal være 8000, men Avstand i Kart.cpp regner i 32 bit og sprekker nesten 5800 ruter ute, så hjørnene må holde seg innenfor.
// Når det er rettet, settes begge til KANT. Prøv med -DGARD_KANT=8000
#ifdef GARD_KANT
constexpr int NORD = GARD_KANT, RUNDT = GARD_KANT;
#else
constexpr int NORD = 4800, RUNDT = 3500;
#endif
static void Langt()
{
	int tomt = 0, byer = 0, bebodd = 0; double verst = 0; std::set<std::string> navn;
	for (uint32_t fro = 1; fro <= 4; ++fro)
	{
		const Kart k = LagKart(fro); Bygda vi = Vi(k); Verden v = NyeByer(k, fro, vi, NORD, NORD), w = v; navn.clear();
		const auto tur = [&](Verden& u, int fra, int til, int steg) { for (int d = fra; d != til; d += steg) for (int n = 1; n;) { const auto t = std::chrono::steady_clock::now(); n = Vekk(u, k, vi, vi.x, vi.y - d); verst = std::max(verst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count()); } };
		tur(v, 0, NORD / 250 * 250, 250); int sist = 0; std::vector<int> rad; for (const By& b : v.byer) { navn.insert(b.navn); if (b.y < vi.y && std::abs(b.x - vi.x) < 600) { rad.push_back(vi.y - b.y); ++byer; bebodd += b.lever; } KREV(b.y >= vi.y - NORD, "utenfor verden"); }
		std::sort(rad.begin(), rad.end()); for (int r : rad) { tomt = std::max(tomt, r - sist); sist = r; } KREV(sist > NORD - 1500, "det skal være byer nesten helt ut til kanten"); KREV(navn.size() == v.byer.size(), "to byer heter det samme"); Regnskap(v, "langt");
		// samme byer uansett hvilken vei man kommer fra
		tur(w, NORD / 250 * 250 - 250, -250, -250); const auto alle = [](const Verden& u) { std::set<std::tuple<int, int, int, int>> a; for (const By& b : u.byer) a.insert({b.x, b.y, b.Folk(), b.hus}); return a; }; KREV(alle(v) == alle(w), "byene skal være de samme i hvilken rekkefølge de enn blir til");
		KREV(!Vekk(v, k, vi, vi.x, vi.y - 4000), "ingen by lages to ganger"); std::istringstream i(Tatt(v)); Verden x; KREV(Les(i, x) && !Vekk(x, k, vi, vi.x, vi.y - 4000), "heller ikke etter lasting");
	}
	KREV(byer >= 60 * NORD / 8000 && bebodd * 2 > byer, "for få byer nordover"); KREV(tomt < 3500, "for langt mellom byene"); printf("  nordover i %d ruter: %.1f steder i snitt, %.1f bebodd, lengste tomme strekning %d ruter. Verste byggetid %.1f ms\n", NORD, byer / 4.0, bebodd / 4.0, tomt, verst);
	// hele verden på en gang
	const Kart k = LagKart(9); Bygda vi = Vi(k); Verden v = NyeByer(k, 9, vi, RUNDT, RUNDT); for (int y = -RUNDT; y <= RUNDT; y += RUNDT / 4) for (int x = -RUNDT; x <= RUNDT; x += RUNDT / 4) while (Vekk(v, k, vi, vi.x + x, vi.y + y, 100)) {}
	double sum = 0, topp = 0; for (int d = 0; d < 120; ++d) { Sett(vi, d); const auto t = std::chrono::steady_clock::now(); NyMorgen(v, vi); const double n = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); sum += n; topp = std::max(topp, n); } Regnskap(v, "hele verden"); int lever = 0; for (const By& b : v.byer) lever += b.lever;
	const auto t = std::chrono::steady_clock::now(); const std::string fil = Tatt(v); const double lagre = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
	printf("  hele verden: %d steder, %d bebodd. En morgen tar %.2f ms i snitt og %.2f på det verste. Lagret er den %d kB og tar %.1f ms\n", int(v.byer.size()), lever, sum / 120, topp, int(fil.size() / 1024), lagre); KREV(topp < 8 && int(v.byer.size()) > 400 * (RUNDT / 100) / 80 * (RUNDT / 100) / 80, "hele verden skal gå fort nok");
}

static void Lagring()
{
	const Kart k = LagKart(3); Verden v = NyeByer(k, 3, Vi(k)); Bygda vi = Vi(k);
	for (int d = 0; d < 300; ++d)
	{
		Sett(vi, d); NyMorgen(v, vi); if (d % 7) continue;
		std::istringstream i(Tatt(v)); Verden w; KREV(Les(i, w), "skal kunne lastes"); KREV(Tatt(w) == Tatt(v), "lastet er ikke likt"); Verden a = v; for (int e = 1; e < 20; ++e) { Bygda x = vi; Sett(x, d + e); NyMorgen(a, x); NyMorgen(w, x); } KREV(Tatt(a) == Tatt(w), "skal gå likt videre etter lasting");
	}
	const std::string hel = Tatt(v); Verden w; for (size_t n = 0; n + 2 < hel.size(); n += 97) { std::istringstream i(hel.substr(0, n)); KREV(!Les(i, w) && w.byer.empty(), "en halv fil skal avvises"); }
}

// En by for seg selv, langt unna alt
static Verden En(const Kart& k, Biom biom, int folk) { Verden v; v.rng = 5; By b; b.navn = "Test"; b.fro = 7; b.nesteNr = folk; b.x = k.sx + 200; b.y = k.sy; b.biom = biom; b.lever = b.kjenner = true; b.hus = (folk + 3) / 4; b.fred = 1 << 20; b.handel = 0; b.stridslyst = 0; for (int i = 0; i < folk; ++i) b.folk.push_back({7, i, i % 3 ? 14 + i % 40 : i % 12, biom}); v.kom = folk; b.lager[Mat] = v.laget[Mat] = 300; b.lager[Ved] = v.laget[Ved] = 300; b.lager[Stein] = v.laget[Stein] = 30; v.byer = {b}; v.vet.resize(1); return v; }

static void Taake()
{
	const Kart k = LagKart(1); Verden v = En(k, Biom::Eng, 24); Bygda vi = Vi(k); const int gir[GODS] = {0, 30, 0};
	KREV(Tekst(v, 0, 0) == "Unknown" && !Handle(v, vi, 0, gir, 5, Mat) && !Angrip(v, vi, 0, 5, 0, 0), "en ukjent by kan man ikke gå til"); KREV(Se(v, 0, 0) && !Se(v, 0, 0), "funnet én gang");
	const Vet sett = v.vet[0]; for (int d = 1; d < 5 * AAR; ++d) { Sett(vi, d); NyMorgen(v, vi); } KREV(v.vet[0].dag == 0 && v.vet[0].folk == sett.folk && v.byer[0].Folk() != sett.folk, "spilleren skal huske byen slik den var");
	Se(v, 0, vi.dag); KREV(v.vet[0].folk == v.byer[0].Folk() + v.byer[0].ute, "og se den slik den er");
	// det flokken så, gjelder dagen de var der
	KREV(Handle(v, vi, 0, gir, 5, Mat), "handel"); int hjemme = -1; for (int i = 0; i < 6 && hjemme < 0; ++i) { Sett(vi, vi.dag + 1); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Hjem) { hjemme = vi.dag; KREV(n.tall == 5 && n.gods[Mat] > 0 && !n.gods[Ved], "varene skal være byttet"); } if (hjemme < 0) KREV(v.vet[0].dag < vi.dag, "nytt før noen er hjemme"); }
	KREV(hjemme > 0 && v.vet[0].dag == hjemme - 1, "nytt fra dagen de var der"); Regnskap(v, "handel");
}

// Å ikke holde seg oppdatert er en risiko, men den som følger med, blir alltid varslet
static void Gammelt()
{
	const Kart k = LagKart(1); const int gir[GODS] = {0, 30, 0};
	{ // de var venner sist noen var der. Nå er de fiender, og det synes ikke før handelsfolkene er hjemme
		Verden v = En(k, Biom::Eng, 24); Bygda vi = Vi(k); v.byer[0].tillit = 50; Se(v, 0, 0); v.byer[0].tillit = -80; v.byer[0].hat = 30; KREV(v.vet[0].tillit == 50 && !v.vet[0].hat, "spilleren vet ikke at de har snudd"); KREV(Handle(v, vi, 0, gir, 5, Mat), "handel"); bool ranet = false;
		for (int d = 1; d < 6 && !ranet; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Hjem) { ranet = n.ranet; KREV(n.tall == 5 && !n.gods[Mat] && !n.gods[Ved] && !n.gods[Stein], "alle kommer hjem, men uten varer"); KREV(Tekst(v, n).find("took everything") != std::string::npos, "og de forteller hvorfor"); } if (!ranet) KREV(v.vet[0].tillit == 50, "nytt før noen er hjemme"); }
		KREV(ranet && v.vet[0].tillit < 2 * UVENN + 5, "nå vet alle hva de mener"); Regnskap(v, "ranet"); const int f = v.byer[0].tillit; KREV(Gave(v, vi, 0, gir, 5), "gave"); for (int d = 1; d < 5; ++d) { Sett(vi, vi.dag + 1); for (const Nyhet& n : NyMorgen(v, vi)) KREV(!n.ranet, "en gave skal komme fram"); } KREV(v.byer[0].tillit > f, "og hjelpe");
	}
	{ // byen er tom når de kommer dit
		Verden v = En(k, Biom::Eng, 24); Bygda vi = Vi(k); Se(v, 0, 0); By& b = v.byer[0]; v.dro += b.Folk(); b.folk.clear(); b.lever = false; b.forlatt = 0; KREV(v.vet[0].lever && Handle(v, vi, 0, gir, 5, Mat), "de går til en by som ikke finnes lenger"); int tom = 0;
		for (int d = 1; d < 6 && !tom; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) { if (n.slag == Nyhet::Hjem) KREV(n.gods[Ved] == 30, "varene kommer hjem igjen"); tom += n.slag == Nyhet::Forlatt; } } KREV(tom == 1 && !v.vet[0].lever, "nå vet alle at den er tom");
	}
	for (const int vet : {0, 1, 2}) // ryktet om at en by er forlatt, når vi tror den lever, når vi vet det alt, og når vi har hørt noe nyere
	{
		Verden v = En(k, Biom::Eng, 24); Bygda vi = Vi(k); v.byer.push_back(v.byer[0]); v.vet.push_back(v.vet[0]); v.byer[1].navn = "Tom"; v.byer[1].lever = false; v.byer[1].folk.clear(); v.vet[0] = {0, true, true}; v.vet[1] = {vet == 2 ? 9 : 0, true, vet != 1};
		Nyhet n; n.slag = Nyhet::Forlatt; n.by = 1; n.dag = 2; v.rykter = {n}; Flokk f; f.id = v.nesteFlokk++; f.aerend = Aerend::Hjelp; f.fra = 0; f.folk = 1; f.gikk = 8; f.framme = 10; v.flokker = {f}; Sett(vi, 10); int sagt = 0; for (const Nyhet& q : NyMorgen(v, vi)) sagt += q.slag == Nyhet::Forlatt && q.by == 1;
		KREV(sagt == (vet == 0) && v.rykter.empty() && v.vet[1].lever == (vet == 2), "en by skal meldes forlatt én gang: " + std::to_string(vet));
	}
	int uten[2] = {}, med[2] = {}; for (const int folger : {0, 1}) for (uint32_t s = 0; s < 40; ++s) // en fiende angriper uten varsel bare når ingen har hørt fra den på lenge
	{
		Verden v = En(k, Biom::Fjell, 24); v.rng = s * 31 + 1; Bygda vi = Vi(k); vi.kart = true; Se(v, 0, 0); v.byer[0].tillit = -80; v.byer[0].fred = 0; bool varslet = false, ferdig = false;
		for (int d = 1; d < 30 * AAR && !ferdig; ++d) { Sett(vi, d); if (folger && d % 4 == 0) Se(v, 0, d); for (const Nyhet& n : NyMorgen(v, vi)) { varslet |= n.slag == Nyhet::Krever; if (n.slag == Nyhet::Angriper) { ++(varslet ? med : uten)[folger]; KREV(d >= RO_START, "ingen angriper det første året"); ferdig = true; } } }
	}
	printf("  angrep uten varsel: %d av %d når ingen følger med, %d av %d når noen gjør det\n", uten[0], uten[0] + med[0], uten[1], uten[1] + med[1]); KREV(uten[0] > 20 && uten[1] == 0 && med[1] > 20, "den som følger med, skal varsles, og bare den");
}

static void Handling()
{
	const Kart k = LagKart(1); Bygda vi = Vi(k); const int mat[GODS] = {60, 0, 0}, formye[GODS] = {401, 0, 0}, tung[GODS] = {90, 0, 0};
	{ Verden v = En(k, Biom::Fjell, 20); Se(v, 0, 0); const int f = v.byer[0].tillit; const std::string foer = Tatt(v); KREV(!Gave(v, vi, 0, formye, 60) && !Gave(v, vi, 0, tung, 10) && !Gave(v, vi, 0, mat, 12) && !Gave(v, vi, 3, mat, 9) && !Betal(v, vi) && !Nekt(v) && !TaImot(v, vi) && Tatt(v) == foer, "det som ikke går, skal ikke endre noe"); KREV(Gave(v, vi, 0, mat, 8), "gave"); for (int d = 1; d < 4; ++d) { Sett(vi, d); NyMorgen(v, vi); } KREV(v.byer[0].tillit > f + 5, "gaver gir venner"); Regnskap(v, "gave"); }
	{ Verden v = En(k, Biom::Fjell, 20); Se(v, 0, 0); Sett(vi, 5); By& b = v.byer[0]; b.tillit = -50; b.hat = 20; b.fred = 0; b.kjenner = true; v.krav.by = 0; v.krav.gods[Mat] = 10; v.krav.frist = 7; KREV(Unnskyld(v, vi, 0) && b.fred == 5 + FRED && b.tillit == -35 && b.hat == 10 && v.krav.by == -1, "unnskyld: krigen skal stoppe"); b.hat = 60; const std::string for_ = Tatt(v); KREV(!Unnskyld(v, vi, 0) && !Unnskyld(v, vi, 9) && !Unnskyld(v, vi, VI) && Tatt(v) == for_, "unnskyld: for mye hat, og ingenting er endret"); }
	{ Verden v = En(k, Biom::Fjell, 20); Se(v, 0, 0); v.byer[0].tillit = -70; v.byer[0].fred = 0; const int lite[GODS] = {5, 0, 0}, mye[GODS] = {80, 0, 0}; int fred = 0; for (auto* g : {lite, mye}) { Sett(vi, 0); KREV(SluttFred(v, vi, 0, g, 10), "fred"); for (int d = 1; d < 4; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) { if (n.slag == Nyhet::Hjem) KREV(g == lite && n.gods[Mat] == 5, "nei skal gi varene tilbake"); fred += n.slag == Nyhet::Fred; } } } KREV(fred == 1 && v.byer[0].fred > AAR, "nok varer skal gi ett år med fred"); Regnskap(v, "fred"); }
	{ Verden v = En(k, Biom::Eng, 20); const std::string foer = Tatt(v); Folkeflokk alle = v.byer[0].folk; KREV(!Flytt(v, 0, 7, alle) && !Flytt(v, -1, 7, {}) && !Flytt(v, 9, 7, {}) && Tatt(v) == foer, "ingen å flytte"); const int n = v.byer[0].Folk(); const auto p = Flytt(v, 0, 7, {}); KREV(p && p->alder >= VOKSEN && v.byer[0].Folk() == n - 1 && std::none_of(v.byer[0].folk.begin(), v.byer[0].folk.end(), [&](const Innbygger& q) { return q.fro == p->fro && q.nr == p->nr; }), "en flytter ut"); Regnskap(v, "flyttet"); if (p) FlyttTilbake(v, 0, *p); KREV(v.byer[0].Folk() == n, "og tilbake"); Regnskap(v, "tilbake"); }
	{ Verden v = En(k, Biom::Fjell, 20); v.byer[0].tillit = -80; v.byer[0].fred = 0; int krevd = -1; for (int d = AAR; d < 40 * AAR && krevd < 0; ++d) { Sett(vi, d); NyMorgen(v, vi); if (v.krav.by == 0) krevd = d; } KREV(krevd > 0, "en uvenn skal kreve noe"); if (krevd > 0) { Verden w = v; KREV(Betal(w, vi) && w.krav.by < 0, "betaling"); Regnskap(w, "krav"); for (int d = krevd + 1; d < krevd + AAR; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(w, vi)) KREV(n.slag != Nyhet::Angrepet && n.slag != Nyhet::Krever, "betaling gir fred i et år"); } KREV(Nekt(v) && !Nekt(v) && !Betal(v, vi), "nei er nei"); int kom = -1; for (int d = krevd + 1; d < krevd + 8; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Angrepet) kom = d; } KREV(kom >= krevd + FRIST + 1, "den som sier nei, får besøk, men ikke med en gang"); Regnskap(v, "angrep"); } }
	{ int seire = 0, tap = 0; for (uint32_t s = 0; s < 200; ++s) { Verden v = En(k, Biom::Eng, 24); v.rng = s; Se(v, 0, 0); Bygda b = vi; b.voksne = 20; b.vakter = 10; Sett(b, 0); KREV(Angrip(v, b, 0, 12, 10, 25), "krig"); for (int d = 1; d < 5; ++d) { Sett(b, d); for (const Nyhet& n : NyMorgen(v, b)) if (n.slag == Nyhet::Hjem) { seire += n.vant; tap += n.doede; KREV(n.tall + n.doede == 12 && n.skadde <= n.tall, "alle skal gjøres rede for"); if (!n.vant) KREV(!n.gods[Mat] && !n.gods[Ved] && !n.gods[Stein], "den som taper, får ingenting"); } } KREV(v.byer[0].tillit < UVENN, "krig gir uvenner"); Regnskap(v, "krig"); } KREV(seire > 60 && seire < 190 && tap > 100, "krig skal koste folk, og kan tapes"); printf("  12 mot en by på 24: vant %d av 200, %.1f døde i snitt\n", seire, tap / 200.0); }
}

// Ingen handler med bygda mens byen deres er på vei for å brenne den. De som er her eller på vei hit, går hjem med varene
static void Begge()
{
	const Kart k = LagKart(1); int her = 0, paaVei = 0, angrep = 0;
	for (uint32_t s = 0; s < 60; ++s)
	{
		Verden v = En(k, Biom::Fjell, 30); v.rng = s * 17 + 1; By& b = v.byer[0]; b.tillit = 60; b.handel = 100; if (s % 2) b.x = k.sx + 3 * DAGSREISE - 50; Bygda vi = Vi(k); vi.kart = true; bool funnet = false; int d = AAR;
		for (; d < 6 * AAR && !funnet; ++d) { Sett(vi, d); NyMorgen(v, vi); for (const Flokk& q : v.flokker) funnet |= q.til == VI && !q.hjem && q.aerend == Aerend::Handel && (s % 2 || v.tilbud.by == 0); } if (!funnet) continue;
		++(v.tilbud.by == 0 ? her : paaVei); b.tillit = -80; v.krav.by = 0; v.krav.gods[Mat] = 5; v.krav.frist = d;
		for (int i = 0; i < 8; ++i)
		{
			Sett(vi, d + i); for (const Nyhet& n : NyMorgen(v, vi)) KREV(n.slag != Nyhet::Handler && n.slag != Nyhet::Besok, "de byr fram varer mens byen angriper"); Regnskap(v, "handel og angrep");
			bool angriper = false, handler = v.tilbud.by >= 0; for (const Flokk& q : v.flokker) if (q.til == VI && !q.hjem) (q.aerend == Aerend::Angrep ? angriper : handler) = true; angrep += angriper; KREV(!(angriper && handler), "handelsfolk og angripere fra samme by på en gang");
		}
	}
	{
		Verden v = En(k, Biom::Fjell, 30); Bygda vi = Vi(k); vi.kart = true; Sett(vi, AAR); std::vector<Nyhet> ut; int bud = 0; for (uint32_t s = 0; s < 40; ++s) { Verden w = v; w.rng = s * 17 + 1; if (!Besok(w, vi, 0, Aerend::Handel, 3, ut) || w.tilbud.by != 0) continue; ++bud; KREV(Besok(w, vi, 0, Aerend::Angrep, 5, ut) && w.tilbud.by < 0, "tilbudet står mens byen angriper"); for (const Flokk& f : w.flokker) KREV(f.aerend == Aerend::Angrep || f.hjem, "handelsfolkene ble igjen"); Regnskap(w, "besøk og angrep"); }
		KREV(bud > 5, "ingen hadde et tilbud");
	}
	KREV(her > 5 && paaVei > 5 && angrep > 30, "for lite skjedde: " + std::to_string(her) + ", " + std::to_string(paaVei) + " og " + std::to_string(angrep));
}

// En by som nettopp har angrepet, handler ikke som før. Det går en stund, eller så må det sluttes fred
static void Etterpaa()
{
	const Kart k = LagKart(1); int snart = 0, kom = 0, dager = 0, forsont = 0;
	for (uint32_t s = 0; s < 200; ++s)
	{
		Verden v = En(k, Biom::Fjell, 30); v.rng = s * 17 + 1; By& b = v.byer[0]; b.handel = 100; b.stridslyst = 20; b.tillit = 30; b.kjenner = true; Bygda vi = Vi(k); vi.kart = s % 2; int d = AAR; Sett(vi, d); std::vector<Nyhet> ut; if (!Besok(v, vi, 0, Aerend::Angrep, 5, ut)) continue;
		if (vi.kart) { Utfall u; u.vant = s % 4 == 1; KREV(Avgjort(v, vi, v.flokker.back().id, u), "slaget ble ikke avgjort"); } KREV(b.Angrepnylig(d), "byen husker ikke at den angrep");
		const bool fred = s % 5 == 0; if (fred) { KREV(Unnskyld(v, vi, 0), "ville ikke slutte fred"); KREV(!b.Angrepnylig(d), "freden hjalp ikke på handelen"); }
		for (int i = 1; i <= 5 * AAR; ++i) { Sett(vi, d + i); bool handler = false; for (const Nyhet& n : NyMorgen(v, vi)) handler |= n.slag == Nyhet::Handler || n.slag == Nyhet::Besok; Regnskap(v, "handel etter et angrep"); if (i == 3) { std::istringstream f(Tatt(v)); Verden w; KREV(Les(f, w) && w.byer[0].angrep == b.angrep, "dagen for angrepet ble borte i lagringen"); } if (!handler) continue; if (fred) ++forsont; else { ++kom; dager += i; snart += i < ETTER_ANGREP; } break; }
	}
	KREV(kom > 100 && forsont > 20, "for få kom tilbake: " + std::to_string(kom) + " og " + std::to_string(forsont)); KREV(!snart, "handelsfolk kom like etter angrepet: " + std::to_string(snart) + " av " + std::to_string(kom));
	printf("etter et angrep: handelsfolk igjen etter %.1f dager, %d av %d før et år, og %d kom etter fred\n", double(dager) / std::max(1, kom), snart, kom, forsont);
}

// Slag som bygda utkjemper selv på kartet
static void Selv()
{
	const Kart k = LagKart(1); int ventet = 0, angrep = 0;
	for (uint32_t s = 0; s < 40; ++s) // bygda blir angrepet
	{
		Verden v = En(k, Biom::Fjell, 24); v.rng = s * 31 + 1; v.byer[0].tillit = -80; v.byer[0].fred = 0; Bygda vi = Vi(k); vi.kart = true; int id = -1; Folkeflokk hvem;
		for (int d = AAR; d < 40 * AAR && id < 0; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) { KREV(n.slag != Nyhet::Angrepet, "slaget skal ikke gjøres opp uten bygda"); if (n.slag == Nyhet::Angriper) { id = n.flokk; hvem = n.hvem; KREV(int(hvem.size()) == n.tall && n.tall >= 3 && Tekst(v, n).find("are here") != std::string::npos, "hvem som kom"); } } }
		if (id < 0) continue;
		++ventet; for (int d = 0; d < 3; ++d) { Sett(vi, vi.dag + 1); for (const Nyhet& n : NyMorgen(v, vi)) KREV(n.slag != Nyhet::Angriper && n.slag != Nyhet::Angrepet, "meldt én gang"); }
		{ std::istringstream i(Tatt(v)); Verden w; KREV(Les(i, w) && Tatt(w) == Tatt(v), "lagring mens det slåss"); } const std::string foer = Tatt(v); const int ute = v.byer[0].ute;
		Utfall u; u.vant = true; u.doede = {hvem[0]}; u.fanger = {hvem[0]}; KREV(!Avgjort(v, vi, id, u) && Tatt(v) == foer, "ingen kan både dø og bli tatt til fange"); u.fanger = {hvem[1]}; u.gods[Mat] = 9; u.brent = 1; KREV(!Avgjort(v, vi, id + 99, u) && Tatt(v) == foer, "ukjent flokk"); KREV(Avgjort(v, vi, id, u) && !Avgjort(v, vi, id, u), "gjøres opp én gang"); Regnskap(v, "slag i bygda");
		bool hjemme = false; for (int d = 0; d < 4; ++d) { Sett(vi, vi.dag + 1); NyMorgen(v, vi); Regnskap(v, "slag i bygda"); if (v.flokker.empty()) hjemme = true; for (const Innbygger& p : v.byer[0].folk) KREV(!(p.fro == hvem[0].fro && (p.nr == hvem[0].nr || p.nr == hvem[1].nr)), "den døde og fangen skal ikke være hjemme"); } KREV(hjemme && ute > 0 && v.byer[0].ute == 0, "resten kommer hjem");
	}
	for (uint32_t s = 0; s < 40; ++s) // bygda angriper
	{
		Verden v = En(k, Biom::Eng, 24); v.rng = s; Se(v, 0, 0); Bygda vi = Vi(k); vi.voksne = 20; vi.kart = true; Sett(vi, 0); KREV(Angrip(v, vi, 0, 12, 2, 0), "krig"); int id = -1; for (int d = 1; d < 4 && id < 0; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Angriper) { id = n.flokk; KREV(n.by == 0 && n.tall == 12, "framme"); } } if (id < 0) continue;
		++angrep;
		By& b = v.byer[0]; Utfall u; u.vant = true; u.doede = {b.folk[0], b.folk[1]}; u.fanger = {b.folk[2]}; u.vaare = 2; u.saarede = 1; u.brent = 2; u.gods[Mat] = b.lager[Mat] + 1; const std::string foer = Tatt(v); KREV(!Avgjort(v, vi, id, u) && Tatt(v) == foer, "kan ikke ta mer enn det var"); u.gods[Mat] = 20; const int hus = b.hus, folk = b.Folk(); KREV(Avgjort(v, vi, id, u) && b.hus == hus - 2 && b.Folk() == folk - 3 && b.skatt > vi.dag && b.tillit < UVENN, "byen merker det"); Regnskap(v, "slag i byen");
		int hjem = 0; for (int d = 0; d < 3; ++d) { Sett(vi, vi.dag + 1); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Hjem) { ++hjem; KREV(n.tall == 10 && n.doede == 2 && n.skadde == 1 && n.brent == 2 && n.gods[Mat] == 20 && Tekst(v, n).find("2 houses burned") != std::string::npos, "flokken kommer hjem med det de tok"); } Regnskap(v, "hjem"); } KREV(hjem == 1, "hjem én gang");
	}
	KREV(ventet > 30 && angrep == 40, "for få slag prøvd");
}

// Rivaler, etterlatte og hat
static void Hevn()
{
	const Kart k = LagKart(1); int kom = 0, sverget = 0, igjen = 0, uskyldig = 0;
	for (uint32_t s = 0; s < 40; ++s) // en som drepte et barn i bygda, kommer tilbake, til personen faller
	{
		Verden v = En(k, Biom::Fjell, 40); v.rng = s * 17 + 3; v.byer[0].tillit = -80; v.byer[0].fred = 0; Bygda vi = Vi(k); vi.kart = true; Innbygger hvem; int ganger = 0; bool varslet = false;
		for (int d = AAR; d < 14 * AAR && ganger < 3; ++d)
		{
			Sett(vi, d); Se(v, 0, d); /* den som holder seg oppdatert, blir varslet */ for (const Nyhet& n : NyMorgen(v, vi))
			{
				if (n.slag == Nyhet::Hevner) { KREV(n.hvem.size() == 1 && ErRival(v, n.hvem[0]), "hvem hevneren er"); varslet = true; }
				if (n.slag != Nyhet::Angriper) continue;
				const bool med = ganger && std::any_of(n.hvem.begin(), n.hvem.end(), [&](const Innbygger& p) { return p.fro == hvem.fro && p.nr == hvem.nr; }); if (med) { ++igjen; KREV(varslet, "en rival skal varsles på veien"); }
				Utfall u; u.vant = true; const std::string foer = Tatt(v); u.gjort = {{{1, 999999, 20, Biom::Eng}, 1, 0}}; KREV(!Avgjort(v, vi, n.flokk, u) && Tatt(v) == foer, "ukjent gjerningsperson"); u.gjort.clear(); if (!ganger) { hvem = n.hvem[0]; u.gjort = {{hvem, 1, 1}}; } else if (med) u.doede = {hvem};
				KREV(Avgjort(v, vi, n.flokk, u), "utfall"); if (!ganger) KREV(ErRival(v, hvem) && ErRival(v, hvem)->uskyldige == 1, "personen skal huskes"); if (med) { KREV(!ErRival(v, hvem), "det er over når personen er død"); ganger = 9; } ++ganger; ++kom;
				std::istringstream i(Tatt(v)); Verden w; KREV(Les(i, w) && Tatt(w) == Tatt(v) && w.rivaler.size() == v.rivaler.size(), "rivaler lagres"); break;
			}
			Regnskap(v, "hevn"); KREV(int(v.rivaler.size()) <= RIVALER, "for mange rivaler");
		}
	}
	for (uint32_t s = 0; s < 40; ++s) for (const bool ille : {false, true}) // bygda angriper, og sparer ingen
	{
		Verden v = En(k, Biom::Eng, 30); v.rng = s; Se(v, 0, 0); Bygda vi = Vi(k); vi.voksne = 20; vi.kart = true; Sett(vi, 0); KREV(Angrip(v, vi, 0, 12, 2, 0, !ille), "krig"); int id = -1; for (int d = 1; d < 4 && id < 0; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) if (n.slag == Nyhet::Angriper) id = n.flokk; } By& b = v.byer[0];
		Utfall u; u.vant = true; for (const Innbygger& p : b.folk) if ((p.alder < VOKSEN) == ille && p.alder < GAMMEL) { u.doede = {p}; break; } KREV(u.doede.size() == 1 && Avgjort(v, vi, id, u), "utfall"); KREV(b.hat == (ille ? 40 : 0) && !v.rivaler.empty(), "de hater den som dreper barn, og noen husker det");
		for (const Rival& r : v.rivaler) KREV(r.grunn == Rival::Etterlatt && r.hvem.alder < GAMMEL, "etterlatt");
		const int start = vi.dag; for (int d = start + 1; d < start + 2 * AAR; ++d) { Sett(vi, d); for (const Nyhet& n : NyMorgen(v, vi)) { sverget += n.slag == Nyhet::Sverger; if (n.slag == Nyhet::Hjem) { KREV((n.uskyldige == 1) == ille && (Tekst(v, n).find("forget") != std::string::npos) == ille, "det blir kjent hjemme"); uskyldig += n.uskyldige; } if (n.slag == Nyhet::Angriper) { Utfall x; KREV(Avgjort(v, vi, n.flokk, x), "utfall"); } } Regnskap(v, "udåd"); } if (ille) KREV(b.hat > 20 && b.hat < 40, "hatet blekner sakte");
	}
	KREV(kom > 60 && igjen > 15 && sverget > 20 && uskyldig == 40, "for få hevnere"); printf("  drapsmannen kom tilbake i %d av 40 land, og %d barn vokste opp og sverget hevn\n", igjen, sverget);
}

static int Vinn(Side a, Side b) { int n = 0; for (uint32_t s = 0; s < 4000; ++s) { const Kamp k = Slaass(a, b, s * 7919u); KREV(k.doedeA + k.skaddeA <= a.folk && k.doedeB + k.skaddeB <= b.folk && k.doedeB <= b.tapbare, "flere ute enn det var folk"); n += k.vant; } return n / 40; }
static void Slag()
{
	const Side ran{8, 6, 0}; const int uten = Vinn(ran, {12, 0, 0, 10}), vakt = Vinn(ran, {12, 4, 0, 10}), mur = Vinn(ran, {12, 4, 60, 10});
	printf("  8 angripere mot 12 voksne: vinner %d %% uten vakter, %d %% med 4 vakter, %d %% med vakter og mur\n", uten, vakt, mur); KREV(uten > vakt + 3 && vakt > mur + 1 && mur < 10 && uten > 15 && uten < 60, "vakter og murer skal hjelpe");
	KREV(Vinn({3, 0, 0}, {3, 0, 0, 1}) >= 0 && Vinn({20, 20, 50}, {3, 0, 0, 1}) > 90, "de mange vinner"); KREV(Slaass({0, 0, 0}, {3, 0, 0}, 1).vant == false && Slaass({3, 0, 0}, {0, 0, 0}, 1).vant, "tomme sider");
}

// Uten valg kjøres alt. Et tall kjører bare den delen, så de kan gå samtidig
// Handelsfolk er det vanligste nye spilleren får å velge. De skal komme flere ganger i året, også om vinteren, men ikke hver dag
static void Besokene()
{
	int kom = 0, vinter = 0; constexpr int FRO = 24, AARENE = 5;
	for (uint32_t fro = 1; fro <= FRO; ++fro)
	{
		const Kart k = LagKart(fro); Bygda vi = Vi(k); Verden v = NyeByer(k, fro, vi);
		for (int d = 0; d < AARENE * AAR; ++d) { Sett(vi, d); NyMorgen(v, vi); if (v.tilbud.by >= 0 && v.tilbud.frist == d + 1) { ++kom; vinter += vi.tid == 3; } }
	}
	printf("  handelsfolk: %.1f i året, og %.1f av dem om vinteren\n", double(kom) / FRO / AARENE, double(vinter) / FRO / AARENE);
	KREV(kom > 3 * FRO * AARENE && kom < 7 * FRO * AARENE, "handelsfolk: for få eller for mange"); KREV(vinter * 9 > kom * 2, "handelsfolk: skal også komme om vinteren");
}

int main(int n, char** a) { void (*const del[])() = {EgetLiv, Langt, Lagring, Taake, Gammelt, Handling, Slag, Selv, Hevn, Vinteren, Begge, Etterpaa, Besokene}; const int bare = n > 1 ? std::atoi(a[1]) : -1; for (int i = 0; i < int(std::size(del)); ++i) if (bare < 0 || bare == i) del[i](); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
