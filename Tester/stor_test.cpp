// Prøver den store verdenen på 16384 x 16384 ruter: den skal spille nøyaktig som en liten ramme, også helt ute ved kanten, og bare koste det som er utforsket.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const Ting& Baalet(const Bygd& g) { return g.ting.at(g.Alle(Slag::Baal)[0]); }

static void Regnskap(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.vare == v) n += f.antall; KREV(n == g.laget[v] - g.brukt[v], hvor + ": varer er borte eller doblet"); }
}

// Samme frø i liten og stor ramme: folk skal gjøre akkurat det samme
static void Likt(uint32_t fro)
{
	const std::string hvor = "likt " + std::to_string(fro); Bygd a, b; a.NyVerden(fro, 41); b.NyVerden(fro, Bygd::STOR); KREV(a.Sett() == b.Sett() && b.Sett() > 0 && b.Sett() < 5000, hvor + ": feil antall sette ruter"); const int dx = Baalet(b).x - Baalet(a).x, dy = Baalet(b).y - Baalet(a).y;
	KREV(b.B == 16384 && b.H == 16384 && a.ting.size() == b.ting.size(), hvor + ": feil størrelse"); KREV(std::min(Baalet(b).x, b.B - Baalet(b).x) > 8000 && std::min(Baalet(b).y, b.H - Baalet(b).y) > 8000, hvor + ": starten er ikke i midten");
	const Jobb J[] = {Jobb::Utforsk, Jobb::Utforsk, Jobb::Hogg, Jobb::Fiske}; for (int i = 0; i < 4; ++i) { a.GiJobb(a.folk[size_t(i)].id, J[i]); b.GiJobb(b.folk[size_t(i)].id, J[i]); }
	int ulikt = 0; for (int t = 0; t < 3 * DOGN; ++t)
	{
		a.Tikk(); b.Tikk(); a.hendelser.clear(); b.hendelser.clear(); ulikt += a.folk.size() != b.folk.size() || a.ting.size() != b.ting.size(); for (size_t i = 0; i < std::min(a.folk.size(), b.folk.size()); ++i) { const Folk &p = a.folk[i], &q = b.folk[i]; ulikt += p.x + dx != q.x || p.y + dy != q.y || p.sult != q.sult || p.plan.jobb != q.plan.jobb || p.grunn != q.grunn; }
		if (t == DOGN) { const std::string s = b.Lagre(); Bygd c; KREV(c.Last(s) && c.Lagre() == s, hvor + ": lagringen endret bygda"); b = c; }
	}
	KREV(ulikt == 0, hvor + ": spiller annerledes i den store rammen, " + std::to_string(ulikt) + " ganger"); int galt = 0; for (int y = -200; y < 200; ++y) for (int x = -200; x < 200; ++x) { const int p = Baalet(a).x + x, q = Baalet(a).y + y; galt += a.Kjent(p, q) != b.Kjent(p + dx, q + dy) || a.Fri(p, q) != b.Fri(p + dx, q + dy) || a.Synlig(p, q) != b.Synlig(p + dx, q + dy); } KREV(galt == 0, hvor + ": landet er ulikt"); Regnskap(b, hvor);
}

// Hjørnene og kantene: alt kan sees, og ingen havner utenfor
static void Kanten(uint32_t fro)
{
	const std::string hvor = "kanten " + std::to_string(fro); Bygd g; g.NyVerden(fro, Bygd::STOR); int biomer = 0; uint32_t sett = 0;
	for (int y : {5, 8192, 16345}) for (int x : {5, 8192, 16360}) { if (x == 8192 && y == 8192) continue; Juks::Avdekk(g, x, y, 60); int n = 0, land = 0; for (int b = std::max(0, y - 50); b < std::min(g.H, y + 50); ++b) for (int a = std::max(0, x - 50); a < std::min(g.B, x + 50); ++a) { n += g.Kjent(a, b); land += g.Fri(a, b); if (g.Kjent(a, b)) sett |= 1u << int(g.BiomPaa(a, b)); } KREV(n > 1000 && land > 100, hvor + ": ikke noe land ved " + std::to_string(x) + ", " + std::to_string(y)); }
	for (int i = 0; i < ALLE_BIOMER; ++i) biomer += sett >> i & 1; KREV(biomer >= 2, hvor + ": bare ett biom langt ute");
	const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s, hvor + ": lagringen endret bygda"); for (int t = 0; t < 200; ++t) { g.Tikk(); k.Tikk(); } KREV(g.Lagre() == k.Lagre(), hvor + ": en lastet bygd spiller annerledes"); Regnskap(g, hvor);
}

static void Fart()
{
	const double a = Naa(); Bygd g; g.NyVerden(7, Bygd::STOR); const double start = Naa() - a; const Ting b = Baalet(g); for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) Juks::Avdekk(g, b.x + x * FELTB, b.y + y * FELTH, 30);
	const Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Utforsk, Jobb::Baer}; for (int i = 0; g.folk.size() < 30 && i < 90; ++i) Juks::NyVoksen(g, i % 2, false, b.x, b.y + 2); for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, J[i % 6]);
	double sum = 0, verst = 0; for (int t = 0; t < DOGN; ++t) { const double c = Naa(); g.Tikk(); const double d = Naa() - c; sum += d; verst = std::max(verst, d); g.hendelser.clear(); }
	double c = Naa(); const Bygd kopi = g; const double k = Naa() - c; c = Naa(); const std::string s = g.Lagre(); const double lagre = Naa() - c; c = Naa(); Bygd h; const bool ok = h.Last(s); const double laste = Naa() - c;
	printf("stor verden, 30 folk og 81 felt: starte %.0f ms, %.3f ms i snitt per tikk, %.1f på det verste, kopi %.1f ms, lagre %.0f ms, laste %.0f ms\n", start, sum / DOGN, verst, k, lagre, laste); KREV(ok && sum / DOGN < 3 && verst < 60, "fart: for tregt");
}

int main() { Fart(); for (uint32_t i = 1; i <= 8; ++i) Likt(i); for (uint32_t i = 1; i <= 6; ++i) Kanten(i); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil > 0; }
