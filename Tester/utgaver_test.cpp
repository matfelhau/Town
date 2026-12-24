// Prøver at lagringer fra ferdige utgaver åpnes og spilles videre, med hele filen: hodet, bygda og statistikken.
// Uten argument prøves Tester/utgaver. Med mapper prøves alt i dem, for eksempel kopier av ekte lagringer: utgaver_test Saved/Ekte/kopi. Filene blir bare lest.
#include "../Source/Gardsspill/Kjerne/Arkiv.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
using namespace gard;
namespace fs = std::filesystem;

static void Krev(bool ok, const std::string& hva) { if (!ok) throw std::runtime_error(hva); }

static void Hel(const Bygd& g, const std::string& naar)
{
	for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, naar + ": en vare forsvant eller ble doblet");
	std::set<int> id; for (const Folk& f : g.folk) Krev(id.insert(f.id).second && !f.navn.empty() && !f.figur.empty() && f.x >= 0 && f.y >= 0 && f.x < g.B && f.y < g.H, naar + ": noe er galt med " + f.navn);
	for (const auto& [n, t] : g.ting) Krev(n == t.id && std::all_of(t.varer, t.varer + VARER, [](int v) { return v >= 0; }), naar + ": noe er galt med en ting");
}

static void Prov(const fs::path& sti)
{
	std::ifstream inn(sti, std::ios::binary); std::string s((std::istreambuf_iterator<char>(inn)), {}); arkiv::Fil fil; const bool hode = s.starts_with("TOWNSAVE");
	if (hode) { Krev(arkiv::Pakkut(s, fil) == arkiv::Svar::Hel, "filen er ikke hel"); s = fil.deler["bygd"]; }
	Bygd g; Krev(g.Last(s), "bygda kan ikke åpnes"); const std::string merke = s.substr(0, s.find(' ')); const int dag = g.Dag(), folk = int(g.folk.size()), tikk = g.tikk; Hel(g, "etter åpning");
	if (hode) Krev(fil.hode.dag == dag && fil.hode.aar == g.Aar() && fil.hode.tid == int(g.Tid()) && fil.hode.folk == folk + g.Ute(), "bygda er ikke den som står i listen over lagringer");
	if (g.B >= 1968) Krev(!g.utland.byer.empty(), "bygda fikk ingen andre byer"); // eldre lagringer får dem når de åpnes
	if (const auto t = fil.deler.find("tall"); t != fil.deler.end()) { gard::stat::Statistikk q; Krev(q.Last(t->second, g, g.teller), "statistikken kan ikke leses"); }

	// lagret på nytt i dag er det den samme bygda, og den går likt videre
	const std::string ny = g.Lagre(); Bygd to; Krev(to.Last(ny) && to.Lagre() == ny, "lagring og lasting endrer bygda");
	for (int i = 0; i < DOGN / 2; ++i) { g.Tikk(); to.Tikk(); }
	Krev(g.Lagre() == to.Lagre(), "bygda går ikke likt videre etter en ny lagring");
	for (int i = 0; i < 4 * DOGN; ++i) { g.Tikk(); if (i % (DOGN / 4) == 0) Hel(g, "dag " + std::to_string(g.Dag())); }
	Krev(g.tikk == tikk + 4 * DOGN + DOGN / 2, "tiden gikk ikke riktig"); Krev(to.Last(g.Lagre()), "bygda kan ikke åpnes igjen etter fire dager");
	printf("%s: %s, dag %d, %d folk, %d byer. Fire dager senere: %d folk\n", sti.filename().string().c_str(), merke.c_str(), dag, folk, int(g.utland.byer.size()), int(g.folk.size()) + g.Ute());
}

int main(int n, char** arg)
{
	std::vector<fs::path> alle; int feil = 0;
	for (int i = n > 1 ? 1 : 0; i < n; ++i) for (const auto& f : fs::directory_iterator(i ? fs::path(arg[i]) : fs::path("Tester/utgaver")))
	{
		char start[8] = {}; std::ifstream(f.path(), std::ios::binary).read(start, 8); const std::string s(start, 8); if (s == "TOWNSAVE" || s.starts_with("GARD")) alle.push_back(f.path());
	}
	std::sort(alle.begin(), alle.end()); if (alle.empty()) { printf("  FEIL: fant ingen lagringer\n"); return 1; }
	for (const fs::path& f : alle) try { Prov(f); } catch (const std::exception& e) { printf("  FEIL: %s: %s\n", f.filename().string().c_str(), e.what()); ++feil; }
	printf("%d lagringer, %d feil\n", int(alle.size()), feil); return feil ? 1 : 0;
}
