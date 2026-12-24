// Prøver at de som reiser mellom byene, aldri går på dypt vann, se Ferdsel.h. Først på små kart, så med handelsfolk som sendes til bygder med elv.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <queue>
#include <string>
using namespace gard; using ferdsel::Punkt;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static uint32_t terning = 1; static int Kast(int n) { terning = terning * 1664525u + 1013904223u; return int((terning >> 8) % uint32_t(n)); }
static int Hel(double a) { return int(std::floor(a + 0.5)); }

// Tilfeldige elver og vann. Finnes det en tørr vei på kartet, skal den som reiser, holde seg tørr hele veien
static void Kart1()
{
	int rundt = 0, uten = 0; constexpr int N = 150;
	for (uint32_t fro = 1; fro <= 400; ++fro)
	{
		terning = fro; std::vector<uint8_t> v(N * N); const std::string hvor = "kart " + std::to_string(fro);
		for (int e = 0; e < 1 + Kast(3); ++e) { double x = 20 + Kast(N - 40); const int bred = 2 + Kast(7), vad = Kast(5) ? 10 + Kast(N - 20) : -99; for (int y = 0; y < N; ++y) { x += (Kast(21) - 10) / 10.0; for (int i = 0; i < bred; ++i) if (const int a = int(x) + i; a >= 0 && a < N && std::abs(y - vad) > 1) v[size_t(y * N + a)] = 1; } }
		for (int e = 0; e < Kast(5); ++e) { const int x = Kast(N), y = Kast(N), r = 3 + Kast(14); for (int b = -r; b <= r; ++b) for (int a = -r; a <= r; ++a) if (a * a + b * b <= r * r && x + a >= 0 && y + b >= 0 && x + a < N && y + b < N) v[size_t((y + b) * N + x + a)] = 1; }
		const auto vaat = [&](int x, int y) { return x < 0 || y < 0 || x >= N || y >= N || v[size_t(y * N + x)]; }; int ax, ay, bx, by; do { ax = Kast(20); ay = Kast(N); } while (vaat(ax, ay)); do { bx = N - 1 - Kast(20); by = Kast(N); } while (vaat(bx, by));
		std::vector<uint8_t> naadd(N * N); std::queue<int> q; q.push(ay * N + ax); naadd[size_t(ay * N + ax)] = 1; while (!q.empty()) { const int r = q.front(); q.pop(); for (const auto& [i, j] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) if (const int x = r % N + i, y = r / N + j; !vaat(x, y) && !naadd[size_t(y * N + x)]) { naadd[size_t(y * N + x)] = 1; q.push(y * N + x); } }
		const bool gaar = naadd[size_t(by * N + bx)]; const ferdsel::Vei w = ferdsel::Finn(ax, ay, bx, by, vaat); KREV(w.punkter.front() == std::pair(ax, ay) && w.punkter.back() == std::pair(bx, by), hvor + ": veien går ikke dit den skal");
		if (ferdsel::Torr(ax, ay, bx, by, vaat)) KREV(w.punkter.size() == 2, hvor + ": en omvei uten vann"); else ++rundt;
		int vaate = 0; Punkt for1 = w.Ved(0); const int steg = int(w.langt.back() * 10) + 1; for (int i = 0; i <= steg; ++i) { const Punkt p = w.Ved(double(i) / steg); vaate += vaat(Hel(p.x), Hel(p.y)); KREV(std::hypot(p.x - for1.x, p.y - for1.y) < 0.11, hvor + ": et hopp"); for1 = p; }
		if (gaar) KREV(vaate == 0, hvor + ": går på vannet i " + std::to_string(vaate) + " av " + std::to_string(steg)); else ++uten;
	}
	printf("  400 kart, vann midt i veien i %d, og ingen vei rundt i %d\n", rundt, uten); KREV(rundt > 200 && uten > 20, "for lite vann i prøven");
}

// Handelsfolk går hjemmefra til bygda. Slik det var, gikk de på en rett strek
static void Handelsfolk()
{
	int bygder = 0, foer = 0, naa = 0, vad = 0, hjem = 0; double lengst = 1, ms = 0;
	constexpr uint32_t ELV = 3131835183u; // en stor verden med en elv rett øst for bålet, og et vadested litt lenger sør
	for (uint32_t nr = 0; nr <= 60; ++nr)
	{
		const uint32_t fro = nr ? nr : ELV; const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, nr ? 41 : int(Bygd::STOR)); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); Juks::Avdekk(g, b.x, b.y, 90);
		g.tikk += DOGN / 3; const int by = Juks::Besok(g, nabo::Aerend::Handel, 6, true); if (by < 0) continue; ++bygder; const nabo::Flokk& f = g.utland.flokker.back(); const nabo::Bygda vi = g.Vi(); KREV(!f.hjem && f.framme > g.Dag() && g.utland.tilbud.by < 0, hvor + ": de er ikke på vei");
		const int hx = g.HjorneX(), hy = g.HjorneY(), dager = f.framme - f.gikk; const double ax = g.utland.byer[size_t(by)].x, ay = g.utland.byer[size_t(by)].y, rett = std::hypot(ax - vi.x, ay - vi.y);
		const auto start = std::chrono::steady_clock::now(); g.Underveis(f, vi, 0); ms = std::max(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
		bool gammel = false, ny = false, over = false; double langt = 0; Punkt sist = g.Underveis(f, vi, 0); KREV(std::hypot(sist.x - ax, sist.y - ay) < 1e-6, hvor + ": de går ikke hjemmefra");
		for (int i = 0; i <= 12000; ++i)
		{
			const double del = i / 12000.0; gammel |= g.Vann(Hel(ax + (vi.x - ax) * del) + hx, Hel(ay + (vi.y - ay) * del) + hy); const Punkt p = g.Underveis(f, vi, del * dager); ny |= g.Vann(Hel(p.x) + hx, Hel(p.y) + hy); over |= g.Vad(Hel(p.x) + hx, Hel(p.y) + hy); langt += std::hypot(p.x - sist.x, p.y - sist.y); sist = p;
			if (i % 40 == 0) { const auto r = byplan::Rekke(f, [&](double bak) { Punkt q = g.Underveis(f, vi, del * dager, bak); q.x += hx + 0.5; q.y += hy + 0.5; return q; }, [&](int x, int y) { return g.Vann(x, y); }, [](int, int) { return false; }); KREV(r.size() == f.hvem.size(), hvor + ": en i flokken er borte"); for (const auto& q : r) KREV(!g.Vann(int(std::floor(q.x)), int(std::floor(q.y))), hvor + ": en bak i flokken går på vannet"); }
		}
		KREV(std::hypot(sist.x - vi.x, sist.y - vi.y) < 1e-6, hvor + ": de kommer ikke fram"); if (!nr) KREV(gammel && over, "på en rett strek går de over elven, og nå over vadestedet"); foer += gammel; naa += ny; vad += over; lengst = std::max(lengst, langt / rett); KREV(!ny, hvor + ": handelsfolk går på dypt vann");
		// samme vei hjem igjen, og den som får se mer av landet eller åpner bygda på nytt, ser det samme
		nabo::Flokk h = f; h.hjem = true; for (int i = 0; i <= 100; ++i) { const Punkt p = g.Underveis(f, vi, i * dager / 100.0), q = g.Underveis(h, vi, (100 - i) * dager / 100.0); hjem += std::hypot(p.x - q.x, p.y - q.y) < 1e-6; }
		if (nr && nr % 6 == 0) { Bygd to; KREV(to.Last(g.Lagre()), hvor + ": kan ikke åpnes"); Juks::Avdekk(g, b.x + 100, b.y, 50); Juks::Avdekk(to, b.x + 100, b.y, 50); for (int i = 0; i <= 100; ++i) { const Punkt p = g.Underveis(f, vi, i / 100.0), q = to.Underveis(f, vi, i / 100.0); KREV(p.x == q.x && p.y == q.y, hvor + ": en annen vei etter lagring"); } }
	}
	KREV(hjem == bygder * 101, "ikke samme vei hjem"); printf("  %d bygder. På dypt vann: %d før og %d nå. %d går over et vadested. Lengste omvei %.2f ganger så langt, og den tyngste veien tok %.1f ms\n", bygder, foer, naa, vad, lengst, ms); KREV(bygder >= 50 && foer >= 15 && vad >= 10, "for få elver i prøven");
}

// På skjermen går de også utenom trær, stein og hus, og helst på stier. Reglene bruker fortsatt bare Underveis
static void Utenom()
{
	int bygder = 0; long long skritt = 0, foer = 0, naa = 0; double ms = 0, fortest = 0, lengstborte = 0;
	for (uint32_t fro = 1; fro <= 40; ++fro)
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); Juks::Avdekk(g, b.x, b.y, 90); const int by = Juks::Besok(g, nabo::Aerend::Handel, 6, true); if (by < 0) continue; ++bygder;
		const std::string lagret = g.Lagre(); const nabo::Flokk& f = g.utland.flokker.back(); const nabo::Bygda vi = g.Vi(); const int hx = g.HjorneX(), hy = g.HjorneY(), dager = f.framme - f.gikk; const double langt = std::hypot(g.utland.byer[size_t(by)].x - vi.x, g.utland.byer[size_t(by)].y - vi.y); const int steg = int(langt * 8); Punkt sist; bool har = false;
		for (int i = 0; i <= steg; ++i)
		{
			const double dogn = double(i) / steg * dager; const Punkt u = g.Underveis(f, vi, dogn); if (std::hypot(u.x + hx - b.x, u.y + hy - b.y) > 80 || std::hypot(u.x - vi.x, u.y - vi.y) < 4) { har = false; continue; }
			const auto start = std::chrono::steady_clock::now(); const Punkt p = g.Utenom(f, vi, dogn); ms = std::max(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
			++skritt; foer += g.Grunnen(Hel(u.x) + hx, Hel(u.y) + hy) == ferdsel::Grunn::Stengt; naa += g.Grunnen(Hel(p.x) + hx, Hel(p.y) + hy) == ferdsel::Grunn::Stengt; KREV(!g.Vann(Hel(p.x) + hx, Hel(p.y) + hy), hvor + ": på vannet for å komme utenom et tre"); lengstborte = std::max(lengstborte, std::hypot(p.x - u.x, p.y - u.y));
			if (har) fortest = std::max(fortest, std::hypot(p.x - sist.x, p.y - sist.y) * steg / langt); sist = p; har = true;
		}
		KREV(g.Lagre() == lagret, hvor + ": det skjermen spør om, endret bygda");
	}
	printf("  utenom trær i %d bygder: %.1f %% av skrittene i et tre eller en stein før, %.2f %% nå. Høyst %.1f ruter fra den rette veien, og %.2f ganger så fort. Det tyngste stykket tok %.1f ms\n", bygder, 100.0 * foer / skritt, 100.0 * naa / skritt, lengstborte, fortest, ms);
	KREV(foer * 20 > skritt && naa * 100 < skritt, "de går fortsatt gjennom trær"); KREV(fortest < 2.5, "de løper eller hopper");
}

int main() { Kart1(); Handelsfolk(); Utenom(); printf("ferdsel: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
