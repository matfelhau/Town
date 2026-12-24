// Prøver kartet på mange tall: store biomer, alt kan nås til fots, elver har vadesteder, og starten har det bygda trenger.
// Landet utenfor lages felt for felt, og prøves på mange hundre felt om gangen.
// Med «--bilde fil.ppm 7» tegnes kart nummer 7 som bilde i stedet, og med «--land fil.ppm 7 5» landet fem felt ut til hver side.
#include "../Source/Gardsspill/Kjerne/Kart.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Feil(const std::string& s) { if (feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }
#define KREV(b, s) do { ++sjekker; if (!(b)) Feil(s); } while (0)

// Hvor langt det er å gå fra en rute, i rette skritt. -1 der man ikke kommer. Deler ingen kode med kartet.
static std::vector<int> Gang(const Kart& k, int fra, const std::function<bool(int)>& fri)
{
	std::vector<int> d(size_t(k.B) * k.H, -1), ko{fra}; d[fra] = 0;
	for (size_t i = 0; i < ko.size(); ++i)
	{
		const int r = ko[i], x = r % k.B, y = r / k.B; const int n[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}};
		for (auto& p : n) if (p[0] >= 0 && p[1] >= 0 && p[0] < k.B && p[1] < k.H) { const int m = p[1] * k.B + p[0]; if (d[m] < 0 && fri(m)) { d[m] = d[r] + 1; ko.push_back(m); } }
	}
	return d;
}
static bool Likt(const std::vector<Kart::Punkt>& a, const std::vector<Kart::Punkt>& b) { return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](auto& p, auto& q) { return p.x == q.x && p.y == q.y; }); }
static bool Likt(const Kart& a, const Kart& b) { return a.B == b.B && a.H == b.H && a.sx == b.sx && a.sy == b.sy && a.biom == b.biom && a.vann == b.vann && a.vad == b.vad && a.sti == b.sti && Likt(a.traer, b.traer) && Likt(a.berg, b.berg); }

// Berg inntil vann, og hvor stor del av bergene som ligger i en knaus, altså har minst to andre berg inntil seg
struct Knauser { int vaate = 0, alle = 0, samlet = 0; };
template <class V> static Knauser Steinene(const std::vector<char>& stein, const V& vann, const V& vad, int b, const auto& unntatt)
{
	const int h = int(stein.size()) / b; Knauser k;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (stein[size_t(y) * b + x] && !unntatt(x, y))
	{
		int ved = -1; bool vaat = false; for (int v = std::max(0, y - 1); v <= std::min(h - 1, y + 1); ++v) for (int u = std::max(0, x - 1); u <= std::min(b - 1, x + 1); ++u) { ved += stein[size_t(v) * b + u]; vaat |= vann[size_t(v) * b + u] || vad[size_t(v) * b + u]; }
		++k.alle; k.vaate += vaat; k.samlet += ved >= 2;
	}
	return k;
}
// Hvor mange som står for tett: trær oppå, like ved eller foran et berg. Regnet uten hjelp av reglene
// trær som står inntil vann eller et vadested, også på skrå. Kjempetrærne og trærne i regnskogen skal ha to ruter fri til siden, og i regnskogen fem mot nord, så kronen ikke skjuler elva
template <class V> static int Vaate(const std::vector<char>& tre, const std::vector<uint8_t>& biom, const V& vann, const V& vad, int b)
{
	const int h = int(tre.size()) / b; int n = 0;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (tre[size_t(y) * b + x])
	{
		const Biom her = Biom(biom[size_t(y) * b + x]); const int l = her == Biom::Kjempe || her == Biom::Regnskog ? 2 : 1, opp = her == Biom::Regnskog ? 5 : 1; bool vaat = false; for (int v = std::max(0, y - opp); v <= std::min(h - 1, y + 1); ++v) for (int u = std::max(0, x - l); u <= std::min(b - 1, x + l); ++u) vaat |= vann[size_t(v) * b + u] || vad[size_t(v) * b + u]; n += vaat;
	}
	return n;
}
static int Tett(const std::vector<char>& tre, const std::vector<char>& stein, int b)
{
	const int h = int(tre.size()) / b; int n = 0;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (stein[size_t(y) * b + x])
	{
		for (int v = std::max(0, y - 1); v <= std::min(h - 1, y + 2); ++v) for (int u = std::max(0, x - 1); u <= std::min(b - 1, x + 1); ++u) n += tre[size_t(v) * b + u];
	}
	return n;
}

static void Prov(uint32_t fro, int b, int h)
{
	const Kart k = LagKart(fro, b, h); const std::string hvor = "kart " + std::to_string(fro) + " (" + std::to_string(b) + " x " + std::to_string(h) + ")"; const int N = b * h, start = k.sy * b + k.sx;
	const size_t n0 = size_t(N); const bool stor = k.B == b && k.H == h && k.biom.size() == n0 && k.vann.size() == n0 && k.vad.size() == n0 && k.sti.size() == n0;
	KREV(stor, hvor + ": feil størrelse"); if (!stor) return;
	KREV(Likt(k, LagKart(fro, b, h)), hvor + ": samme tall ga et annet kart");

	// én ting per rute, og aldri i vann
	std::vector<char> tre(N, 0), stein(N, 0); bool rent = true;
	for (auto [liste, ut] : {std::pair{&k.traer, &tre}, std::pair{&k.berg, &stein}}) for (auto& p : *liste)
	{
		if (p.x < 0 || p.y < 0 || p.x >= b || p.y >= h) { Feil(hvor + ": noe står utenfor kartet"); return; }
		const int r = p.y * b + p.x; rent &= !tre[r] && !stein[r] && !k.vann[r] && !k.vad[r] && !k.sti[r]; (*ut)[r] = 1;
	}
	{ const int n = Vaate(tre, k.biom, k.vann, k.vad, b); KREV(n == 0, hvor + ": " + std::to_string(n) + " trær står i vannkanten"); }
	{ const Knauser s = Steinene(stein, k.vann, k.vad, b, [&](int x, int y) { return k.Lysning(x, y); }); KREV(s.vaate == 0, hvor + ": " + std::to_string(s.vaate) + " berg i vannkanten"); KREV(s.samlet * 100 >= s.alle * 70, hvor + ": bare " + std::to_string(s.samlet) + " av " + std::to_string(s.alle) + " berg ligger i en knaus"); }
	{ const int n = Tett(tre, stein, b); KREV(n == 0, hvor + ": " + std::to_string(n) + " trær og berg står for tett"); }
	KREV(rent, hvor + ": trær eller berg står i vann, på en sti eller oppå hverandre");
	int vann = 0, vad = 0, land = 0; bool gyldig = true;
	for (int r = 0; r < N; ++r) { gyldig &= k.biom[r] < BIOMER && !(k.vann[r] && (k.vad[r] || k.sti[r])); vann += k.vann[r]; vad += k.vad[r]; land += !k.vann[r] && !stein[r]; }
	KREV(gyldig, hvor + ": ugyldig rute"); KREV(vann > N / 25 && vann < N / 4, hvor + ": " + std::to_string(vann * 100 / N) + " % vann"); KREV(vad >= 8, hvor + ": mangler vadesteder");

	// biomene er store og henger sammen
	std::vector<char> sett(N, 0); int storst[BIOMER] = {}, minst = N;
	for (int r = 0; r < N; ++r)
	{
		if (sett[r]) continue;
		std::vector<int> flekk{r}; sett[r] = 1;
		for (size_t i = 0; i < flekk.size(); ++i)
		{
			const int x = flekk[i] % b, y = flekk[i] / b; const int n[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}};
			for (auto& p : n) if (p[0] >= 0 && p[1] >= 0 && p[0] < b && p[1] < h) { const int m = p[1] * b + p[0]; if (!sett[m] && k.biom[m] == k.biom[r]) { sett[m] = 1; flekk.push_back(m); } }
		}
		storst[k.biom[r]] = std::max(storst[k.biom[r]], int(flekk.size())); minst = std::min(minst, int(flekk.size()));
	}
	for (int i = 0; i < BIOMER; ++i) KREV(storst[i] >= N / 40, hvor + ": biom " + std::to_string(i) + " er bare " + std::to_string(storst[i]) + " ruter");
	KREV(minst >= 40, hvor + ": en flekk er bare " + std::to_string(minst) + " ruter");

	// hvert biom har det som er typisk for det
	int ruter[BIOMER] = {}, t[BIOMER] = {}, s[BIOMER] = {}, v[BIOMER] = {}, toert[BIOMER] = {};
	for (int r = 0; r < N; ++r) { const int i = k.biom[r]; ++ruter[i]; t[i] += tre[r]; s[i] += stein[r]; v[i] += k.vann[r]; bool vaat = false; for (int y = std::max(0, r / b - 1); y <= std::min(h - 1, r / b + 1); ++y) for (int x = std::max(0, r % b - 1); x <= std::min(b - 1, r % b + 1); ++x) vaat |= k.vann[y * b + x] || k.vad[y * b + x]; toert[i] += !vaat; } // toert: der et tre kan stå
	auto del = [&](const int* n, Biom i) { return n[int(i)] * 100 / std::max(1, ruter[int(i)]); };
	KREV(t[int(Biom::Skog)] * 100 / std::max(1, toert[int(Biom::Skog)]) >= 30 && del(t, Biom::Skog) > 2 * del(t, Biom::Eng), hvor + ": for lite skog i skogen");
	KREV(del(s, Biom::Fjell) >= 3, hvor + ": for lite stein i fjellet"); KREV(del(t, Biom::Eng) + del(s, Biom::Eng) <= 25, hvor + ": enga er ikke åpen"); KREV(del(v, Biom::Myr) >= 12, hvor + ": for lite vann i myra");

	// starten: tom lysning i skogen, med ved, stein og fiske i nærheten
	bool lysning = true, skog = true; int tomme = 0;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (k.Lysning(x, y)) { const int r = y * b + x, dx = x - k.sx, dy = y - k.sy; ++tomme; const bool fast = (dy == -3 && (dx == 6 || dx == 8)) || (dy == -5 && dx == 7); lysning &= !k.vann[r] && !k.vad[r] && !tre[r] && bool(stein[r]) == fast; skog &= k.Paa(x, y) == Biom::Skog; }
	KREV(lysning && tomme > 200, hvor + ": lysningen er ikke tom"); KREV(skog, hvor + ": starten er ikke i skogen");
	const auto fritt = Gang(k, start, [&](int m) { return !k.vann[m] && !stein[m] && !tre[m]; }); // uten å hogge noe
	auto ved = [&](int r, const std::vector<int>& d) { int best = -1; const int x = r % b, y = r / b; const int n[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}}; for (auto& p : n) if (p[0] >= 0 && p[1] >= 0 && p[0] < b && p[1] < h) { const int e = d[p[1] * b + p[0]]; if (e >= 0 && (best < 0 || e < best)) best = e; } return best; };
	int naerTre = 0, naerStein = 0, naerVann = 0;
	for (int r = 0; r < N; ++r) if (tre[r] || stein[r] || k.vann[r]) { const int d = ved(r, fritt); if (d < 0) continue; if (tre[r] && d <= 25) ++naerTre; if (stein[r] && d <= 15) ++naerStein; if (k.vann[r] && d <= 35) ++naerVann; }
	KREV(naerTre >= 30, hvor + ": bare " + std::to_string(naerTre) + " trær nær start"); KREV(naerStein >= 3, hvor + ": bare " + std::to_string(naerStein) + " berg nær start"); KREV(naerVann >= 4, hvor + ": bare " + std::to_string(naerVann) + " fiskeplasser nær start");

	// alle biomer nås uten å hogge ett tre, og alt land nås hvis man hogger
	int apent[BIOMER] = {}; for (int r = 0; r < N; ++r) if (fritt[r] >= 0) ++apent[k.biom[r]];
	for (int i = 0; i < BIOMER; ++i) KREV(apent[i] >= 40, hvor + ": biom " + std::to_string(i) + " kan ikke nås uten å hogge");
	const auto hogst = Gang(k, start, [&](int m) { return !k.vann[m] && !stein[m]; }); int borte = 0; for (int r = 0; r < N; ++r) borte += !k.vann[r] && !stein[r] && hogst[r] < 0;
	KREV(borte == 0, hvor + ": " + std::to_string(borte) + " ruter kan ikke nås");
	KREV(land > N / 2, hvor + ": for lite land");
}

// Alle felt fra -R til R satt sammen til ett kart
struct Land
{
	int R, B, H; Kart start; std::vector<uint8_t> biom, vann, vad, sti; std::vector<char> tre, stein;
	Land(uint32_t fro, int ut) : R(ut), B((2 * ut + 1) * FELTB), H((2 * ut + 1) * FELTH), start(LagKart(fro))
	{
		const size_t N = size_t(B) * H; for (auto* v : {&biom, &vann, &vad, &sti}) v->assign(N, 0);
		tre.assign(N, 0); stein = tre;
		for (int fy = -R; fy <= R; ++fy) for (int fx = -R; fx <= R; ++fx)
		{
			const Felt f = LagFelt(start, fx, fy); const auto rute = [&](int x, int y) { return size_t((fy + R) * FELTH + y) * B + (fx + R) * FELTB + x; };
			for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) { const size_t r = rute(x, y), i = size_t(y) * FELTB + x; biom[r] = f.biom[i]; vann[r] = f.vann[i]; vad[r] = f.vad[i]; sti[r] = f.sti[i]; }
			for (auto& p : f.traer) tre[rute(p.x, p.y)] += 1;
			for (auto& p : f.berg) stein[rute(p.x, p.y)] += 1;
		}
	}
	std::vector<char> Flom(bool hogge) const
	{
		std::vector<char> s(size_t(B) * H, 0); std::vector<int> ko{((R - 1) * FELTH + start.sy) * B + (R - 1) * FELTB + start.sx}; s[ko[0]] = 1;
		for (size_t i = 0; i < ko.size(); ++i)
		{
			const int x = ko[i] % B, y = ko[i] / B; const int n[4][2] = {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}};
			for (auto& p : n) if (p[0] >= 0 && p[1] >= 0 && p[0] < B && p[1] < H) { const int m = p[1] * B + p[0]; if (!s[m] && !vann[m] && !stein[m] && (hogge || !tre[m])) { s[m] = 1; ko.push_back(m); } }
		}
		return s;
	}
};

static bool Likt(const Felt& a, const Felt& b) { return a.fx == b.fx && a.fy == b.fy && a.biom == b.biom && a.vann == b.vann && a.vad == b.vad && a.sti == b.sti && Likt(a.traer, b.traer) && Likt(a.berg, b.berg); }

static std::atomic<int> sett[ALLE_BIOMER]; static std::atomic<int> verdener{0};
static std::atomic<int> oyer{0}, gangbare{0};
static void ProvLand(uint32_t fro)
{
	constexpr int R = 8; const Land l(fro, R); const std::string hvor = "land " + std::to_string(fro); const int N = l.B * l.H; ++verdener;
	// rekkefølgen betyr ingenting: et felt laget for seg selv er det samme som midt i en rekke andre
	for (int i = 0; i < 12; ++i) { const int fx = int((fro * 7 + i * 5) % 41) - 20, fy = int((fro * 3 + i * 11) % 41) - 20; const Felt a = LagFelt(fro, fx, fy); LagFelt(l.start, fy, -fx); KREV(Likt(a, LagFelt(l.start, fx, fy)), hvor + ": felt " + std::to_string(fx) + ", " + std::to_string(fy) + " ble ulikt"); }
	{ int ulikt = 0; for (int y = 0; y < KARTH; ++y) for (int x = 0; x < KARTB; ++x) { const size_t a = size_t(y) * KARTB + x, b = size_t((R - 1) * FELTH + y) * l.B + (R - 1) * FELTB + x; ulikt += l.start.biom[a] != l.biom[b] || l.start.vann[a] != l.vann[b] || l.start.vad[a] != l.vad[b] || l.start.sti[a] != l.sti[b]; } KREV(ulikt == 0, hvor + ": startområdet er ikke som i LagKart"); }
	int rot = 0; for (int r = 0; r < N; ++r) rot += l.biom[r] >= ALLE_BIOMER || l.tre[r] + l.stein[r] > 1 || ((l.vann[r] || l.vad[r] || l.sti[r]) && (l.tre[r] || l.stein[r])) || (l.vann[r] && (l.vad[r] || l.sti[r]));
	KREV(rot == 0, hvor + ": " + std::to_string(rot) + " ruter har to ting på seg");
	{ const int n = Vaate(l.tre, l.biom, l.vann, l.vad, l.B); KREV(n == 0, hvor + ": " + std::to_string(n) + " trær står i vannkanten"); }
	{ const Knauser s = Steinene(l.stein, l.vann, l.vad, l.B, [](int, int) { return false; }); KREV(s.vaate == 0, hvor + ": " + std::to_string(s.vaate) + " berg i vannkanten"); KREV(s.samlet * 100 >= s.alle * 80, hvor + ": bare " + std::to_string(s.samlet) + " av " + std::to_string(s.alle) + " berg ligger i en knaus"); }
	{ const int n = Tett(l.tre, l.stein, l.B); KREV(n == 0, hvor + ": " + std::to_string(n) + " trær og berg står for tett"); }

	// kantene mellom feltene skal ikke synes: naboruter er like ofte ulike der som ellers, og aldri langs en mye lengre rett strek enn den lengste inne i et felt
	for (int staa = 0; staa < 2; ++staa) for (const auto* v : {&l.biom, &l.vann})
	{
		long long kant = 0, kanter = 0, inne = 0, inner = 0; int lengst = 0, vanlig = 0;
		for (int a = 1; a < (staa ? l.B : l.H); ++a)
		{
			const bool paa = a % (staa ? FELTB : FELTH) == 0; int strek = 0;
			for (int b = 0; b < (staa ? l.H : l.B); ++b)
			{
				const int r = staa ? b * l.B + a : a * l.B + b; const bool ulik = (*v)[r] != (*v)[r - (staa ? 1 : l.B)]; strek = ulik ? strek + 1 : 0;
				if (paa) { kant += ulik; ++kanter; lengst = std::max(lengst, strek); } else { inne += ulik; ++inner; vanlig = std::max(vanlig, strek); }
			}
		}
		KREV(kant * inner < inne * kanter * 2, hvor + ": kantene synes, " + std::to_string(kant * 10000 / kanter) + " mot " + std::to_string(inne * 10000 / inner)); KREV(lengst * 2 <= vanlig * 3, hvor + ": en rett skjøt på " + std::to_string(lengst) + " ruter");
	}

	// hvert felt nås fra start uten å hogge, og nesten alt land hvis man hogger. Øyer i havet er unntatt, og små lommer inne i berget må man
	// hakke seg inn til. Den ytterste raden er ikke med, for veien dit kan gå utenfor det som er laget her
	const auto fritt = l.Flom(false), hogst = l.Flom(true); int stengt = 0, borte = 0, land = 0;
	for (int fy = 1; fy < 2 * R; ++fy) for (int fx = 1; fx < 2 * R; ++fx)
	{
		int her = 0, naadd = 0; for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) { const size_t r = size_t(fy * FELTH + y) * l.B + fx * FELTB + x; if (l.vann[r] || l.stein[r]) continue; ++her; naadd += fritt[r]; if (l.biom[r] != uint8_t(Biom::Kyst)) { ++land; borte += !hogst[r]; } }
		stengt += her > FELTB * FELTH / 5 && !naadd;
	}
	KREV(stengt <= 2 /* en stor øy langt til havs hender */, hvor + ": " + std::to_string(stengt) + " felt kan ikke nås"); KREV(borte * 1000LL < land * 3LL, hvor + ": " + std::to_string(borte) + " av " + std::to_string(land) + " ruter kan ikke nås");

	// øyene ligger i havet, er tørre på midten, og nesten ingen av dem kan nås til fots
	for (int fy = 1 - R; fy < R; ++fy) for (int fx = 1 - R; fx < R; ++fx) for (const Oy& o : LagOyer(l.start, fx, fy))
	{
		const size_t r = size_t(o.y + (R - 1) * FELTH) * l.B + o.x + (R - 1) * FELTB; KREV(!l.vann[r] && l.biom[r] == uint8_t(Biom::Kyst) && o.r >= 4 && o.r < 16, hvor + ": en øy ligger under vann"); ++oyer; gangbare += hogst[r];
	}

	// de nye biomene kommer etter hvert som man går utover, og de første fire finnes innen åtte felt i nesten alle verdener
	int antall[ALLE_BIOMER] = {}, naer = 0, lund = 0; for (int r = 0; r < N; ++r) { ++antall[l.biom[r]]; const int x = r % l.B / FELTB - R, y = r / l.B / FELTH - R; naer += std::max(std::abs(x), std::abs(y)) <= 1 && l.biom[r] >= BIOMER; lund += std::max(std::abs(x), std::abs(y)) <= 3 && l.biom[r] == uint8_t(Biom::Blomst); }
	KREV(naer == 0, hvor + ": nye biomer i startområdet"); KREV(lund > 600, hvor + ": blomsterlunden like utenfor start har bare " + std::to_string(lund) + " ruter"); for (int i = 0; i < int(Biom::Kloft); ++i) if (antall[i] > 800) ++sett[i];

	// de tre siste ligger lengst ute, men innenfor 20 felt fra start. Hvert tredje felt er nok til å se det
	int langt[ALLE_BIOMER] = {}, forst[ALLE_BIOMER]; std::fill(forst, forst + ALLE_BIOMER, 99);
	for (int fy = -20; fy <= 20; fy += 3) for (int fx = -20; fx <= 20; fx += 3) for (const uint8_t b : LagFelt(l.start, fx, fy).biom) { ++langt[b]; forst[b] = std::min(forst[b], std::max(std::abs(fx), std::abs(fy))); }
	for (int i = int(Biom::Kloft); i < ALLE_BIOMER; ++i) if (langt[i] > 1600) ++sett[i];
	KREV(forst[int(Biom::Orken)] >= 4, hvor + ": ørkenen ligger for nær start"); KREV(forst[int(Biom::Regnskog)] >= 4 && forst[int(Biom::Kilder)] >= 4 && forst[int(Biom::Salt)] >= 4, hvor + ": regnskogen, kildelandet eller saltsletta ligger for nær start"); KREV(forst[int(Biom::Kloft)] >= 6 && forst[int(Biom::Kjempe)] >= 8 && forst[int(Biom::Aske)] >= 10, hvor + ": et av de farlige biomene ligger for nær start");
}

// Kaktusene i kløften, de døde trærne i askelandet og trærne i regnskogen har luft mellom seg. Nær en grense kan et tre høre til naboen
static void Goldt(uint32_t fro, int& alle, int& tett)
{
	const Kart start = LagKart(fro); const int L = FELTB * 40; const auto ned = [](int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); };
	for (const Biom biom : {Biom::Kloft, Biom::Aske, Biom::Regnskog}) if (Kart::Punkt p; FinnBiom(start, biom, start.sx, start.sy, 0, {-L, -L}, {L, L}, p))
	{
		const Felt f = LagFelt(start, ned(p.x, FELTB), ned(p.y, FELTH)); std::vector<uint8_t> tre(size_t(FELTB) * FELTH); for (const auto& q : f.traer) tre[size_t(q.y) * FELTB + q.x] = 1;
		for (const auto& q : f.traer) if (const int n = Treluft(biom); f.Paa(q.x, q.y) == biom && q.x >= n && q.y >= n && q.x < FELTB - n && q.y < FELTH - n) { ++alle; int ved = -1; for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) ved += tre[size_t(q.y + j) * FELTB + q.x + i]; tett += ved > 0; }
	}
}

// I ørkenen er sanden det meste. Alt stort der har luft rundt seg, også over kanten mellom to felt, og palmene står bare ved vannet
static void Orkenen(uint32_t fro, long long& ruter, long long& palmer)
{
	Kart start = LagKart(fro); Kart::Punkt p; const std::string hvor = "ørken " + std::to_string(fro); const int L = FELTB * 24; if (!FinnBiom(start, Biom::Orken, start.sx, start.sy, 0, {-L, -L}, {L, L}, p)) return;
	const auto ned = [](int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }; const int fx = ned(p.x, FELTB) - 1, fy = ned(p.y, FELTH) - 1, B = 3 * FELTB, H = 3 * FELTH; std::vector<uint8_t> biom(size_t(B) * H), vaat = biom, stort = biom;
	for (int b = 0; b < 3; ++b) for (int a = 0; a < 3; ++a)
	{
		const Felt f = LagFelt(start, fx - 1 + a, fy - 1 + b); const auto rute = [&](int x, int y) { return size_t(b * FELTH + y) * B + a * FELTB + x; };
		for (int y = 0; y < FELTH; ++y) for (int x = 0; x < FELTB; ++x) { biom[rute(x, y)] = uint8_t(f.Paa(x, y)); vaat[rute(x, y)] = f.vann[size_t(y) * FELTB + x] || f.vad[size_t(y) * FELTB + x]; }
		for (const auto* v : {&f.traer, &f.berg}) for (const auto& q : *v) stort[rute(q.x, q.y)] = 1;
	}
	for (int y = 6; y < H - 6; ++y) for (int x = 6; x < B - 6; ++x)
	{
		const size_t r = size_t(y) * B + x; if (biom[r] != uint8_t(Biom::Orken) || vaat[r]) continue; ++ruter; if (!stort[r]) continue; bool oase = false; int naer = 99;
		for (int j = -OASE; j <= OASE; ++j) for (int i = -OASE; i <= OASE; ++i) { const size_t q = size_t(y + j) * B + x + i; oase |= vaat[q]; if ((i || j) && stort[q]) naer = std::min(naer, std::max(std::abs(i), std::abs(j))); }
		palmer += oase; KREV(naer > (oase ? PALMELUFT : ORKENLUFT), hvor + ": to ting står for tett");
	}
	start.landfra.fill(9999); for (int b = -1; b < 2; ++b) for (int a = -1; a < 2; ++a) for (const uint8_t q : LagFelt(start, fx + a, fy + b).biom) KREV(q != uint8_t(Biom::Orken), hvor + ": ørken der den ikke skal være");
}

static int Tegn(const char* fil, int S, int b, const std::vector<int>& f)
{
	const int h = int(f.size()) / b; FILE* u = fopen(fil, "wb"); if (!u) return 1;
	fprintf(u, "P6\n%d %d\n255\n", b * S, h * S); for (int y = 0; y < h * S; ++y) for (int x = 0; x < b * S; ++x) { const int c = f[size_t(y / S) * b + x / S]; fputc(c >> 16, u); fputc(c >> 8 & 255, u); fputc(c & 255, u); }
	fclose(u); return 0;
}
static int Bilde(const char* fil, uint32_t fro, int ut)
{
	const Kart k = LagKart(fro); const Land l(fro, std::max(1, ut)); std::vector<int> f(l.biom.size()); // ett felt ut er akkurat startområdet
	const int farge[ALLE_BIOMER] = {0x2f7842, 0x96b950, 0x8c8a87, 0x4e6955, 0xb0a03c, 0xe3d296, 0xdfe8ee, 0xe08fb4, 0xc8643c, 0x5a4a5e, 0x1f6e6a, 0xf0c890, 0x1c6432, 0xe8a040, 0xf4d0e0};
	for (size_t r = 0; r < f.size(); ++r) f[r] = l.tre[r] ? l.biom[r] == uint8_t(Biom::Lauvskog) ? 0x6f6a1c : 0x144628 : l.stein[r] ? 0x464448 : l.vann[r] ? 0x2355a5 : l.vad[r] ? 0x82c8e6 : l.sti[r] ? 0xcda569 : farge[l.biom[r]];
	f[size_t((l.R - 1) * FELTH + k.sy) * l.B + (l.R - 1) * FELTB + k.sx] = 0xff3c00; return Tegn(fil, ut ? 3 : 8, l.B, f);
}

// Strømmen i elvene: samme svar hver gang, aldri brå sving, og langs elven og ikke på tvers
static void Stroemmen(uint32_t fro)
{
	const auto start = std::make_shared<const Kart>(LagKart(fro)); const Elvelop e(start), f(start); const std::string hvor = "strøm " + std::to_string(fro); int brudd = 0, par = 0, stille = 0, vaate = 0, langs = 0;
	for (int fy = -4; fy <= 4; ++fy) for (int fx = -4; fx <= 4; ++fx)
	{
		const Felt q = LagFelt(*start, fx, fy); for (int y = 4; y < FELTH - 4; y += 2) for (int x = 4; x < FELTB - 4; x += 2)
		{
			if (!q.vann[size_t(y) * FELTB + x] || q.Paa(x, y) == Biom::Kyst) continue; const int u = x + (fx + 1) * FELTB, v = y + (fy + 1) * FELTH; const auto p = e.Ved(u, v), r = e.Ved(u + 1, v), s = f.Ved(u, v);
			++vaate; if (!p.x && !p.y) { ++stille; continue; } const int l = p.x * p.x + p.y * p.y; KREV(l > 900000 && l < 1100000 && s.x == p.x && s.y == p.y, hvor + ": feil lengde, eller ikke samme svar to ganger");
			if (r.x || r.y) { ++par; brudd += p.x * r.x + p.y * r.y < 0; }
			int med = 0, mot = 0; for (int k = -4; k <= 4; ++k) { const auto vaat = [&](int dx, int dy) { const int a = x + (dx * k + (dx * k < 0 ? -500 : 500)) / 1000, b = y + (dy * k + (dy * k < 0 ? -500 : 500)) / 1000; return q.vann[size_t(b) * FELTB + a] || q.vad[size_t(b) * FELTB + a]; }; med += vaat(p.x, p.y); mot += vaat(-p.y, p.x); } langs += med >= mot;
		}
	}
	KREV(par > 100 && brudd * 100 <= par, hvor + ": strømmen snur " + std::to_string(brudd) + " av " + std::to_string(par) + " steder"); KREV(langs * 100 >= (vaate - stille) * 80, hvor + ": strømmen går på tvers " + std::to_string(vaate - stille - langs) + " av " + std::to_string(vaate - stille) + " steder");
}

// Vadestedene er smale, går fra bredd til bredd, og er åpne i begge ender
static void Vadene(uint32_t fro, int& store, int& hele)
{
	const Kart k = LagKart(fro); const std::string hvor = "vad, tall " + std::to_string(fro); std::vector<uint8_t> tatt(size_t(k.B) * k.H, 0);
	const auto vad = [&](int x, int y) { return x >= 0 && y >= 0 && x < k.B && y < k.H && k.vad[size_t(y) * k.B + x]; };
	for (const auto& t : k.traer) { bool naer = false; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) naer |= vad(t.x + i, t.y + j); KREV(!naer, hvor + ": tre i veien for et vadested"); }
	for (int y = 0; y < k.H; ++y) for (int x = 0; x < k.B; ++x)
	{
		int fullt = 0; for (int j = 0; j < 6; ++j) for (int i = 0; i < 6; ++i) fullt += vad(x + i, y + j); KREV(fullt < 36, hvor + ": en hel steinmark i elva");
		if (!vad(x, y) || tatt[size_t(y) * k.B + x]) continue;
		std::vector<int> ko{y * k.B + x}, land; tatt[size_t(ko[0])] = 1; bool ute = false;
		for (size_t i = 0; i < ko.size(); ++i) for (int d = 0; d < 9; ++d) { const int u = ko[i] % k.B + d % 3 - 1, v = ko[i] / k.B + d / 3 - 1; if (u < 0 || v < 0 || u >= k.B || v >= k.H) { ute = true; continue; } const int r = v * k.B + u; if (k.vad[r]) { if (!tatt[r]) { tatt[r] = 1; ko.push_back(r); } } else if (!k.vann[r]) land.push_back(r); }
		if (ute || ko.size() < 8) continue; int lengst = 0; for (int p : land) for (int q : land) lengst = std::max(lengst, std::max(std::abs(p % k.B - q % k.B), std::abs(p / k.B - q / k.B))); ++store; hele += lengst >= 4;
	}
}

// Noen strekninger ved havet har strand, og der står det verken trær eller stein like ved vannet. Samme svar hver gang
static void Strendene(uint32_t fro)
{
	const Kart start = LagKart(fro); const std::string hvor = "strand, tall " + std::to_string(fro); int med = 0, uten = 0, feil = 0;
	for (int fy = -9; fy <= 9; ++fy) for (int fx = -9; fx <= 9; ++fx)
	{
		if (std::abs(fx) < 2 && std::abs(fy) < 2) continue;
		const Felt f = LagFelt(start, fx, fy); std::vector<uint8_t> ting(size_t(FELTB) * FELTH, 0); for (const auto* v : {&f.traer, &f.berg}) for (const auto& p : *v) ting[size_t(p.y) * FELTB + p.x] = 1;
		for (int y = 1; y < FELTH - 1; ++y) for (int x = 1; x < FELTB - 1; ++x)
		{
			const size_t r = size_t(y) * FELTB + x; if (f.vann[r] || f.Paa(x, y) != Biom::Kyst || !(f.vann[r - 1] || f.vann[r + 1] || f.vann[r - FELTB] || f.vann[r + FELTB])) continue;
			const int u = (fx + 1) * FELTB + x, v = (fy + 1) * FELTH + y, b = Strandbredde(fro, u, v, Biom::Kyst); (b ? med : uten)++; feil += b && ting[r]; KREV(b >= 0 && b <= 480 && b == Strandbredde(fro, u, v, Biom::Kyst), hvor + ": umulig bredde");
		}
	}
	KREV(feil == 0, hvor + ": " + std::to_string(feil) + " trær eller steiner på stranden"); if (med + uten > 400) KREV(med * 100 > (med + uten) * 12 && uten * 100 > (med + uten) * 12, hvor + ": " + std::to_string(med) + " med strand og " + std::to_string(uten) + " uten");
}

int main(int n, char** a)
{
	if (n == 4 && !strcmp(a[1], "--bilde")) return Bilde(a[2], uint32_t(strtoul(a[3], nullptr, 10)), 0);
	if (n == 5 && !strcmp(a[1], "--land")) return Bilde(a[2], uint32_t(strtoul(a[3], nullptr, 10)), atoi(a[4]));
	struct Oppgave { uint32_t fro; int b, h; }; std::vector<Oppgave> liste;
	const uint32_t vanlige = std::getenv("GARD_ALLE_FRO") ? 600 : 180;
	for (uint32_t i = 0; i < vanlige; ++i) liste.push_back({i, KARTB, KARTH});
	for (uint32_t i = 0; i < 100; ++i) { liste.push_back({i * 7919u + 4000000000u, KARTB, KARTH}); liste.push_back({i, 120, 85}); }
	for (uint32_t i = 0; i < 20; ++i) liste.push_back({i, 220, 150});
	std::atomic<size_t> neste{0}; std::vector<std::thread> traader;
	for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) traader.emplace_back([&] { for (size_t j; (j = neste++) < liste.size() + 24;) if (j < 24) ProvLand(uint32_t(j)); else Prov(liste[j - 24].fro, liste[j - 24].b, liste[j - 24].h); });
	for (auto& t : traader) t.join();
	for (int i = 0; i < ALLE_BIOMER; ++i) KREV(sett[i] * 10 >= verdener * 9, "land: biom " + std::to_string(i) + " finnes bare i " + std::to_string(sett[i]) + " av " + std::to_string(verdener) + " verdener");
	{ std::set<std::vector<uint8_t>> ulike; for (uint32_t i = 0; i < 100; ++i) ulike.insert(LagKart(i).biom); KREV(ulike.size() == 100, "ulike tall ga like kart"); }
	for (uint32_t i = 1; i <= 8; ++i) Stroemmen(i);
	for (uint32_t i = 1; i <= 6; ++i) Strendene(i);
	{ int alle = 0, tett = 0; for (uint32_t i = 1; i <= 25; ++i) Goldt(i, alle, tett); KREV(alle > 1000 && tett * 100 <= alle, "goldt land: " + std::to_string(tett) + " av " + std::to_string(alle) + " trær står inntil et annet"); }
	{ long long ruter = 0, palmer = 0; for (uint32_t i = 1; i <= 40; ++i) Orkenen(i, ruter, palmer); KREV(ruter > 60000 && palmer > 100, "ørken: bare " + std::to_string(ruter) + " ruter og " + std::to_string(palmer) + " palmer"); }
	{ int store = 0, hele = 0; for (uint32_t i = 0; i < 200; ++i) Vadene(i, store, hele); KREV(store > 400 && hele * 100 >= store * 98, "vad: bare " + std::to_string(hele) + " av " + std::to_string(store) + " når over"); }
	{ const Kart k = LagKart(1, 10, 10); KREV(k.B == 120 && k.H == 85, "for små kart skal rundes opp"); }
	{ // fasit for kart 1. Endres den, får spillere et annet kart enn før for samme tall
		const Kart k = LagKart(1); uint32_t s = 2166136261u; auto ta = [&](int v) { s = (s ^ uint32_t(v)) * 16777619u; };
		for (size_t r = 0; r < k.biom.size(); ++r) ta(k.biom[r] + 4 * k.vann[r] + 8 * k.vad[r] + 16 * k.sti[r]);
		for (auto& p : k.traer) { ta(p.x); ta(p.y); }
		for (auto& p : k.berg) { ta(p.x); ta(p.y); }
		KREV(s == 4101022988u, "kart 1 er ikke som før, sjekksum " + std::to_string(s) + "u");
	}
	printf("%d øyer, og %d av dem kan nås til fots\n", oyer.load(), gangbare.load()); KREV(oyer >= 40 && gangbare * 4 < oyer, "øyer: for få, eller for mange som henger sammen med land");
	{ // og fasit for noen felt utenfor, fordi gamle bygder får nytt land fra denne koden
		for (const bool gammel : {true, false}) { Kart k = LagKart(1); k.landfra.fill(gammel ? 9999 : 0); uint32_t s = 2166136261u; auto ta = [&](int v) { s = (s ^ uint32_t(v)) * 16777619u; }; // uten de nye biomene er alt som før de kom
		for (int i = -4; i <= 4; ++i) { const Felt f = LagFelt(k, i * 5, 3 - i * i); for (size_t r = 0; r < f.biom.size(); ++r) ta(f.biom[r] + 16 * f.vann[r] + 32 * f.vad[r] + 64 * f.sti[r]); for (auto& p : f.traer) ta(p.x + 64 * p.y); for (auto& p : f.berg) ta(p.x + 64 * p.y); }
		KREV(s == (gammel ? 922462780u : 3166896145u), "feltene er ikke som før, sjekksum " + std::to_string(s) + "u"); }
	}
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
