// En tenkt spiller som følger målene og rådet på skjermen, med de samme grepene som i spillet og uten gratis varer.
// Prøver at den som følger med, klarer vinteren og får en by som vokser, og skriver tallene balansen kan leses av.
// g++ -std=c++20 -O2 -pthread Tester/spiller_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/spiller && /tmp/spiller
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }

static constexpr int AAR = 4 * AARSDAGER, AARENE = 3, DALER = 24, VERDENER = 8; // på det store kartet spilles det bare ett år, så prøven kan kjøres ofte

// Målene er de samme som i ASkog::Mal i Flate.cpp. Endres de der, må de endres her
struct Spiller
{
	int mal = 0, venter = 0, naadd[11] = {};

	static const Ting* Naer(const Bygd& g, Slag s, int x, int y) { const Ting* b = nullptr; int d = 1 << 30; for (auto& [i, t] : g.ting) if (t.slag == s) { const int a = (t.x - x) * (t.x - x) + (t.y - y) * (t.y - y); if (a < d) { d = a; b = &t; } } return b; }
	static int Tell(const Bygd& g, Slag s) { int n = 0; for (auto& [i, t] : g.ting) n += t.slag == s; return n; }
	static int Mat(const Bygd& g) { return g.Antall(FISK) + g.Antall(KAAL); }
	static int Med(const Bygd& g, Jobb j) { int n = 0; for (auto& f : g.folk) n += f.jobb == j && !f.barn; return n; }
	static Folk* Voksen(Bygd& g, const char* navn) { Folk* v = nullptr; for (Folk& f : g.folk) if (!f.barn && (!v || f.navn == navn)) v = &f; return v; }
	static bool Staar(const Folk& f) { return f.jobb == Jobb::Ingen || f.grunn == Grunn::ForKaldt || f.grunn == Grunn::IngenTomt || f.grunn == Grunn::IngenVann || f.grunn == Grunn::IngenTraer || f.grunn == Grunn::IngenStein || f.grunn == Grunn::FulltLager; }

	// Den billigste veien fra bålet til elven: det første treet som står i veien, eller -1 når det er åpent. vx, vy er vannet
	static int Vei(const Bygd& g, int& vx, int& vy)
	{
		const Ting* b = Naer(g, Slag::Baal, 21, 17); std::vector<int> d(size_t(g.B) * g.H, 1 << 30), fra(size_t(g.B) * g.H, -1); using P = std::pair<int, int>; std::priority_queue<P, std::vector<P>, std::greater<P>> k;
		const int s = (b->y + 1) * g.B + b->x; d[s] = 0; k.push({0, s});
		while (!k.empty())
		{
			const auto [c, r] = k.top(); k.pop(); if (c > d[r]) continue;
			const int x = r % g.B, y = r / g.B;
			if (g.vann[r]) { vx = x; vy = y; int tre = -1; for (int q = fra[r]; q >= 0; q = fra[q]) if (const Ting* t = g.Paa(q % g.B, q / g.B); t && t->slag == Slag::Tre) tre = t->id; return tre; }
			for (const auto& [dx, dy] : {P{1, 0}, P{-1, 0}, P{0, 1}, P{0, -1}})
			{
				const int X = x + dx, Y = y + dy, q = Y * g.B + X; if (X < 0 || Y < 0 || X >= g.B || Y >= g.H) continue;
				const Ting* t = g.Paa(X, Y); const bool tre = t && t->slag == Slag::Tre; if (!tre && !g.vann[q] && !g.Fri(X, Y)) continue;
				if (const int p = c + (tre ? 7 : 1); p < d[q]) { d[q] = p; fra[q] = r; k.push({p, q}); }
			}
		}
		vx = vy = -1; return -1;
	}
	static bool Sett(Bygd& g, Slag s)
	{
		int b, h, bx = -1, by = -1; Bygd::Storrelse(s, b, h); double best = 1e9; const Ting* l = Naer(g, Slag::Baal, 21, 17); const double hx = l->x + (s == Slag::Aaker ? -2 : 4), hy = l->y + (s == Slag::Aaker ? 4 : -4); // jordene sør for bålet, og husene nordøst
		for (int y = 1; y < g.H - h; ++y) for (int x = 1; x < g.B - b; ++x) { const double mx = x + b * 0.5, my = y + h * 0.5, a = std::hypot(mx - hx, my - hy) + (std::abs(mx - l->x - 0.5) < 3.6 && std::abs(my - l->y - 0.5) < 2.6 ? 20 : 0); if (a < best && g.KanBygge(s, x, y)) { best = a; bx = x; by = y; } }
		return bx >= 0 && g.Bygg(s, bx, by) >= 0;
	}
	static bool Til(Bygd& g, Folk& f, Slag s) { const Ting* t = Naer(g, s, f.x, f.y); return t && g.GiOppgave(f.id, t->x, t->y); }
	static bool Fisk(Bygd& g, Folk& f) { int x, y; return Vei(g, x, y) < 0 && x >= 0 && g.GiOppgave(f.id, x, y); }

	void Gjor(Bygd& g)
	{
		Folk &bo = *Voksen(g, "Bo"), &ned = *Voksen(g, "Ned"), &ada = *Voksen(g, "Ada"), &ida = *Voksen(g, "Ida"); int x, y;
		if (mal == 0 && bo.jobb != Jobb::Hogg) Til(g, bo, Slag::Tre);
		if (mal == 1) while (Tell(g, Slag::Aaker) < 6 && Sett(g, Slag::Aaker)) {}
		if (mal == 2 && ned.jobb != Jobb::Dyrk) Til(g, ned, Slag::Aaker);
		if (mal == 3 && ada.jobb != Jobb::Gruve) Til(g, ada, Slag::Berg);
		if (mal == 4) { if (!Tell(g, Slag::Tomt)) Sett(g, Slag::Hus); if (ida.jobb != Jobb::Bygg) Til(g, ida, Slag::Tomt); }
		if (mal == 5 && bo.grunn == Grunn::FulltLager && !Tell(g, Slag::Tomt)) Sett(g, Slag::Lager); // rådet på skjermen. Uten plass til mer ved blir treet i veien stående
		if (mal == 5) { if (const int tre = Vei(g, x, y); tre >= 0) { const Ting t = g.ting[tre]; if (bo.ox != t.x || bo.oy != t.y) g.GiOppgave(bo.id, t.x, t.y); } else if (ada.jobb != Jobb::Fiske) Fisk(g, ada); }
		if (mal >= 6) Styr(g, ida);
	}
	// Etter de første målene: ledige folk får det rådet sier, og bygda får hus og jorder til de nye
	void Styr(Bygd& g, Folk& ida)
	{
		const int folk = int(g.folk.size()), M = g.Vinterdager() * g.MatPerDag(), V = g.Vinterdager() * g.VedPerNatt(); const bool vinter = g.Tid() == Aarstid::Vinter;
		int byggeplasser = 0, stein = 0, ved = 0; for (auto& [i, t] : g.ting) if (g.Bygges(t)) { const auto k = g.Trengs(t); ++byggeplasser; ved += k.ved - t.varer[VED]; stein += k.stein - t.varer[STEIN]; }
		if (folk >= g.Sengene() && !byggeplasser) // først rom og etasje, så et nytt hus
		{
			bool ny = false; for (int id : std::vector<int>(g.Alle(Slag::Hus))) for (husbygg::Del d : {husbygg::Del::RomHoyre, husbygg::Del::RomVenstre, husbygg::Del::Etasje}) ny = ny || g.ByggUt(id, d);
			if (ny || Sett(g, Slag::Hus)) ++byggeplasser;
		}
		if (!vinter) while (Tell(g, Slag::Aaker) < 6 * ((folk + 3) / 4) && Sett(g, Slag::Aaker)) {}
		const auto Trengs = [&](Jobb j)
		{
			switch (j)
			{
			case Jobb::Bygg: return byggeplasser > 0 && Med(g, j) < 1 + folk / 10;
			case Jobb::Gruve: return byggeplasser > 0 && g.Antall(STEIN) < stein && !Med(g, j) && Tell(g, Slag::Berg) > 0;
			case Jobb::Dyrk: return !vinter && Med(g, j) < (Tell(g, Slag::Aaker) + 5) / 6;
			case Jobb::Hogg: return g.Antall(VED) < V + ved && (Mat(g) >= M || g.Antall(VED) * std::max(1, g.MatPerDag()) <= Mat(g) * std::max(1, g.VedPerNatt()));
			default: return Mat(g) < std::max(M, 7 * folk); // nok til at noen flytter inn og får barn
			}
		};
		const auto Gi = [&](Folk& f, Jobb j) { return j == Jobb::Bygg ? g.GiJobb(f.id, j) : j == Jobb::Gruve ? Til(g, f, Slag::Berg) : j == Jobb::Dyrk ? Til(g, f, Slag::Aaker) : j == Jobb::Hogg ? Til(g, f, Slag::Tre) : Fisk(g, f); };
		for (Jobb j : {Jobb::Bygg, Jobb::Gruve, Jobb::Dyrk}) if (Trengs(j)) // de som hogger, tas når ingen er ledige
		{
			Folk* f = j == Jobb::Bygg && Staar(ida) ? &ida : nullptr; for (Folk& a : g.folk) if (!f && !a.barn && Staar(a)) f = &a;
			for (Folk& a : g.folk) if (!f && !a.barn && a.jobb == Jobb::Hogg) f = &a;
			if (f) Gi(*f, j);
		}
		for (Folk& f : g.folk) if (!f.barn && Staar(f)) for (Jobb j : {Jobb::Hogg, Jobb::Fiske}) if (f.jobb != j && Trengs(j) && Gi(f, j)) break;
	}
	bool Naadd(const Bygd& g) const
	{
		const int M = g.Vinterdager() * g.MatPerDag(), V = g.Vinterdager() * g.VedPerNatt(); int saadd = 0; for (auto& [i, t] : g.ting) saadd += t.slag == Slag::Aaker && t.saadd;
		switch (mal)
		{
		case 0: return g.laget[VED] >= tall::START_VED + 12;
		case 1: return Tell(g, Slag::Aaker) >= 6;
		case 2: return std::max<long long>(saadd, g.laget[KAAL] - tall::START_KAAL) >= 6;
		case 3: return g.laget[STEIN] >= 6;
		case 4: return Tell(g, Slag::Hus) >= 1;
		case 5: return g.laget[FISK] >= 6;
		case 6: return g.folk.size() >= 6 || g.Tid() >= Aarstid::Host || g.Aar() > 1;
		case 7: return g.Tid() == Aarstid::Vinter || g.Aar() > 1 || (g.Tid() == Aarstid::Host && Mat(g) >= M && g.Antall(VED) >= V);
		case 8: return g.Aar() > 1;
		case 9: return g.folk.size() >= 12;
		default: return false;
		}
	}
	void Tikk(Bygd& g, int hver) { while (Naadd(g)) naadd[mal++] = g.Dag(); if (venter-- <= 0) { venter = hver; Gjor(g); } }
};

struct Aarstall { int sult = 0, frost = 0, dro = 0, fodt = 0, kom = 0, folk = 0, barn = 0, mat = 0, ved = 0; };
struct Resultat { Aarstall aar[AARENE]; int naadd[11] = {}; };

static Resultat Spill(uint32_t fro, int hver, const std::string& hvor, bool verden = false)
{
	Bygd g; if (verden) g.NyVerden(fro * 7919u); else g.NyDal(fro * 7919u); Spiller p; Resultat r;
	for (int t = 0; t < (verden ? 1 : AARENE) * AAR * DOGN; ++t)
	{
		const int a = g.Aar() - 1; if (hver) p.Tikk(g, hver); g.Tikk(); Aarstall& q = r.aar[a];
		for (auto& h : g.hendelser) { q.sult += h.slag == Hendelse::Sulten; q.frost += h.slag == Hendelse::Kaldt; q.dro += h.slag == Hendelse::Dro; q.fodt += h.slag == Hendelse::Fodt; q.kom += h.slag == Hendelse::Kom; } g.hendelser.clear();
		const int iaar = g.tikk - a * AAR * DOGN; if (iaar == (AAR - g.Vinterdager()) * DOGN) { q.mat = Spiller::Mat(g); q.ved = g.Antall(VED); }
		if (iaar == AAR * DOGN) { q.folk = int(g.folk.size()); for (auto& f : g.folk) q.barn += f.barn; }
		if (g.tikk % (5 * DOGN) == 700) { Bygd k; const std::string s = g.Lagre(); const bool ok = k.Last(s) && k.Lagre() == s; Krev(ok, hvor + ": lagringen ble endret dag " + std::to_string(g.Dag())); if (ok) g = k; } // spilles videre fra lagringen
	}
	std::copy(std::begin(p.naadd), std::end(p.naadd), r.naadd); return r;
}

int main()
{
	struct { const char* navn; int hver; std::vector<Resultat> r; } m[] = {{"ser til bygda hvert 10. sekund", 100, {}}, {"hvert 30. sekund", 300, {}}, {"hvert 60. sekund", 600, {}}, {"en gang i døgnet", DOGN, {}}, {"gjør ingenting", 0, {}}};
	constexpr int MAATER = 5; for (auto& s : m) s.r.resize(DALER); constexpr int STORE[] = {0, 2}; std::vector<Resultat> stor(2 * VERDENER);
	std::vector<std::thread> t; std::atomic<int> n{0}; const int traader = std::max(2, int(std::thread::hardware_concurrency()) / 2);
	for (int i = 0; i < traader; ++i) t.emplace_back([&] { for (int k; (k = n++) < MAATER * DALER + 2 * VERDENER;) {
		if (const int v = k - MAATER * DALER; v >= 0) { auto& s = m[STORE[v % 2]]; stor[v] = Spill(uint32_t(v / 2 + 1), s.hver, std::string(s.navn) + ", verden " + std::to_string(v / 2 + 1), true); continue; }
		 auto& s = m[k % MAATER]; const int dal = k / MAATER; s.r[dal] = Spill(uint32_t(dal + 1), s.hver, std::string(s.navn) + ", dal " + std::to_string(dal + 1)); } });
	for (auto& q : t) q.join();

	printf("%d daler i %d år. Vanlig fart er %d sekunder per døgn\n", DALER, AARENE, DOGN / TIKK);
	for (auto& s : m)
	{
		printf("%s\n", s.navn);
		for (int a = 0; a < AARENE; ++a)
		{
			Aarstall u; int hele = 0, minst = 1 << 30, matmin = 1 << 30; for (auto& r : s.r) { const Aarstall& q = r.aar[a]; u.sult += q.sult; u.frost += q.frost; u.dro += q.dro; u.fodt += q.fodt; u.kom += q.kom; u.folk += q.folk; u.barn += q.barn; u.mat += q.mat; u.ved += q.ved; hele += !q.dro; minst = std::min(minst, q.folk); matmin = std::min(matmin, q.mat); }
			printf("  år %d: %2d av %d uten at noen dro (%d dro), sult %d, frost %d. Folk til slutt %.1f (minst %d), av dem %.1f barn. Kom %d, født %d. Ved vinterstart: mat %d (minst %d), ved %d\n", a + 1, hele, DALER, u.dro, u.sult, u.frost, double(u.folk) / DALER, minst, double(u.barn) / DALER, u.kom, u.fodt, u.mat / DALER, matmin, u.ved / DALER);
		}
	}
	// De to første spillemåtene skal klare seg. De trege skrives bare ut, for der er svaret en smakssak
	for (int k = 0; k < 2; ++k) { int fodt = 0; for (int dal = 0; dal < DALER; ++dal)
	{
		const Resultat& r = m[k].r[dal]; const std::string hvor = std::string(m[k].navn) + ", dal " + std::to_string(dal + 1);
		for (int a = 0; a < AARENE; ++a) { const Aarstall& q = r.aar[a]; const std::string aar = hvor + ", år " + std::to_string(a + 1); Krev(!q.dro, aar + ": noen dro"); Krev(!q.sult, aar + ": noen sultet"); Krev(!q.frost, aar + ": noen frøs"); fodt += q.fodt; }
		for (int i = 0; i < 6; ++i) Krev(r.naadd[i] && r.naadd[i] <= 3 * AARSDAGER, hvor + ": mål " + std::to_string(i) + " ble ikke nådd før vinteren");
		Krev(r.aar[1].folk >= 6, hvor + ": bygda vokste ikke det andre året"); Krev(r.aar[2].folk > r.aar[1].folk, hvor + ": bygda vokste ikke det tredje året");
	} Krev(fodt >= DALER, std::string(m[k].navn) + ": nesten ingen barn ble født"); }
	for (int v = 0; v < 2 * VERDENER; ++v)
	{
		const Aarstall& q = stor[v].aar[0]; const std::string hvor = std::string(m[STORE[v % 2]].navn) + ", verden " + std::to_string(v / 2 + 1);
		Krev(!q.dro, hvor + ": noen dro"); Krev(!q.sult, hvor + ": noen sultet"); Krev(!q.frost, hvor + ": noen frøs"); Krev(q.mat >= 3 * AARSDAGER * 4, hvor + ": for lite mat til vinteren");
		for (int i = 0; i < 6; ++i) Krev(stor[v].naadd[i] && stor[v].naadd[i] <= 3 * AARSDAGER, hvor + ": mål " + std::to_string(i) + " ble ikke nådd før vinteren");
	}
	for (int k = 0; k < 2; ++k) { int mat = 0, ved = 0, minst = 1 << 30; for (int v = k; v < 2 * VERDENER; v += 2) { const Aarstall& q = stor[v].aar[0]; mat += q.mat; ved += q.ved; minst = std::min(minst, q.mat); } printf("det store kartet, %s: ved vinterstart mat %d (minst %d), ved %d\n", m[STORE[k]].navn, mat / VERDENER, minst, ved / VERDENER); }
	for (auto& r : m[4].r) Krev(r.aar[0].dro > 0 && r.aar[0].sult > 0 && r.aar[0].frost > 0, "gjør ingenting: vinteren skal merkes for den som ikke gjør noe");
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
