// En tenkt spiller som følger målene og rådet på skjermen, med de samme grepene som i spillet og uten gratis varer.
// Prøver at den som følger med, klarer vinteren og får en by som vokser, og skriver tallene balansen kan leses av.
// g++ -std=c++20 -O2 -pthread Tester/spiller_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/spiller && /tmp/spiller
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>
using namespace gard;
static std::atomic<int> feil{0}; static std::atomic<long long> sjekker{0}; static std::mutex laas;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 12) { std::lock_guard l(laas); printf("  FEIL: %s\n", s.c_str()); } }

static constexpr int AAR = 4 * AARSDAGER, AARENE = 3, DALER = 24, VERDENER = 8; // på det store kartet spilles det bare ett år, så prøven kan kjøres ofte

struct Aarstall { int sult = 0, frost = 0, dro = 0 /* sult, kulde og alle andre grunner spilleren kunne gjort noe med */, drap = 0 /* drept, eller borte etter et drap */, feber = 0 /* døde av feber */, ulv = 0 /* tatt av ulver på vei hjem i mørket, bare i prøvedalene, som ikke har fiender */, fodt = 0, kom = 0, folk = 0, barn = 0, mat = 0, ved = 0; };
struct Resultat { Aarstall aar[AARENE]; int naadd[11] = {}; };

static Resultat Spill(uint32_t fro, int hver, const std::string& hvor, bool verden = false)
{
	Bygd g; if (verden) g.NyVerden(fro * 7919u); else g.NyDal(fro * 7919u); Provespiller p; Resultat r;
	for (int t = 0; t < (verden ? 1 : AARENE) * AAR * DOGN; ++t)
	{
		const int a = g.Aar() - 1; if (hver) p.Tikk(g, hver); g.Tikk(); Aarstall& q = r.aar[a];
		for (auto& h : g.hendelser) { q.sult += h.slag == Hendelse::Sulten; q.frost += h.slag == Hendelse::Kaldt; if (h.slag == Hendelse::Dod && g.graver.back().av == person::Dodsfall::Sykdom) ++q.feber; else if (!verden && h.slag == Hendelse::Dod && (g.graver.back().av == person::Dodsfall::Ulver || g.graver.back().av == person::Dodsfall::Angrep)) ++q.ulv; else if (h.slag == Hendelse::Dro || h.slag == Hendelse::Dod) ++((h.slag == Hendelse::Dod ? g.graver.back().av == person::Dodsfall::Drap : g.feider[feide::Hendelse::Mord] > 0) ? q.drap : q.dro); q.fodt += h.slag == Hendelse::Fodt; q.kom += h.slag == Hendelse::Kom; } g.hendelser.clear();
		const int iaar = g.tikk - a * AAR * DOGN; if (iaar == (AAR - g.Vinterdager()) * DOGN) { q.mat = g.Mat(); q.ved = g.Antall(VED); }
		if (iaar == AAR * DOGN) { q.folk = int(g.folk.size()); for (auto& f : g.folk) q.barn += f.barn; }
		if (g.tikk % (5 * DOGN) == 700) { Bygd k; const std::string s = g.Lagre(); const bool ok = k.Last(s) && k.Lagre() == s; Krev(ok, hvor + ": lagringen ble endret dag " + std::to_string(g.Dag())); if (ok) g = k; } // spilles videre fra lagringen
	}
	std::copy(std::begin(p.naadd), std::end(p.naadd), r.naadd); return r;
}

int main()
{
	struct { const char* navn; int hver; std::vector<Resultat> r; } m[] = {{"ser til bygda hvert 10. sekund", 100, {}}, {"hvert 30. sekund", 300, {}}, {"hvert 60. sekund", 600, {}}, {"en gang i døgnet", DOGN, {}}, {"gjør ingenting", 0, {}}};
	// Bare midterste to spillemåter er rene målinger. Alle krav bruker fortsatt alle daler.
	for (int k = 0; k < 5; ++k) m[k].r.resize((k == 2 || k == 3) && !std::getenv("GARD_ALLE_FRO") ? 4 : DALER);
	constexpr int MAATER = 5; constexpr int STORE[] = {0, 2}; std::vector<Resultat> stor(2 * VERDENER);
	std::vector<std::thread> t; std::atomic<int> n{0}; const int traader = std::max(2, int(std::thread::hardware_concurrency()) / 2);
	for (int i = 0; i < traader; ++i) t.emplace_back([&] { for (int k; (k = n++) < MAATER * DALER + 2 * VERDENER;) {
		if (const int v = k - MAATER * DALER; v >= 0) { auto& s = m[STORE[v % 2]]; stor[v] = Spill(uint32_t(v / 2 + 1), s.hver, std::string(s.navn) + ", verden " + std::to_string(v / 2 + 1), true); continue; }
		 auto& s = m[k % MAATER]; const int dal = k / MAATER; if (dal >= int(s.r.size())) continue; s.r[dal] = Spill(uint32_t(dal + 1), s.hver, std::string(s.navn) + ", dal " + std::to_string(dal + 1)); } });
	for (auto& q : t) q.join();

	printf("%d daler i %d år. Vanlig fart er %d sekunder per døgn\n", DALER, AARENE, DOGN / TIKK);
	for (auto& s : m)
	{
		const int antall = int(s.r.size()); printf("%s, %d daler\n", s.navn, antall);
		for (int a = 0; a < AARENE; ++a)
		{
			Aarstall u; int hele = 0, minst = 1 << 30, matmin = 1 << 30; for (auto& r : s.r) { const Aarstall& q = r.aar[a]; u.sult += q.sult; u.frost += q.frost; u.dro += q.dro; u.drap += q.drap; u.feber += q.feber; u.fodt += q.fodt; u.kom += q.kom; u.folk += q.folk; u.barn += q.barn; u.mat += q.mat; u.ved += q.ved; hele += !q.dro; minst = std::min(minst, q.folk); matmin = std::min(matmin, q.mat); }
			printf("  år %d: %2d av %d uten at noen døde eller dro (%d i alt), sult %d, frost %d. Folk til slutt %.1f (minst %d), av dem %.1f barn. Kom %d, født %d. Ved vinterstart: mat %d (minst %d), ved %d\n", a + 1, hele, antall, u.dro, u.sult, u.frost, double(u.folk) / antall, minst, double(u.barn) / antall, u.kom, u.fodt, u.mat / antall, matmin, u.ved / antall);
		}
	}
	// De to første spillemåtene skal klare seg. De trege skrives bare ut, for der er svaret en smakssak
	// Uvennskap kan ende i drap også i en bygd som har det bra, omtrent hvert 22. år. Her er det 144 år, så flere enn 14 er for mange. Hvor ofte det skjer, prøves nøyere i feide_test
	int drap = 0, feber = 0, ulv = 0; for (int k = 0; k < 2; ++k) for (auto& r : m[k].r) for (auto& q : r.aar) drap += q.drap, feber += q.feber, ulv += q.ulv; printf("Drept eller borte etter drap hos dem som følger med: %d\n", drap); Krev(drap <= 14, "for mange drap i bygder som har det bra"); printf("Døde av feber hos dem som følger med: %d\n", feber); Krev(feber <= 14, "for mange dør av feber i bygder som har det bra"); printf("Tatt av ulver hos dem som følger med: %d\n", ulv); Krev(ulv <= 6, "ulvene tar for mange i bygder som har det bra"); // prøvespilleren setter opp fakler, men har ingen vakt. Målt til 2 på 144 år
	for (int k = 0; k < 2; ++k) { int fodt = 0; for (int dal = 0; dal < DALER; ++dal)
	{
		const Resultat& r = m[k].r[dal]; const std::string hvor = std::string(m[k].navn) + ", dal " + std::to_string(dal + 1);
		for (int a = 0; a < AARENE; ++a) { const Aarstall& q = r.aar[a]; const std::string aar = hvor + ", år " + std::to_string(a + 1); Krev(!q.dro, aar + ": noen døde eller dro"); Krev(!q.sult, aar + ": noen sultet"); Krev(!q.frost, aar + ": noen frøs"); fodt += q.fodt; }
		for (int i = 0; i < 6; ++i) Krev(r.naadd[i] && r.naadd[i] <= 3 * AARSDAGER, hvor + ": mål " + std::to_string(i) + " ble ikke nådd før vinteren");
		Krev(r.aar[1].folk >= 6, hvor + ": bygda vokste ikke det andre året"); Krev(r.aar[2].folk > r.aar[1].folk, hvor + ": bygda vokste ikke det tredje året");
	} Krev(fodt >= DALER, std::string(m[k].navn) + ": nesten ingen barn ble født"); }
	for (int v = 0; v < 2 * VERDENER; ++v)
	{
		const Aarstall& q = stor[v].aar[0]; const std::string hvor = std::string(m[STORE[v % 2]].navn) + ", verden " + std::to_string(v / 2 + 1);
		Krev(!q.dro, hvor + ": noen døde eller dro"); Krev(!q.sult, hvor + ": noen sultet"); Krev(!q.frost, hvor + ": noen frøs"); Krev(q.mat >= 3 * AARSDAGER * 4, hvor + ": for lite mat til vinteren");
		for (int i = 0; i < 6; ++i) Krev(stor[v].naadd[i] && stor[v].naadd[i] <= 3 * AARSDAGER, hvor + ": mål " + std::to_string(i) + " ble ikke nådd før vinteren");
	}
	for (int k = 0; k < 2; ++k) { int mat = 0, ved = 0, minst = 1 << 30; for (int v = k; v < 2 * VERDENER; v += 2) { const Aarstall& q = stor[v].aar[0]; mat += q.mat; ved += q.ved; minst = std::min(minst, q.mat); } printf("det store kartet, %s: ved vinterstart mat %d (minst %d), ved %d\n", m[STORE[k]].navn, mat / VERDENER, minst, ved / VERDENER); }
	for (auto& r : m[4].r) Krev(r.aar[0].dro > 0 && r.aar[0].sult > 0 && r.aar[0].frost > 0, "gjør ingenting: vinteren skal merkes for den som ikke gjør noe");
	printf("%lld sjekker, %d feil\n", sjekker.load(), feil.load()); return feil ? 1 : 0;
}
