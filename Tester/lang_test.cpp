// Lar bygder gå i mange år, og måler alt som kan vokse: lagringen og hver del av den, graver, minner, saker, tiden per tikk, og om bygda dør ut, stopper opp eller går tom for partnere.
// lang_test <bygd> <år> <måte> [folk] [frø]. bygd er «ny», «dal» eller en lagring (den blir bare lest). måte: spill = den tenkte spilleren, rik = nok hus, mat og ved til så mange folk, alene = ingen styrer
#include "../Source/Gardsspill/Kjerne/Arkiv.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include "../Source/Gardsspill/Kjerne/Veitall.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <sstream>
using namespace gard;

static int feil = 0; static void Krev(bool b, const std::string& s) { if (!b && feil++ < 10) printf("  FEIL: %s\n", s.c_str()); }
static std::string Les(const char* sti) { std::ifstream i(sti, std::ios::binary); return std::string((std::istreambuf_iterator<char>(i)), {}); }

static std::map<std::string, int> Biter(const std::string& s) // hvor mange tegn hver navngitt del tar
{
	std::map<std::string, int> m; size_t p = s.find(" DEL "), forst = p; int sum = 0;
	while (p != std::string::npos) { std::istringstream i(s.substr(p + 5, 80)); std::string n; int v = 0; long long l = 0; i >> n >> v >> l; if (!i || l < 0 || l > (long long)s.size()) break; m[n] += int(l); sum += int(l); p = s.find(" DEL ", p + 5 + size_t(l)); }
	m["resten"] = int(s.size()) - sum; (void)forst; return m;
}

static void Forsyn(Bygd& g, int folk) // nok av alt, så det er folkene selv som setter grensen
{
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); const int maal = std::min(folk, int(g.folk.size()) + 10), lagre = 2 + folk / 10;
	const auto sett = [&](Slag s, int x, int y) { int br, h; Bygd::Storrelse(s, br, h); if (Juks::Sett(g, s, x, y) >= 0) return; bool natur = true; for (int j = -1; j <= h; ++j) for (int i = -1; i <= br; ++i) if (const Ting* t = g.Paa(x + i, y + j)) natur &= t->slag == Slag::Tre || t->slag == Slag::Berg || t->slag == Slag::Plante || t->slag == Slag::Spire; if (!natur) return; for (int j = -1; j <= h; ++j) for (int i = -1; i <= br; ++i) if (g.Paa(x + i, y + j)) Juks::Rydd(g, x + i, y + j); Juks::Sett(g, s, x, y); };
	for (int r = 5; r < 60 && (g.Sengene() < maal || int(g.Alle(Slag::Lager).size()) < lagre); r += 5) for (int x = -r; x <= r; x += 5) for (int y = -r; y <= r; y += 5) if (std::max(std::abs(x), std::abs(y)) == r) { if (int(g.Alle(Slag::Lager).size()) < std::min(lagre, 2 + int(g.Alle(Slag::Hus).size()) / 4)) sett(Slag::Lager, b.x + x, b.y + y); else if (g.Sengene() < maal) sett(Slag::Hus, b.x + x, b.y + y); }
	if (g.Mat() < 10 * g.MatPerDag()) Juks::Mat(g, 12); if (g.Antall(VED) < 6 * g.VedPerNatt()) Juks::Ved(g, 10); for (int id : std::vector<int>(g.Alle(Slag::Hus))) Juks::Slit(g, id, 0);
}

int main(int n, char** arg)
{
	if (n < 4) { printf("lang_test <ny|dal|fil> <år> <spill|rik|alene> [folk] [frø]\n"); return 1; }
	{ auto k = std::make_shared<katalog::Katalog>(); if (!k->Les(Les("Content/Bilder/folk.txt"))) { printf("fant ikke folk.txt. Kjør fra prosjektroten\n"); return 1; } Bygd::Deler = k; }
	const std::string hva = arg[1], maate = arg[3]; const int aar = atoi(arg[2]), folk = n > 4 ? atoi(arg[4]) : 0; const uint32_t fro = n > 5 ? uint32_t(atoi(arg[5])) : 1; Bygd g; gard::stat::Statistikk s; bool lest = false;
	if (hva == "ny") g.NyVerden(fro * 7919u, Bygd::STOR); else if (hva == "dal") g.NyDal(fro * 7919u);
	else { std::string t = Les(arg[1]); arkiv::Fil f; if (t.starts_with("TOWNSAVE")) { if (arkiv::Pakkut(t, f) != arkiv::Svar::Hel) { printf("filen er ikke hel\n"); return 1; } t = f.deler["bygd"]; } if (!g.Last(t)) { printf("kan ikke åpnes\n"); return 1; } if (f.deler.count("tall")) lest = s.Last(f.deler["tall"], g, g.teller); }
	if (!lest) s.Start(g, g.teller); if (maate == "rik") { Forsyn(g, folk); while (int(g.folk.size()) < std::min(folk * 2 / 3, 200) && Juks::NyVoksen(g, g.folk.size() % 2 == 0, false, g.folk[0].x, g.folk[0].y) >= 0) if (g.folk.size() % 10 == 0) Forsyn(g, folk); }
	printf("%s %s, frø %u: dag %d, %d folk, %d x %d\n", hva.substr(hva.find_last_of("/\\") + 1).c_str(), maate.c_str(), fro, g.Dag(), int(g.folk.size()), g.B, g.H);
	printf("år;folk;barn;gamle;par;ledige;uten mulig partner;senger;matdager;født;kom;dro;alder;sult;kulde;angrep;drap;feber;andre;graver;savnet;dratt;minner;hendt;gamle saker;dagbok;feider;byer;ting;kart;bygd kB;tall kB;us per tikk;verste ms;sultedøgn\n");
	Provespiller p; long long fodt = 0, kom = 0, dro = 0, dode[int(person::Dodsfall::Antall)] = {}, sult = 0; std::copy(std::begin(g.dode), std::end(g.dode), dode); std::string siste; std::map<std::string, int> foer = Biter(g.Lagre()); const auto forst = foer;
	for (int a = 0; a < aar; ++a)
	{
		double tid = 0, verst = 0; int tikk = 0; struct Treg { double ms; long long t; int folk; Veitall v; }; std::vector<Treg> trege; Veitall sum;
		for (int d = 0; d < 4 * tall::AARSDAGER; ++d) for (int i = 0; i < DOGN; ++i)
		{
			if (maate == "spill") p.Tikk(g, 300); if (maate == "rik" && g.tikk % DOGN == 60) Forsyn(g, folk);
			vt = {}; const auto t0 = std::chrono::steady_clock::now(); g.Tikk(); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); tid += ms; verst = std::max(verst, ms); ++tikk; trege.push_back({ms, g.tikk, int(g.folk.size()), vt}); if (trege.size() > 400) { std::partial_sort(trege.begin(), trege.begin() + 5, trege.end(), [](const Treg& x, const Treg& y) { return x.ms > y.ms; }); trege.resize(5); } sum.msOpp += vt.msOpp; sum.msOmr += vt.msOmr; sum.msRot += vt.msRot; sum.msLangs += vt.msLangs; sum.msUt += vt.msUt; sum.msInn += vt.msInn; sum.nOpp += vt.nOpp; sum.nOmr += vt.nOmr; sum.nRot += vt.nRot; sum.mange += vt.mange; sum.rotnei += vt.rotnei; sum.naer += vt.naer; sum.direkte += vt.direkte; sum.langs += vt.langs; sum.rot += vt.rot; sum.innover += vt.innover;
			for (const Hendelse& h : g.hendelser) fodt += h.slag == Hendelse::Fodt, kom += h.slag == Hendelse::Kom, dro += h.slag == Hendelse::Dro, sult += h.slag == Hendelse::Sulten; g.hendelser.clear(); g.bynytt.clear(); s.Folg(g, g.teller);
			if (g.folk.empty() && !g.Ute()) { printf("BYGDA DØDE UT år %d, dag %d\n", g.Aar(), g.Dag()); return 2; }
		}
		std::partial_sort(trege.begin(), trege.begin() + std::min<size_t>(5, trege.size()), trege.end(), [](const Treg& x, const Treg& y) { return x.ms > y.ms; }); trege.resize(std::min<size_t>(5, trege.size()));
		const auto Skriv = [&](const char* n, double ms, long long t, int f, const Veitall& v) { printf("  VEI %s %.1f ms, tikk %lld (kl %lld), %d folk | ut: mange %lld, rotnei %lld, naer %lld, direkte %lld (%.1f ms) | langs %lld ruter %lld søk (%.1f ms) | innover %lld (%.1f) | rot %d fulle %lld (%.1f ms) | omr %d (%.1f ms) | oppdater %d (%.1f ms) | vandre %lld\n", n, ms, t, t % DOGN, f, v.mange, v.rotnei, v.naer, v.direkte, v.msUt, v.langs, v.nLangs, v.msLangs, v.innover, v.msInn, v.nRot, v.rot, v.msRot, v.nOmr, v.msOmr, v.nOpp, v.msOpp, v.nVandre); };
		printf("  LAND %lld ruter sett\n", (long long)g.Sett()); Skriv("SUM", tid, g.tikk, int(g.folk.size()), sum); for (const Treg& x : trege) Skriv("TREG", x.ms, x.t, x.folk, x.v);
		for (int i = 0; i < 32; ++i) if (jt[i].n) printf("  JOBB %d: %lld let, %lld ruter, %.0f ms | tomt til slutt %lld (%lld ruter), noe fantes %lld, bare merket %lld, fikk noe %lld\n", i, jt[i].n, jt[i].ruter, jt[i].ms, jt[i].tomme, jt[i].ruterTomme, jt[i].finnes, jt[i].bare, jt[i].faa); for (auto& j : jt) j = {}; const char* hv[4] = {"fritid", "behov", "prat", "foran"}; for (int i = 0; i < 4; ++i) printf("  ANNET %s %lld ruter %.0f ms\n", hv[i], andre[i], andreMs[i]); for (int i = 0; i < 5; ++i) { andre[i] = 0; andreMs[i] = 0; } fflush(stdout);
		int barn = 0, gamle = 0, par = 0, ledige = 0, uten = 0; for (const Folk& f : g.folk) { barn += f.barn; gamle += f.gammel; par += f.partner >= 0; }
		for (const Folk& f : g.folk) if (!f.barn && !f.gammel && f.partner < 0) { ++ledige; if (ledige <= 40) { Bygd k = g; uten += Juks::FinnPartner(k, f.id) < 0; } }
		const std::string l = g.Lagre(), st = s.Lagre(); Bygd k; Krev(k.Last(l) && k.Lagre() == l, "lagringen endret bygda, år " + std::to_string(g.Aar())); for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, "regnskapet stemmer ikke, år " + std::to_string(g.Aar()));
		int minner = 0, feider = int(g.uvenner.feider.size()); for (const auto& [id, m] : g.minnebok.folk) minner += int(m.size()); long long dd[int(person::Dodsfall::Antall)], andre = 0; using D = person::Dodsfall; for (int i = 0; i < int(D::Antall); ++i) { dd[i] = g.dode[i] - dode[i]; andre += dd[i]; dode[i] = g.dode[i]; }
		const auto T = [&](D x) { andre -= dd[int(x)]; return int(dd[int(x)]); }; const int x[] = {T(D::Alder), T(D::Sult), T(D::Kulde), T(D::Angrep), T(D::Drap), T(D::Sykdom)};
		printf("%d;%d;%d;%d;%d;%d;%d;%d;%d;%lld;%lld;%lld;%d;%d;%d;%d;%d;%d;%lld;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%dx%d;%.0f;%.0f;%.1f;%.1f;%lld\n", a + 1, int(g.folk.size()) + g.Ute(), barn, gamle, par, ledige, uten, g.Sengene(), g.Mat() / std::max(1, g.MatPerDag()), fodt, kom, dro, x[0], x[1], x[2], x[3], x[4], x[5], andre,
			int(g.graver.size()), int(g.savnede.size()), int(g.dratt.size()), minner, int(g.minnebok.hendt.size()), int(g.uvenner.gamle.size()), int(g.dagbok.linjer.size()), feider, int(g.utland.byer.size()), int(g.ting.size()), g.B, g.H, double(l.size()) / 1024, double(st.size()) / 1024, tid * 1000 / tikk, verst, sult); fflush(stdout);
		fodt = kom = dro = sult = 0; siste = l;
	}
	const auto naa = Biter(siste); printf("Delene i lagringen, fra og til:"); for (const auto& [navn, b] : naa) if (b > 1500) printf(" %s %d>%d", navn.c_str(), forst.count(navn) ? forst.at(navn) : 0, b); printf("\nlang_test: %d feil\n", feil); return feil != 0;
}
