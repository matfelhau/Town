// Prøver allierte som kommer og slåss sammen med bygda, se Hjelpere.h: hvem som sender, at de rekker fram, står med våre i slaget og går hjem, og at ingen forsvinner eller dobles. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Hjelpere.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <set>
using namespace gard; using allianse::Nytt; using nabo::Aerend; using nabo::Verden;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// 0 er alliert, 1 angriper, 2 er langt unna
static Verden Tre()
{
	Verden v; v.byer.resize(3); v.vet.resize(3); const char* navn[] = {"Oakrest", "Dunby", "Larkfield"};
	for (int i = 0; i < 3; ++i) { nabo::By& b = v.byer[size_t(i)]; b.navn = navn[i]; b.lever = b.kjenner = true; b.tillit = 50; b.x = 150 + i * 400; for (int j = 0; j < 20; ++j) b.folk.push_back({uint32_t(i + 1), j + 1, 30, Biom::Skog}); for (int j = 0; j < 3; ++j) if (j != i) b.naboer.push_back(j); v.vet[size_t(i)].dag = 1; v.vet[size_t(i)].lever = true; }
	nabo::Flokk f; f.id = v.nesteFlokk++; f.aerend = Aerend::Angrep; f.fra = 1; f.folk = 5; f.framme = 30; f.sett = true; v.flokker.push_back(f); return v;
}
static void Reglene()
{
	nabo::Bygda vi; vi.dag = 10; vi.voksne = 6; vi.folk = 8; vi.kart = true;
	const auto send = [&](auto endre, bool alliert = true) { Verden v = Tre(); allianse::Allianser a; if (alliert) allianse::Inngaa(a, v, 0, 1); endre(v); return hjelpere::Send(a, v, vi); }; const auto uten = [](Verden&) {};
	{ const auto l = send(uten); KREV(l.size() == 1 && l[0].slag == Nytt::Hjelper && l[0].by == 0 && l[0].annen == 1 && l[0].tall == 5, "en alliert sender hjelp"); const Verden v = Tre(); if (!l.empty()) { const std::string t = Tekst(v, l[0]); printf("  %s\n", t.c_str()); KREV(t == "5 fighters are on the way from Oakrest to help us against Dunby", t); } }
	KREV(send(uten, false).empty(), "ingen allianse, ingen hjelp"); KREV(send([](Verden& v) { v.flokker[0].sett = false; }).empty(), "ingen vet om angrepet"); KREV(send([](Verden& v) { v.flokker[0].framme = 10; }).empty(), "de rekker det ikke");
	KREV(send([](Verden& v) { v.byer[0].syk = 3; }).empty(), "de er syke"); KREV(send([](Verden& v) { v.byer[0].folk.resize(hjelpere::MINST - 1); }).empty(), "de er for få"); KREV(send([](Verden& v) { v.Venn(0, 1) = 80; }).empty(), "de slåss ikke mot vennene sine");
	KREV(send([](Verden& v) { nabo::Flokk f; f.id = 9; f.aerend = Aerend::Angrep; f.fra = 2; f.til = 0; f.framme = 12; v.flokker.push_back(f); }).empty(), "de har sin egen krig"); { const auto l = send([](Verden& v) { v.flokker[0].folk = 20; }); KREV(l.size() == 1 && l[0].tall == hjelpere::MEST, "aldri flere enn dette"); }
	{ // den som ikke er nabo av dem som angriper, må få bud først
		Verden v = Tre(); const int vei = nabo::Reise(v, 0, nabo::VI, vi); const auto rekker = [&](int frist, bool nabo_) { return !send([&](Verden& w) { w.flokker[0].framme = 10 + frist; if (!nabo_) w.byer[1].naboer.clear(); }).empty(); }; KREV(rekker(vei, true) && !rekker(vei, false) && !rekker(2 * vei - 1, false) && rekker(2 * vei, false), "bare de som rekker fram");
	}
	{ Verden v = Tre(); allianse::Allianser a; allianse::Inngaa(a, v, 0, 1); KREV(hjelpere::Send(a, v, vi).size() == 1 && hjelpere::Send(a, v, vi).empty(), "bare én gang"); KREV(v.byer[0].Folk() == 15 && v.byer[0].ute == 5 && v.flokker.back().hvem.size() == 5, "de er borte fra byen sin"); int by = -1; const int nr = hjelpere::Nummer(v.flokker.back().id, 2); KREV(hjelpere::Hvem(v, nr, &by) == &v.flokker.back().hvem[2] && by == 0 && !hjelpere::Hvem(v, 7) && !hjelpere::Hvem(v, nr + 10), "numrene"); }
}

static Bygd Bygda(uint32_t fro)
{
	Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0);
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 16 && n < 4; ++r) for (int x = -r; x <= r && n < 4; x += 6) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0) ++n;
	for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 90); return g;
}
static size_t Alle(const Verden& v, int by) { size_t n = v.byer[size_t(by)].folk.size(); for (const auto& f : v.flokker) if (f.fra == by) n += f.hvem.size(); return n; }
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, hvor + ": en vare forsvant eller ble doblet"); }

int main()
{
	Reglene();
	int slag[2] = {}, vunnet[2] = {}, vaare[2] = {}, falt = 0, kom = 0;
	for (uint32_t fro = 1; fro <= 16; ++fro) for (const bool med : {false, true})
	{
		const std::string hvor = "bygd " + std::to_string(fro) + (med ? " med hjelp" : " alene"); Bygd g = Bygda(fro); while (g.tikk % DOGN != DOGN - 30) g.Tikk();
		const int fiende = Juks::Angrep(g, fro % 2 ? 8 : 13, true); if (fiende < 0) continue; Verden& v = g.utland; v.flokker.back().framme += 4;
		int by = -1; for (int i = 0; i < int(v.byer.size()); ++i) if (i != fiende && v.byer[size_t(i)].lever && v.byer[size_t(i)].Voksne() >= 14 && (by < 0 || nabo::Reise(v, i, nabo::VI, g.Vi()) < nabo::Reise(v, by, nabo::VI, g.Vi()))) by = i;
		if (by < 0 || nabo::Reise(v, by, nabo::VI, g.Vi()) > 2) continue; { nabo::By& b = v.byer[size_t(by)]; b.tillit = 90; b.syk = b.sult = 0; b.lager[nabo::Mat] = 600; v.Venn(by, fiende) = -30; } if (med) allianse::Inngaa(g.allianser, v, by, g.Dag());
		const int ventet = g.Dag() + 7; while (!g.strid.flokk && g.Dag() < ventet) { g.Tikk(); if (g.tikk % DOGN == 0) for (const Vare w : {VED, KAAL, FISK}) Juks::Gi(g, w, 20); } KREV(g.strid.flokk, hvor + ": ingen angrep"); if (!g.strid.flokk) continue;
		std::set<int> deres; for (const auto& k : g.strid.slag.folk) if (k.id >= herjing::GJEST) { KREV(!k.angriper && hjelpere::Hvem(v, k.id) && deres.insert(k.id).second, hvor + ": hvem er dette?"); } KREV(med ? !deres.empty() : deres.empty(), hvor + ": feil antall hjelpere"); kom += int(deres.size());
		const size_t foer = Alle(v, by), graver = g.graver.size(), folk = g.folk.size() + size_t(g.Ute()); const int start = g.tikk; int brukt = 0; ++slag[med]; Bygd to; bool har = false; g.bynytt.clear();
		while (g.strid.flokk && g.tikk < start + DOGN) { g.Tikk(); ++brukt; if (har) to.Tikk(); if (brukt == 120 && g.strid.flokk) { const std::string l = g.Lagre(); har = to.Last(l); KREV(har && to.Lagre() == l, hvor + ": en lagring midt i slaget er ikke lik"); } }
		KREV(!g.strid.flokk, hvor + ": slaget ble ikke ferdig"); Regnskap(g, hvor); if (har) KREV(to.Lagre() == g.Lagre(), hvor + ": et lagret slag går ikke likt videre");
		const size_t doede = foer - Alle(v, by); size_t meldt = 0; for (const auto& l : g.bynytt) if (l.ord.find("died defending our town") != std::string::npos) { if (!meldt++ && !falt) printf("  %s\n", l.ord.c_str()); } KREV(meldt == doede && doede <= deres.size(), hvor + ": de falne derfra blir meldt"); falt += int(doede);
		KREV(g.folk.size() + size_t(g.Ute()) + g.graver.size() - graver == folk, hvor + ": noen av våre forsvant"); int voksne = 0; for (const Folk& f : g.folk) voksne += !f.barn; KREV(voksne >= 2, hvor + ": to av våre overlever alltid, hjelpere teller ikke"); vunnet[med] += g.teller.vunnet > 0; vaare[med] += int(g.graver.size() - graver);
		// og så går de hjem
		for (int d = 0; d < 6; ++d) { for (int i = 0; i < DOGN; ++i) g.Tikk(); for (const Vare w : {VED, KAAL, FISK}) Juks::Gi(g, w, 20); } bool her = false; for (const auto& f : v.flokker) her |= f.aerend == Aerend::Vern && f.til == nabo::VI && !f.hjem; KREV(!her, hvor + ": de går hjem når det er over"); KREV(v.byer[size_t(by)].ute >= 0, hvor + ": folk ute"); const std::string l = g.Lagre(); Bygd e; KREV(e.Last(l) && e.Lagre() == l, hvor + ": lagringen etterpå");
	}
	printf("  alene: %d av %d slått tilbake, %d av våre falt. Med allierte: %d av %d, %d av våre og %d av %d hjelpere falt\n", vunnet[0], slag[0], vaare[0], vunnet[1], slag[1], vaare[1], falt, kom);
	KREV(slag[1] >= 6 && slag[0] == slag[1] && vunnet[1] > vunnet[0] && falt > 0, "hjelpen skal bety noe");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
