// Prøver at en lagret bygd beholder dag, klokkeslett, årstid og år når dagen eller årstiden har fått en annen lengde.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
#include <sstream>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

// En ekte lagring fra koden slik den var før den lange dagen: natten til dag 12, som er den siste vinternatten
static const char* FEM = "GARD5 12 8 21400 7 317135366 0 -2 0 34 30 0 0 0 0 17 17 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1 1 1 1 1 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 3 1 4 1 1 3 2 4 0 0 0 0 0 0 0 7 0 2 8 6 3 1 1 0 0 0 0 0 0 0 0 7 14 6 5 8 5 1 1 0 0 0 0 0 0 0 0 7 0 2 Ned 3 6 4 6 4 0 4 1 5 4 0 -1 0 -1 0 5 21208 0 5 0 2 54 -1 0 0 0 0 0 -1 100 102 100 100 150 100 100 5778 0 0 ned 0 0 0 35 4 -1 -1 0 0 0 Rosa 4 6 2 6 2 0 4 4 6 5 0 -1 0 -1 0 5 21207 0 5 0 2 30 -1 0 0 0 0 0 -1 100 100 100 100 139 100 100 11828 0 0 rosa 1 0 0 35 3 -1 -1 0 0 0 SLUTT";

// Og fra dagen før, midt i måltidet på dag 3, med et avbrutt fiskekast
static const char* SEKS = "GARD6 12 8 4117 7 2875564381 0 -2 0 30 0 0 0 28 0 63 8 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1 1 1 1 1 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 4 1 4 1 1 3 2 30 0 28 55 0 0 0 0 7 0 2 8 6 3 1 1 0 0 0 0 0 0 0 0 7 0 5 0 9 2 1 1 0 0 0 0 0 0 0 0 7 0 6 5 8 5 1 1 0 0 0 0 1150 0 1 1 7 0 2 Ned 3 5 6 5 5 4 4 3 5 4 0 -1 0 -1 3498 5 4122 0 4 0 1 27 3 1 2500 0 0 0 -1 100 100 100 174 150 100 100 0 0 0 ned 0 0 0 26 -1 -1 -1 12414 3 27 40 53 0 0 Rosa 4 4 3 5 4 4 7 4 6 5 0 -1 0 -1 3498 5 4119 6 0 0 -1 -1 -1 0 0 0 1 48 -1 100 100 100 100 110 100 100 0 0 0 rosa 1 0 0 26 -1 -1 -1 0 2 79 66 0 0 SLUTT";

// Lagringen slik den så ut med en annen lengde på dagen, dagslyset og årstiden. Versjon 6 og eldre hadde ikke med lengdene
static std::string Lagret(const Bygd& g, int versjon, int dogn, int natt, int aarsdager, int tikk, int nullDag, int sistKom)
{
	std::istringstream i(g.Lagre()); std::string m, ledd, rest; int B, H, d, n, a, t, id, nd, sk; uint32_t rng; i >> m >> B >> H >> d >> n >> a >> t >> id >> rng >> nd >> sk; std::getline(i, rest);
	if (versjon < 17) { std::ostringstream p; p << g.gruver.size(); smie::Skriv(p, g.verksted); ulv::Skriv(p, g.ulver); p << ' ' << g.fare << ' '; const size_t slutt = rest.rfind("BREDD"), n = p.str().size(); KREV(!rest.compare(slutt - n, n, p.str()), "fant ikke gruvene, smien og ulvene i lagringen"); rest.erase(slutt - n, n); } // før de var med
	if (versjon < 13) if (const size_t liv = rest.rfind("LIV "); liv != std::string::npos) rest.erase(liv, rest.rfind("BREDD") - liv); // før liv og død var med
	const int varer = versjon >= 8 ? int(BAER) + 1 : int(BAER); const auto uten = [&](const std::string& s) { std::istringstream r(s); std::string hus, mer; r >> hus; std::getline(r, mer); return (versjon >= 15 ? ' ' + hus : "") + mer; }; // uten husene, for bygder uten hus og folk
	if (versjon >= 9) // de samme linjene, men uten varene som kom senere
	{
		std::istringstream r(rest); std::ostringstream u; std::string s; for (int k = 0; k < 5 + 2 * VARER && r >> s; ++k) if (k != 4 ? k < 5 + 2 * varer : versjon >= 11) u << ' ' << s;
		for (int k = 0, like = 0; k < B * H && r >> like >> s; k += like) u << ' ' << like << ' ' << s;
		int k = 0; r >> k; u << ' ' << k; while (k--) for (int j = 0; j < 12 + VARER && r >> s; ++j) if (j < 6 + varer || j >= 6 + VARER) u << ' ' << s;
		std::getline(r, s); rest = u.str() + uten(s);
	}
	else // da var alt land kjent og skrevet rute for rute, og før versjon 8 fantes ikke bær. Bare for bygder uten folk
	{
		std::istringstream r(rest); std::ostringstream u; const auto tall = [&](int hvor_mange, bool med = true) { for (std::string s; hvor_mange-- && r >> s;) if (med) u << ' ' << s; }; 
		tall(1); tall(4, false); tall(2 * varer); tall(2 * (VARER - varer), false); std::string vann, land; for (int n = 0, like = 0, v = 0; n < B * H && r >> like >> v; n += like) for (int q = 0; q < like; ++q) { vann += v & 16 ? " 1" : " 0"; land += ' ' + std::to_string(v % 16 + (v & 32 ? BIOMER : 0)); }
		u << vann << land; int k = 0; r >> k; u << ' ' << k; while (k--) { tall(6 + varer); tall(VARER - varer, false); tall(6); } std::string s; std::getline(r, s); rest = u.str() + uten(s);
	}
	std::ostringstream o; o << "GARD" << versjon << ' ' << B << ' ' << H << ' '; if (versjon >= 7) o << dogn << ' ' << natt << ' ' << aarsdager << ' ';
	o << tikk << ' ' << id << ' ' << rng << ' ' << nullDag << ' ' << sistKom << rest; return o.str();
}

int main()
{
	Bygd tom; tom.Start(12, 8);
	// klokka, for alle dager i to år og hele døgnet
	struct { int versjon, dogn, natt, aarsdager; } const M[] = {{5, 1800, 1400, 3}, {6, 1800, 1400, 3}, {7, 1800, 1400, 3}, {7, DOGN, NATT, tall::AARSDAGER}, {7, 9000, 7000, 3}, {7, 1800, 1400, 6}, {7, DOGN, NATT, 5}, {7, 700, 100, 1}, {8, DOGN, NATT, tall::AARSDAGER}, {8, 1800, 1400, 3}, {9, DOGN, NATT, tall::AARSDAGER}, {9, 1800, 1400, 3}, {10, DOGN, NATT, tall::AARSDAGER}, {11, DOGN, NATT, tall::AARSDAGER}, {12, DOGN, NATT, tall::AARSDAGER}, {15, DOGN, NATT, tall::AARSDAGER}, {15, 1800, 1400, 3}, {10, 1800, 1400, 3}};
	for (auto& q : M) for (int nullDag : {0, 7}) for (int dag = nullDag; dag < nullDag + 8 * q.aarsdager; ++dag) for (int t = 0; t < q.dogn; t += q.dogn / 50 + 1)
	{
		const std::string hvor = "klokka, døgn " + std::to_string(q.dogn) + ", årstid " + std::to_string(q.aarsdager) + ", dag " + std::to_string(dag) + ", tikk " + std::to_string(t); const int gaatt = dag - nullDag, siden = 3;
		Bygd g; KREV(g.Last(Lagret(tom, q.versjon, q.dogn, q.natt, q.aarsdager, dag * q.dogn + t, nullDag, dag + 1 - siden)), hvor + ": kunne ikke lastes");
		KREV(g.Natt() == (t >= q.natt), hvor + ": natt ble dag, eller omvendt");
		KREV(int(g.Tid()) == gaatt / q.aarsdager % 4 && g.Aar() == gaatt / (4 * q.aarsdager) + 1, hvor + ": feil årstid eller år");
		if (q.aarsdager == tall::AARSDAGER) KREV(g.Dag() == dag + 1, hvor + ": feil dag");
		const double foer = t < q.natt ? double(t) / q.natt : double(t - q.natt) / (q.dogn - q.natt), T = g.tikk % DOGN, naa = g.Natt() ? (T - NATT) / (DOGN - NATT) : T / NATT;
		KREV(naa <= foer + 1e-9 && naa > foer - 1.0 / std::min(NATT, DOGN - NATT) - 1e-9, hvor + ": feil tid på dagen");
		if (q.dogn == DOGN && q.natt == NATT && q.aarsdager == tall::AARSDAGER) KREV(g.tikk == dag * DOGN + t, hvor + ": klokka ble flyttet uten grunn");
		Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre() && k.Tid() == g.Tid(), hvor + ": endres når den lagres på nytt");
	}
	// en ekte bygd fra versjon 5
	{
		Bygd g; KREV(g.Last(FEM), "GARD5 skal kunne lastes"); if (feil) return 1;
		KREV(g.Dag() == 12 && g.Natt() && g.Tid() == Aarstid::Vinter && g.tikk % DOGN == NATT + 200 * (DOGN - NATT) / 400 && g.folk.size() == 2 && g.biom[5] == 1 && g.Antall(VED) == 4, "GARD5: bygda ble endret");
		KREV(g.folk[0].sultet == 5778 * (tall::SULT_DRAR / 1800) && g.folk[0].neste - g.tikk == 21208 - 21400, "GARD5: tellerne ble ikke regnet om");
		for (int i = 0; i < 2 * DOGN; ++i) g.Tikk();
		KREV(g.Tid() == Aarstid::Vaar && g.Aar() == 2 && g.graver.empty() && int(g.folk.size()) == 2 + livslop::NyeOmVaaren(2), "GARD5: de to skal leve videre, og en så liten bygd får nye om våren"); for (int v = 0; v < VARER; ++v) KREV(g.Antall(Vare(v)) == g.laget[v] - g.brukt[v], "GARD5: varer er borte");
	}
	{
		Bygd g; KREV(g.Last(SEKS), "GARD6 skal kunne lastes"); if (feil) return 1;
		KREV(g.Dag() == 3 && !g.Natt() && g.tikk % DOGN == (4117 - 3600) * NATT / 1400 && g.folk[0].kast == 12414 && g.folk[0].sult == 2 * 3498 && g.folk[0].neste - g.tikk == 4122 - 4117 && g.Antall(KAAL) == 63 - 8, "GARD6: bygda ble endret");
		for (int i = 0; i < DOGN; ++i) g.Tikk(); KREV(g.folk.size() == 2 && !g.folk[0].sultet && g.laget[FISK] > 8, "GARD6: bygda lever ikke videre");
	}
	// en plante som var moden, er det fortsatt, og en stubbe er kommet like langt
	{
		Bygd g = tom; const int a = g.NyTing(Slag::Aaker, 2, 2, 1, 1), b = g.NyTing(Slag::Aaker, 4, 2, 1, 1), s = g.NyTing(Slag::Spire, 6, 2, 1, 1); g.ting[a].saadd = g.ting[b].saadd = 1; g.ting[a].mengde = 2400; g.ting[b].mengde = 1200; g.ting[s].mengde = 900;
		Bygd k; KREV(k.Last(Lagret(g, 5, 1800, 1400, 3, 1000, 0, 0)), "planter: kunne ikke lastes"); KREV(k.ting[a].mengde == Bygd::Moden() && k.ting[b].mengde == Bygd::Moden() / 2 && k.ting[s].mengde == DOGN / 2, "planter: har ikke kommet like langt");
	}
	struct { int d, n, a; } const GALT[] = {{0, 0, 3}, {1800, 1800, 3}, {1800, 0, 3}, {1800, 1400, 0}, {-5, -9, 3}, {1800, 1400, 2000}};
	for (auto& q : GALT) { Bygd g; KREV(!g.Last(Lagret(tom, 7, q.d, q.n, q.a, 100, 0, 0)), "ødelagte lengder skal avvises"); }
	{ Bygd g; KREV(!g.Last(Lagret(tom, 7, 2, 1, 1, 2000000000, 0, 0)) && !g.Last(Lagret(tom, 7, 1800, 1400, 3, 100, 5, 0)), "umulig dag skal avvises"); }
	printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
