// Kallenavnet til byen: først reglene alene, så i en bygd over flere år.
//   g++ -std=c++20 -O2 -pthread Tester/kallenavn_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/kallenavn && /tmp/kallenavn
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <random>
#include <sstream>
#include <string>
using namespace gard; using namespace gard::kallenavn;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static Dagen Vanlig(int folk = 30, long long varer = 6000) { Dagen d; d.vi = {folk, varer}; d.andre = {{30, 6000}, {25, 5000}, {40, 8000}}; d.kjent = true; return d; }
static int Dager(Tilstand& t, Dagen& d, int n) { int byttet = 0; while (n--) { ++d.dag; byttet += Morgen(t, d); std::stringstream f; Skriv(f, t); Tilstand k; Krev(Les(f, k) && k == t, "lagringen"); t = k; } return byttet; }

static void Reglene()
{
	{ Tilstand t; Dagen d = Vanlig(); d.vold = 1; Dager(t, d, 1); for (int i = 0; i < 80; ++i) { d.vold += i % 10 == 0; Dager(t, d, 1); } Krev(t.kjent == Ry::Ingen && !*Linje(t.kjent) && Navn("Oakrest", t.kjent) == "Oakrest", "en helt vanlig by fikk et navn"); }
	{ Tilstand t; Dagen d = Vanlig(60, 12000); Krev(Dager(t, d, 3) == 0 && Dager(t, d, 1) == 1 && t.kjent == Ry::Storst && t.siden == 4 && Navn("Oakrest", t.kjent) == "Oakrest the Great", "størst etter fire morgener");
	  d.vi = {30, 30000}; Krev(Dager(t, d, 11) == 0 && t.kjent == Ry::Storst, "skiftet før det var gått et år"); Krev(Dager(t, d, 1) == 1 && t.kjent == Ry::Rikest, "ble ikke rikest etter et år"); }
	{ Tilstand t; Dagen d = Vanlig(60, 12000); Dager(t, d, 4); d.vi = {36, 7200}; Dager(t, d, 14); Krev(t.kjent == Ry::Storst, "navnet hang ikke ved"); d.vi = {30, 6000}; Dager(t, d, 5); Krev(t.kjent == Ry::Ingen, "navnet ble aldri glemt"); }
	{ Tilstand t; Dagen d = Vanlig(); Dager(t, d, 36); Krev(t.kjent == Ry::Ingen, "trygg for fort"); Dager(t, d, 6); Krev(t.kjent == Ry::Tryggest, "tre år uten vold er trygt"); d.vold = 1; Dager(t, d, 1); Krev(t.trygg == d.dag, "volden ble ikke talt"); Dager(t, d, 16); Krev(t.kjent != Ry::Tryggest, "trygg etter et drap"); }
	{ Tilstand t; Dagen d = Vanlig(); Dager(t, d, 3); d.seire = 2; d.fiender = 14; Dager(t, d, 5); Krev(t.kjent == Ry::Fryktet && Maal(t, d, Ry::Fryktet) > 150, "to seire skremmer ingen"); Dager(t, d, 200); Krev(t.kjent != Ry::Fryktet && t.skrekk == 0, "frykten går aldri over"); }
	{ Tilstand t; Dagen d = Vanlig(100, 90000); d.kjent = false; Dager(t, d, 60); Krev(t.kjent == Ry::Ingen, "kjent uten at noen vet om dem"); d.kjent = true; d.vi.folk = 7; Tilstand u; Dager(u, d, 60); Krev(u.kjent == Ry::Ingen, "en leir på sju fikk et navn"); d.andre.clear(); d.vi.folk = 50; Krev(Maal(t, d, Ry::Storst) == 0 && Maal(t, d, Ry::Rikest) == 0, "størst uten noen å måle seg mot"); }
	// når den siste som kjente byen er borte, glemmes navnet, men først etter et år. En ny nabo som ikke vet om byen, gir det ikke tilbake
	for (const bool nabo : {false, true}) { Tilstand t; Dagen d = Vanlig(); Dager(t, d, 42); Krev(t.kjent == Ry::Tryggest, "trygg før naboene ble borte"); const int fra = t.siden; if (!nabo) d.andre.clear(); d.kjent = false; Dager(t, d, fra + person::AAR - 1 - d.dag); Krev(t.kjent == Ry::Tryggest, "navnet ble glemt før det var gått et år"); Dager(t, d, 1); Krev(t.kjent == Ry::Ingen, "ingen vet om byen, men navnet henger ved"); Dager(t, d, 60); Krev(t.kjent == Ry::Ingen, "navnet kom tilbake uten at noen vet om byen"); d = [&] { Dagen n = Vanlig(); n.dag = d.dag; return n; }(); Dager(t, d, 4); Krev(t.kjent == Ry::Tryggest, "en nabo som vet om byen, gir den navnet igjen"); }
	// tall som svinger rundt grensen, gir høyst ett skifte i året
	for (int fro = 1; fro <= 200; ++fro) { std::mt19937 r{unsigned(fro)}; Tilstand t; Dagen d = Vanlig(); int sist = -1000; for (int i = 0; i < 240; ++i) { d.vi = {35 + int(r() % 30), 7000 + long(r() % 12000)}; d.seire += r() % 60 == 0; d.fiender += r() % 30 == 0; d.vold += r() % 50 == 0; if (Dager(t, d, 1)) { Krev(d.dag - sist >= person::AAR || t.kjent != Ry::Ingen, "skiftet for ofte"); if (t.kjent != Ry::Ingen) { Krev(d.dag - sist >= person::AAR, "to navn på under et år"); sist = d.dag; } } } }
	for (int s = 1; s < int(Ry::Antall); ++s) Krev(*Linje(Ry(s)) && Navn("", Ry(s)).rfind("the ", 0) == 0, "tekstene");
	Tilstand t; for (const char* q : {"", "2 0 0 0 0 1 0 0 0 0 0", "1 5 0 0 0 1 0 0 0 0 0", "1 0 0 0 0 0 0 0 0 0 0", "1 0 0 9 0 1 0 0 0 0 0", "1 0 0 0 0 1 0 999 0 0 0", "1 0 0 0 0 1 0 0 -1 0 0", "1 0 0 0"}) { std::istringstream i(q); Krev(!Les(i, t) && t == Tilstand(), std::string("en skadd lagring ble lest: ") + q); }
}

/** Åtte år i to bygder. Navnet påvirker ingenting, og målene er i nærheten av en vanlig by. */
static void Bygda()
{
	for (int fro = 1; fro <= 2; ++fro)
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u, Bygd::STOR); Provespiller p; int byttet = 0; Ry sist = Ry::Ingen; std::string alt;
		for (int t = 0; t < 8 * person::AAR * DOGN; ++t)
		{
			p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); if (g.rykte.kjent != sist) { sist = g.rykte.kjent; ++byttet; alt += " dag " + std::to_string(g.Dag()) + ": " + Navn("Oakrest", sist) + "."; }
			if (t % (12 * DOGN) == 700) { const Dagen d = g.Ryktet(); printf("  verden %d dag %d: %d folk, %d byer, størst %d, tryggest %d, rikest %d, fryktet %d\n", fro, g.Dag(), d.vi.folk, int(d.andre.size()), Maal(g.rykte, d, Ry::Storst), Maal(g.rykte, d, Ry::Tryggest), Maal(g.rykte, d, Ry::Rikest), Maal(g.rykte, d, Ry::Fryktet)); Bygd k; const std::string s = g.Lagre(); Krev(k.Last(s) && k.Lagre() == s && k.rykte == g.rykte, "lagringen i bygda"); }
		}
		printf("  verden %d:%s\n", fro, alt.c_str()); Krev(byttet <= 8 && g.rykte.dag == g.Dag(), "skiftet navn for ofte, eller telte ikke");
	}
}

int main() { Reglene(); Bygda(); printf("KALLENAVN: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
