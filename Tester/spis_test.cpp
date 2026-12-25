// Prøver at sultne folk legger fra seg arbeidet og spiser når det finnes mat, at arbeidet som er gjort, ikke går tapt, og at ingen går fram og tilbake.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }

static constexpr int VINTERDAG = 3 * AARSDAGER + 1;
// Et land med vann nederst, bål og et lager med mat
static Bygd Land(int mat, bool vinter)
{
	Bygd g; g.Start(30, 14); for (int x = 0; x < 30; ++x) g.vann[size_t(13) * 30 + x] = 1; g.NyTing(Slag::Baal, 6, 6); const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.GiVarer(l, KAAL, mat); g.GiVarer(l, VED, 100);
	if (vinter) g.tikk = (VINTERDAG - 1) * DOGN + 1; return g;
}
static void Vask(Bygd& g) { for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) for (int v : {int(FISK), int(STEIN)}) { g.brukt[v] += t.varer[v]; t.varer[v] = 0; } }

// Teller måltider og hvor mange tikk noen var helt sulten med mat på lageret
struct Dagen { int sulten = 0, maaltider = 0, avbrutt = 0; };
static Dagen Se(Bygd& g, int id, int tikk) { Dagen d; for (int i = 0; i < tikk; ++i) { const Folk foer = *g.Finn(id); g.Tikk(); const Folk& f = *g.Finn(id); d.sulten += !f.sult && g.Antall(KAAL) > 0; d.maaltider += f.plan.gjor == Gjor::Spis && f.plan.begynt && !foer.plan.begynt; d.avbrutt += foer.plan.gjor == Gjor::Arbeid && foer.plan.begynt && f.plan.gjor == Gjor::Spis; } return d; }

static void Kald()
{
	{ // det balanseteamet regnet ut: en kald fisker begynner på et langt kast rett før sulten melder seg
		Bygd g = Land(100, true); const int a = g.NyFolk("Tor", 12, 11); g.GiJobb(a, Jobb::Fiske); Folk& f = *g.Finn(a); f.sult = tall::SULT_SPISER + 200; f.kulde = 1; const Dagen d = Se(g, a, NATT - 10);
		Krev(!d.sulten, "kald fisker: helt sulten i " + std::to_string(d.sulten) + " tikk med mat på lageret"); Krev(d.maaltider >= 1, "kald fisker: spiste ikke"); }
	{ // kastet fortsetter der det slapp, også etter lagring midt i måltidet
		Bygd g = Land(100, true); const int a = g.NyFolk("Tor", 12, 11); g.GiJobb(a, Jobb::Fiske); while (!g.Finn(a)->plan.begynt) g.Tikk(); int arbeidet = 0; for (int i = 0; i < 200; ++i) { g.Tikk(); arbeidet += g.Finn(a)->plan.gjor == Gjor::Arbeid; } g.Finn(a)->sult = tall::SULT_SPISER / 3;
		Bygd k; bool lastet = false; for (int i = 0; i < tall::ARBEID_FISK_VINTER / 50 && !g.laget[FISK]; ++i) { g.Tikk(); const Folk& f = *g.Finn(a); arbeidet += f.plan.gjor == Gjor::Arbeid && f.plan.begynt; if (f.plan.gjor == Gjor::Spis && !lastet) { lastet = true; const std::string s = g.Lagre(); Krev(k.Last(s) && k.Lagre() == s, "kast: lagring endrer noe"); g = k; } }
		Krev(lastet && g.laget[FISK] > 0, "kast: fikk ingen fisk"); Krev(arbeidet <= tall::ARBEID_FISK_VINTER / 100 + 5, "kast: begynte på nytt, " + std::to_string(arbeidet) + " tikk arbeid"); }
}

static void Tingene()
{
	// arbeid på et tre, et berg og en åker: det som er gjort, står igjen
	const struct { Jobb j; Slag s; int arbeid; Vare v; } P[] = {{Jobb::Hogg, Slag::Tre, tall::ARBEID_TRE, VED}, {Jobb::Gruve, Slag::Berg, tall::ARBEID_BERG, STEIN}, {Jobb::Dyrk, Slag::Aaker, tall::ARBEID_JORD, KAAL}};
	for (auto& p : P)
	{
		const std::string hva = Bygd::Tekst(p.j); Bygd g = Land(100, false); const int t = g.NyTing(p.s, 12, 6), a = g.NyFolk("Tor", 11, 6); g.GiJobb(a, p.j); while (!g.Finn(a)->plan.begynt) g.Tikk(); for (int i = 0; i < 20; ++i) g.Tikk();
		g.Finn(a)->sult = 700; const long long foer = g.laget[p.v]; int spiste = 0, arbeidet = 21; bool ferdig = false;
		for (int i = 0; i < 600 && !ferdig; ++i) { g.Tikk(); const Folk& f = *g.Finn(a); spiste += f.plan.gjor == Gjor::Spis; arbeidet += f.plan.gjor == Gjor::Arbeid && f.plan.begynt; ferdig = p.j == Jobb::Dyrk ? g.ting[t].saadd != 0 : g.laget[p.v] > foer; }
		Krev(ferdig && spiste, hva + ": ble ikke ferdig etter maten"); Krev(arbeidet <= p.arbeid / 100 + 3, hva + ": begynte på nytt, " + std::to_string(arbeidet) + " tikk arbeid"); Krev(g.ting[t].arbeid == 0, hva + ": arbeidet henger igjen på en ferdig ting");
	}
	{ // nesten ferdig og bare litt sulten: gjør seg ferdig først
		Bygd g = Land(100, false); g.NyTing(Slag::Tre, 12, 6); const int a = g.NyFolk("Tor", 11, 6); g.GiJobb(a, Jobb::Hogg); while (!g.Finn(a)->plan.begynt) g.Tikk(); while (g.Finn(a)->plan.igjen > 1000) g.Tikk(); g.Finn(a)->sult = tall::SULT_SPISER - 100; const Dagen d = Se(g, a, 15); Krev(g.laget[VED] == 104 && !d.avbrutt, "nesten ferdig: skal felle treet først"); }
	{ // ingen mat: jobber videre
		Bygd g = Land(0, false); g.NyTing(Slag::Berg, 12, 6); const int a = g.NyFolk("Tor", 11, 6); g.GiJobb(a, Jobb::Gruve); g.Finn(a)->sult = 500; const Dagen d = Se(g, a, 700); Krev(!d.avbrutt && g.laget[STEIN] >= 4, "uten mat: skal jobbe videre"); }
	{ // en vinter tar det som var sådd, og arbeidet på det
		Bygd g = Land(100, false); const int t = g.NyTing(Slag::Aaker, 12, 6); g.ting[t].arbeid = 1234; g.tikk = (VINTERDAG - 1) * DOGN - 1; g.Tikk(); Krev(g.ting[t].arbeid == 0, "åker: arbeidet skal ikke overleve vinteren"); }
}

// Mange folk i alle jobber, også kalde og med lite mat. Ingen skal være sulten med mat på lageret, og ingen skal spise mer enn de trenger
static void Rot(uint32_t fro)
{
	const std::string hvor = "rot " + std::to_string(fro); Bygd g; g.NyDal(fro); uint32_t r = fro * 5167u + 1; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); };
	for (int i = 0; i < 6; ++i) g.NyFolk("F" + std::to_string(i), 18 + i, 20); int l = 0; for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) l = id; for (int i = 0; i < 8; ++i) g.Bygg(Slag::Aaker, 17 + i % 4, 22 + i / 4);
	g.tikk = (fro % 2 ? VINTERDAG - 1 : 3) * DOGN; std::map<int, int> maaltider; std::map<int, bool> spiste;
	for (int t = 0; t < 2 * DOGN; ++t)
	{
		if (t % 100 == 0) { for (int v : {int(KAAL), int(VED)}) if (g.ting[l].varer[v] < 60) g.GiVarer(l, Vare(v), 40); if (t % 500 == 0) Vask(g); }
		if (t % 300 == 0) for (auto& f : g.folk) { if (slump(3) == 0) g.GiJobb(f.id, Jobb(1 + slump(6))); if (t == 0 && fro % 2) f.kulde = 1; }
		g.Tikk(); for (auto& f : g.folk) { Krev(f.sult > 0, hvor + ": " + f.navn + " er helt sulten med mat på lageret"); const bool s = f.plan.gjor == Gjor::Spis && f.plan.begynt; maaltider[f.id] += s && !spiste[f.id]; spiste[f.id] = s; }
	}
	for (auto& [id, n] : maaltider) Krev(n <= 14, hvor + ": noen spiste " + std::to_string(n) + " ganger på to dager");
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall; for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke");
}

int main()
{
	Kald(); Tingene(); printf("Enkeltprøver ferdige\n");
	std::vector<std::thread> t; std::atomic<int> n{0}; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) t.emplace_back([&] { for (int k; (k = n++) < 60;) Rot(uint32_t(k + 1)); }); for (auto& q : t) q.join();
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
