// Prøver angrep på kartet: at varer og folk stemmer hele veien, at barn aldri blir skadet, at alle slag tar slutt, at lagring midt i slaget går likt videre, og at vakter, mur og ordre betyr noe.
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
using namespace gard::herjing;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

struct Oppsett { int angripere = 8, vakter = 0, voksne = 12, hus = 5, utstyr = 100, slukk = 100, minst = 2, ovd = 0; int grusom = 60; bool skaan = false; bool mur = false, varslet = false; Ordre ordre = Ordre::Selv; };
static uint32_t rng = 1; static int Slump(int n) { rng = rng * 1664525u + 1013904223u; return int((rng >> 8) % uint32_t(n)); }

// En liten bygd midt på kartet, med åtte som ikke er voksne, og fienden i nordkanten
static Slag Bygda(uint32_t fro, const Oppsett& o)
{
	rng = fro * 77 + 5; Slag s = NyttSlag(80, 60, fro); int id = 0;
	for (int i = 0; i < 160; ++i) { const int x = Slump(80), y = Slump(60); if ((x < 20 || x > 58 || y < 14 || y > 46) && y > 2) s.flate[size_t(y) * 80 + x] = Flate::Stengt; } // skog rundt
	for (int i = 0; i < o.hus; ++i) { Hus h; h.id = 100 + i; h.x = 27 + i % 3 * 9; h.y = 20 + i / 3 * 9; h.b = 5; h.h = 4; s.hus.push_back(h); }
	Lager l; l.id = 200; l.x = 38; l.y = 40; l.b = 4; l.h = 3; l.gods[0] = 200; l.gods[1] = 100; l.gods[2] = 30; s.lager.push_back(l);
	if (o.mur) { for (int x = 20; x < 60; ++x) { Mur(s, x, 14, x == 40); Mur(s, x, 47, false); } for (int y = 15; y < 47; ++y) { Mur(s, 20, y, false); Mur(s, 59, y, false); } }
	const auto ny = [&](Rolle r, bool fiende, int x, int y) { Kar k; k.id = ++id; k.rolle = r; k.angriper = fiende; k.x = x; k.y = y; k.mot = fiende ? 70 : 10 + Slump(85); k.grusom = fiende ? Slump(o.grusom + 1) : 0; k.hjem = o.hus ? 100 + id % o.hus : -1; k.styrke = r == Rolle::Vakt || fiende ? o.utstyr : 80; s.folk.push_back(k); };
	for (int i = 0; i < o.voksne; ++i) ny(i < o.vakter ? Rolle::Vakt : Rolle::Voksen, false, 24 + i * 7 % 30, 33 + i % 5);
	for (int i = 0; i < 8; ++i) ny(i < 6 ? Rolle::Barn : Rolle::Gammel, false, 26 + i * 3, 38);
	for (int i = 0; i < o.angripere; ++i) ny(Rolle::Voksen, true, 36 + i % 10, i / 10);
	s.slukk = o.slukk; s.ovd = o.ovd; s.minst = o.minst; s.ordre = o.ordre; s.skaan = o.skaan; Start(s, o.varslet); return s;
}
static std::string Tatt(const Slag& s) { std::ostringstream o; Skriv(o, s); return o.str(); }
static void Regnskap(const Slag& s, const int start[SLAG], const std::string& hvor)
{
	int n[SLAG] = {}; for (const Kar& k : s.folk) for (int g = 0; g < SLAG; ++g) { n[g] += k.gods[g]; KREV(k.gods[g] >= 0, hvor + ": bærer mindre enn ingenting"); } for (const Lager& l : s.lager) for (int g = 0; g < SLAG; ++g) n[g] += l.gods[g]; for (const Haug& h : s.hauger) for (int g = 0; g < SLAG; ++g) n[g] += h.gods[g];
	KREV(std::equal(n, n + SLAG, start), hvor + ": varene stemmer ikke");
	for (const Kar& k : s.folk) { KREV(s.Inne(k.x, k.y), hvor + ": noen står utenfor kartet"); KREV(k.stand != Stand::Oppe || s.flate[size_t(k.y) * s.B + k.x] != Flate::Stengt, hvor + ": noen står inne i et hus eller et tre"); if (!k.angriper && k.rolle > Rolle::Voksen) { if (s.skaan || s.ordre == Ordre::GiOpp) KREV(k.liv == 100, hvor + ": et barn eller en gammel er skadet, enda de skulle spares"); KREV(k.gjor != Gjor::Slaass && k.gjor != Gjor::Slukker, hvor + ": et barn eller en gammel slåss"); } }
}

struct Snitt { double doedeB = 0, doedeA = 0, brent = 0, tatt = 0, vant = 0, tid = 0, fanger = 0, smaa = 0, hjem = 0; };
static Snitt Mange(const Oppsett& o, const char* navn, int n = std::getenv("GARD_ALLE_FRO") ? 150 : 100)
{
	Snitt r; int lengst = 0; for (int f = 1; f <= n; ++f)
	{
		Slag s = Bygda(uint32_t(f), o); const int start[SLAG] = {200, 100, 30}; while (!s.ferdig && s.tikk < 20000) { Tikk(s); if (s.tikk % 97 == 0) Regnskap(s, start, navn); } if (!s.ferdig && getenv("VIS")) for (const Kar& k : s.folk) if (k.stand == Stand::Oppe) printf("%d frø %d a%d (%d,%d) %s vil %d liv %d bane %d vent %d tid %d baerer %d snur %d\n", k.id, f, k.angriper, k.x, k.y, Tekst(k.gjor), k.vil, k.liv, int(k.bane.size()), k.vent, k.tid, k.Baerer(), s.snur); KREV(s.ferdig, std::string(navn) + ": slaget tar aldri slutt"); Regnskap(s, start, navn); lengst = std::max(lengst, s.tikk);
		const Utfall u = Resultat(s); r.doedeB += double(u.doedeB.size()); r.doedeA += double(u.doedeA.size()); r.brent += double(u.brent.size()); for (int g : u.stjaalet) r.tatt += g; r.vant += u.vant; r.tid += s.tikk; r.fanger += double(u.fanger.size()); int smaa = 0; for (const Drap& d : u.drap) { smaa += d.uskyldig; const Kar* a = nullptr; for (const Kar& k : s.folk) if (k.id == d.av) a = &k; KREV(a && a->angriper != d.angriper, std::string(navn) + ": hvem gjorde det?"); } r.smaa += smaa; for (const Kar& k : s.folk) r.hjem += k.angriper && k.nekter; KREV(u.drap.size() == u.doedeA.size() + u.doedeB.size(), "alle døde skal gjøres rede for");
		KREV(o.voksne + smaa - int(u.doedeB.size()) >= o.minst, std::string(navn) + ": bygda døde ut");
	}
	for (double* d : {&r.doedeB, &r.doedeA, &r.brent, &r.tatt, &r.vant, &r.tid, &r.fanger, &r.smaa, &r.hjem}) *d /= n;
	printf("  %-26s døde: %.1f av bygda (%.2f barn og gamle), %.1f av dem, %.1f fanget. Brent %.1f hus. Tok %5.1f varer. Fikk noe i %3.0f %%. Varte %4.0f sekunder, lengst %d\n", navn, r.doedeB, r.smaa, r.doedeA, r.fanger, r.brent, r.tatt, r.vant * 100, r.tid / 10, lengst / 10); return r;
}

int main()
{
	const Snitt uten = Mange({}, "uten vakter"), varslet = Mange({.varslet = true}, "uten vakter, varslet"), vakt = Mange({.vakter = 4, .varslet = true}, "4 vakter"), mur = Mange({.vakter = 4, .mur = true, .varslet = true}, "4 vakter og mur"), stor = Mange({.angripere = 16}, "16 mot 12, uten vakter");
	const Snitt gi = Mange({.varslet = true, .ordre = Ordre::GiOpp}, "gir fra seg maten"), gjem = Mange({.varslet = true, .ordre = Ordre::Gjem}, "gjemmer seg"), kjemp = Mange({.varslet = true, .ordre = Ordre::Kjemp}, "alle kjemper"), slukk = Mange({.varslet = true, .ordre = Ordre::Slukk}, "redder husene"), ovd = Mange({.slukk = 200, .varslet = true}, "øvd, og brønn i nærheten");
	KREV(vakt.tatt < varslet.tatt && vakt.vant < varslet.vant, "vakter skal hjelpe"); const Snitt mange = Mange({.angripere = 16, .vakter = 4, .varslet = true}, "16 mot 4 vakter", 400), bakmur = Mange({.angripere = 16, .vakter = 4, .mur = true, .varslet = true}, "16 mot 4 vakter og mur", 400); KREV(mur.tatt <= vakt.tatt && bakmur.tatt < mange.tatt, "mur skal hjelpe"); KREV(stor.doedeB > uten.doedeB && stor.tatt > uten.tatt, "flere angripere skal være verre");
	KREV(gi.doedeB < 0.2 && gi.brent < 0.2 && gi.tatt > uten.tatt, "den som gir opp, mister maten, men ikke liv eller hus"); KREV(gjem.brent > slukk.brent, "hus brenner når ingen slukker"); KREV(ovd.brent <= varslet.brent, "øvelse og brønn skal hjelpe"); KREV(uten.doedeB > 0.3 && uten.brent > 0.1, "et angrep skal koste"); KREV(kjemp.doedeA > varslet.doedeA, "flere angripere skal falle når alle kjemper");
	Mange({.angripere = 30, .voksne = 3, .hus = 1}, "nesten ingen igjen", 60); Mange({.angripere = 5, .hus = 0}, "ingen hus", 60); Mange({.angripere = 1, .vakter = 6}, "en alene", 60); Mange({.angripere = 30, .voksne = 2, .minst = 0}, "ingen vern", 60);
	const Snitt spart = Mange({.angripere = 16, .skaan = true}, "16 som sparer de svake"), grusom = Mange({.angripere = 16, .grusom = 100}, "16 grusomme"); printf("  gikk hjem fordi de ikke ville være med: %.1f av 16\n", stor.hjem);
	const Snitt lett = Mange({.angripere = 16, .ovd = 100, .grusom = 100, .varslet = true}, "barna har øvd", 600), tungt = Mange({.angripere = 16, .grusom = 100, .varslet = true}, "barna har ikke øvd", 600); KREV(lett.smaa <= tungt.smaa, "øvelse skal ikke gjøre det farligere for barna");
	// valgene skal være ekte: å be alle slåss berger maten, men koster liv, og et varsel hjelper begge deler
	for (const int v : {8, 12}) { const Oppsett o{.angripere = v * 2 / 3, .voksne = v, .hus = v / 3}; Oppsett ordre = o, vars = o; ordre.ordre = Ordre::Kjemp; vars.varslet = true; const Snitt selv = Mange(o, "velger selv", 600), alle = Mange(ordre, "alle må slåss", 600), beredt = Mange(vars, "varslet", 600); KREV(alle.tatt < selv.tatt && alle.doedeB > selv.doedeB, "kjemp skal berge maten, men koste liv"); KREV(beredt.tatt < selv.tatt && beredt.vant < selv.vant && beredt.doedeB < selv.doedeB, "et varsel skal hjelpe"); }
	KREV(spart.smaa == 0 && stor.smaa > 0.05 && stor.smaa < 2 && grusom.smaa > stor.smaa, "barn og gamle kan rammes, men de fleste blir berget"); KREV(vakt.smaa < 0.15 && stor.hjem > 0.05, "vakter beskytter, og noen nekter");
	// lagring midt i slaget, og samme slag hver gang
	for (uint32_t f = 1; f <= 12; ++f)
	{
		Slag a = Bygda(f, {.angripere = 10, .vakter = 2, .mur = f % 2 == 0}), b = Bygda(f, {.angripere = 10, .vakter = 2, .mur = f % 2 == 0}); for (int t = 0; t < 4000 && !a.ferdig; ++t) { if (t % 211 == 0) { const auto lagret = Tatt(b); std::istringstream i(lagret); Slag c; KREV(Les(i, c), "skal kunne lastes"); KREV(Tatt(c) == lagret, "lastet er ikke likt"); b = c; } Tikk(a); Tikk(b); } KREV(Tatt(a) == Tatt(b), "skal gå likt videre etter lasting");
		if (f == 1) { const std::string hel = Tatt(a); Slag w; for (size_t n = 0; n + 2 < hel.size(); n += 61) { std::istringstream i(hel.substr(0, n)); KREV(!Les(i, w) && w.folk.empty(), "en halv fil skal avvises"); } }
	}
	// farten med mange på et stort utsnitt
	{ Slag s = Bygda(3, {.angripere = 40, .vakter = 10, .voksne = 60, .hus = 9, .mur = true}); double verst = 0, sum = 0; int n = 0; while (!s.ferdig && n < 20000) { const auto t = std::chrono::steady_clock::now(); Tikk(s); const double d = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); verst = std::max(verst, d); sum += d; ++n; } printf("  40 mot 60: %.3f ms per tikk i snitt, %.2f på det verste\n", sum / n, verst); KREV(sum / n < 5, "for tregt"); }
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
