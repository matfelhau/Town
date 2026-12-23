// Prøver kartet på mange tall: store biomer, alt kan nås til fots, elver har vadesteder, og starten har det bygda trenger.
// Med «--bilde fil.ppm 7» tegnes kart nummer 7 som bilde i stedet.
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
	int ruter[BIOMER] = {}, t[BIOMER] = {}, s[BIOMER] = {}, v[BIOMER] = {};
	for (int r = 0; r < N; ++r) { const int i = k.biom[r]; ++ruter[i]; t[i] += tre[r]; s[i] += stein[r]; v[i] += k.vann[r]; }
	auto del = [&](const int* n, Biom i) { return n[int(i)] * 100 / std::max(1, ruter[int(i)]); };
	KREV(del(t, Biom::Skog) >= 30 && del(t, Biom::Skog) > 2 * del(t, Biom::Eng), hvor + ": for lite skog i skogen");
	KREV(del(s, Biom::Fjell) >= 12, hvor + ": for lite stein i fjellet"); KREV(del(t, Biom::Eng) + del(s, Biom::Eng) <= 25, hvor + ": enga er ikke åpen"); KREV(del(v, Biom::Myr) >= 12, hvor + ": for lite vann i myra");

	// starten: tom lysning i skogen, med ved, stein og fiske i nærheten
	bool lysning = true, skog = true; int tomme = 0;
	for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) if (k.Lysning(x, y)) { const int r = y * b + x, dx = x - k.sx, dy = y - k.sy; ++tomme; const bool fast = (dy == -3 && (dx == 6 || dx == 7)) || (dy == -4 && dx == 6); lysning &= !k.vann[r] && !k.vad[r] && !tre[r] && bool(stein[r]) == fast; skog &= k.Paa(x, y) == Biom::Skog; }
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

static int Bilde(const char* fil, uint32_t fro)
{
	const Kart k = LagKart(fro); const int S = 8; std::vector<int> f(size_t(k.B) * k.H);
	const int farge[BIOMER] = {0x2f7842, 0x96b950, 0x8c8a87, 0x4e6955}; for (size_t r = 0; r < f.size(); ++r) f[r] = k.vann[r] ? 0x2355a5 : k.vad[r] ? 0x82c8e6 : k.sti[r] ? 0xcda569 : farge[k.biom[r]];
	for (auto& p : k.traer) f[size_t(p.y) * k.B + p.x] = 0x144628;
	for (auto& p : k.berg) f[size_t(p.y) * k.B + p.x] = 0x464448;
	f[size_t(k.sy) * k.B + k.sx] = 0xff3c00;
	FILE* u = fopen(fil, "wb"); if (!u) return 1; fprintf(u, "P6\n%d %d\n255\n", k.B * S, k.H * S);
	for (int y = 0; y < k.H * S; ++y) for (int x = 0; x < k.B * S; ++x) { const int c = f[size_t(y / S) * k.B + x / S]; fputc(c >> 16, u); fputc(c >> 8 & 255, u); fputc(c & 255, u); }
	fclose(u); return 0;
}

int main(int n, char** a)
{
	if (n == 4 && !strcmp(a[1], "--bilde")) return Bilde(a[2], uint32_t(strtoul(a[3], nullptr, 10)));
	struct Oppgave { uint32_t fro; int b, h; }; std::vector<Oppgave> liste;
	for (uint32_t i = 0; i < 600; ++i) liste.push_back({i, KARTB, KARTH});
	for (uint32_t i = 0; i < 100; ++i) { liste.push_back({i * 7919u + 4000000000u, KARTB, KARTH}); liste.push_back({i, 120, 85}); }
	for (uint32_t i = 0; i < 20; ++i) liste.push_back({i, 220, 150});
	std::atomic<size_t> neste{0}; std::vector<std::thread> traader;
	for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) traader.emplace_back([&] { for (size_t j; (j = neste++) < liste.size();) Prov(liste[j].fro, liste[j].b, liste[j].h); });
	for (auto& t : traader) t.join();
	{ std::set<std::vector<uint8_t>> ulike; for (uint32_t i = 0; i < 100; ++i) ulike.insert(LagKart(i).biom); KREV(ulike.size() == 100, "ulike tall ga like kart"); }
	{ const Kart k = LagKart(1, 10, 10); KREV(k.B == 120 && k.H == 85, "for små kart skal rundes opp"); }
	{ // fasit for kart 1. Endres den, får spillere et annet kart enn før for samme tall
		const Kart k = LagKart(1); uint32_t s = 2166136261u; auto ta = [&](int v) { s = (s ^ uint32_t(v)) * 16777619u; };
		for (size_t r = 0; r < k.biom.size(); ++r) ta(k.biom[r] + 4 * k.vann[r] + 8 * k.vad[r] + 16 * k.sti[r]);
		for (auto& p : k.traer) { ta(p.x); ta(p.y); }
		for (auto& p : k.berg) { ta(p.x); ta(p.y); }
		KREV(s == 422221203u, "kart 1 er ikke som før, sjekksum " + std::to_string(s) + "u");
	}
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
