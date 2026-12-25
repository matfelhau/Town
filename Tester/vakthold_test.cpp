// Ulver, vakt, tårn og fakler i en hel bygd. Hvordan ulvene lusker og jages, prøves for seg i ulv_test.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <random>

using namespace gard;
using U = ulv::Hendelse;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil <= 30) printf("  FEIL: %s\n", hva.c_str()); }
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) { n[v] += t.varer[v]; Krev(t.varer[v] >= 0, hvor + ": negativt antall"); }
	for (auto& f : g.folk) { if (f.antall) n[f.vare] += f.antall; Krev(f.person.helse > 0 && f.person.helse <= 100, hvor + ": feil helse"); }
	for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke");
}
struct Teller { int n[int(U::Antall)] = {}; std::vector<std::string> sagt; bool hylBitt = true; /* hylet kom før hvert bitt */ void Les(Bygd& g) { for (auto& h : g.hendelser) if (h.slag == Hendelse::Ulver) { ++n[h.hva]; hylBitt &= h.hva != U::Bitt || n[U::Hyl]; if (!h.tekst.empty()) sagt.push_back(h.tekst); } g.hendelser.clear(); } };

// Bålet midt på kartet, et lager til siden i mørket, og noen folk. Dagen er den før natten som prøves
constexpr int LX = 30, LY = 16;
static Bygd Land(int folk = 6, bool vinter = false)
{
	Bygd g; g.Start(70, 50); g.NyTing(Slag::Baal, 40, 25); const int l = g.NyTing(Slag::Lager, LX, LY, 3, 2); g.GiVarer(l, KAAL, 140); g.GiVarer(l, VED, 140); for (int i = 0; i < folk; ++i) g.NyFolk("F" + std::to_string(i), 38 + i % 5, 27 + i / 5);
	g.tikk = (vinter ? 3 * AARSDAGER + 1 : 2 * AARSDAGER + 1) * DOGN + NATT - 5; g.fare = 1000; g.ulver.netter = 1; return g;
}
static int Lager(const Bygd& g) { return g.Alle(Slag::Lager)[0]; }
// Til ulvene kommer, og så til de er borte
static bool Natten(Bygd& g, Teller& t, const std::function<void()>& hver = nullptr)
{
	for (int forsok = 0; forsok < 30; ++forsok) { for (int i = 0; i < 10; ++i) { g.Tikk(); t.Les(g); if (g.ulver.ute) break; } if (g.ulver.ute) break; g.tikk = g.tikk / DOGN * DOGN + NATT - 5; }
	if (!g.ulver.ute) return false;
	Krev(t.n[U::Hyl] == t.n[U::Kommer], "natten: hylet skal komme sammen med ulvene, før noen kan bli bitt");
	for (int i = 0; i < DOGN && g.ulver.ute; ++i) { g.Tikk(); t.Les(g); if (hver) hver(); if (i % 11 == 0) Regnskap(g, "natten"); } Regnskap(g, "natten"); return !g.ulver.ute;
}

// Ulvene kommer oftere jo vanskeligere vinteren er, og aldri når de er slått av
static void Fare()
{
	int netter[3] = {}; for (int v = 0; v < 3; ++v) { Bygd g = Land(8, true); g.fare = 100; g.vanskelighet = Vanskelighet(v); for (int i = 0; i < 400; ++i) { g.tikk = (3 * AARSDAGER + 1) * DOGN + NATT - 5; g.ulver = {}; g.ulver.netter = 1; for (int k = 0; k < 10; ++k) g.Tikk(); netter[v] += g.ulver.ute; } }
	printf("  ulver av 400 netter: rolig %d, vanlig %d, hard %d\n", netter[0], netter[1], netter[2]); Krev(netter[0] > 40 && netter[0] < netter[1] && netter[1] < netter[2], "fare: følger ikke vanskeligheten");
	Bygd g = Land(8, true); g.vanskelighet = Vanskelighet::Hard; g.fare = 0; for (int i = 0; i < 40; ++i) { g.tikk = g.tikk / DOGN * DOGN + NATT - 5; for (int k = 0; k < 10; ++k) g.Tikk(); Krev(!g.ulver.ute, "fare: kom selv om de er slått av"); }
}

static void Netter()
{
	{ // mat i mørket blir tatt, og det føres i regnskapet
		Bygd g = Land(); Teller t; Krev(g.Utsatt() == std::vector<int>{Lager(g)}, "mørkt: lageret er utsatt"); const long long foer = g.brukt[KAAL]; Krev(Natten(g, t), "mørkt: ulvene kom ikke, eller ble igjen"); Krev(t.n[U::Tok] > 0 && t.n[U::Hyl] == 1 && g.brukt[KAAL] - foer >= ulv::TAR, "mørkt: maten ble ikke tatt"); Krev(t.n[U::Slutt] == 1 && !t.sagt.empty() && t.sagt.back().find("They took") != std::string::npos, "mørkt: rapporten mangler"); Krev(g.folk.size() == 6 && !t.n[U::Bitt], "mørkt: de som ligger ved bålet, er trygge");
	}
	{ // det de tar, sies bare én gang, i rapporten.
		const auto sagt = [](const Teller& t) { return std::count_if(t.sagt.begin(), t.sagt.end(), [](const std::string& s) { return s.find("food") != std::string::npos; }); };
		int flere = 0; for (int fro = 0; fro < 8; ++fro) { Bygd g = Land(8, true); for (int i = 0; i < fro; ++i) g.NyTing(Slag::Tre, 50 + i, 40); Teller t; if (!Natten(g, t) || !t.n[U::Tok]) continue; flere += t.n[U::Tok] > 1; Krev(sagt(t) == 1 && t.sagt.back().find("They took " + std::to_string(g.ulver.rapport.tatt) + " food") != std::string::npos, "én beskjed: " + std::to_string(sagt(t)) + " for " + std::to_string(t.n[U::Tok]) + " uttak"); } Krev(flere > 0, "én beskjed: ingen natt med flere uttak");
	}
	{ // fakler rundt lageret holder dem borte, og koster ved
		Bygd g = Land(); for (auto [x, y] : {std::pair{LX - 1, LY - 1}, {LX + 3, LY - 1}, {LX - 1, LY + 2}, {LX + 3, LY + 2}}) g.NyTing(Slag::Fakkel, x, y); Teller t; Krev(Natten(g, t), "fakler: ulvene kom ikke"); Krev(!t.n[U::Tok] && g.brukt[VED] >= 4 * ulv::FAKKEL_VED, "fakler: maten skal være trygg"); Krev(g.Lyser(g.ting.at(g.Alle(Slag::Fakkel)[0])) && g.Utsatt().empty(), "fakler: lyser"); while (g.Natt()) g.Tikk(); g.Tikk(); Krev(!g.Lyser(g.ting.at(g.Alle(Slag::Fakkel)[0])) && !g.Utsatt().empty(), "fakler: slukker om morgenen");
		Bygd u = Land(); u.NyTing(Slag::Fakkel, LX - 1, LY); Ting& l = u.ting.at(Lager(u)); u.brukt[VED] += l.varer[VED]; l.varer[VED] = 0; for (int i = 0; i < 8; ++i) u.Tikk(); Krev(!u.Lyser(u.ting.at(u.Alle(Slag::Fakkel)[0])), "fakler: brenner ikke uten ved");
		Bygd v = Land(6, true); v.fare = 0; v.NyTing(Slag::Fakkel, LX - 1, LY); Ting& m = v.ting.at(Lager(v)); v.brukt[VED] += m.varer[VED] - v.VedPerNatt(); m.varer[VED] = v.VedPerNatt(); for (int i = 0; i < 8; ++i) v.Tikk(); Krev(!v.Lyser(v.ting.at(v.Alle(Slag::Fakkel)[0])), "fakler: tar ikke veden folk trenger om vinteren");
	}
	{ // en fakkel bygges for to ved, og kan tas ned
		Bygd g = Land(); g.fare = 0; g.tikk = 2 * AARSDAGER * DOGN; const int id = g.Bygg(Slag::Fakkel, 44, 22); Krev(id >= 0, "fakkel: kan ikke bygges"); g.GiJobb(g.folk[0].id, Jobb::Bygg); for (int i = 0; i < 1500 && g.ting.at(id).slag != Slag::Fakkel; ++i) g.Tikk(); Krev(g.ting.at(id).slag == Slag::Fakkel && g.brukt[VED] == tall::FAKKEL_VEDEN && g.Fri(44, 22) && g.Fjern(id) && !g.ting.count(id), "fakkel: bygges og tas ned"); Regnskap(g, "fakkel");
	}
	{ // en vakt på bakken er våken, ser dem og jager dem. Uten spyd og med: spydet slites
		int jaget = 0, varslet = 0, tatt = 0, uten = 0; for (int fro = 0; fro < 12; ++fro) for (int m = 0; m < 2; ++m) { Bygd g = Land(8); for (int i = 0; i < fro; ++i) g.NyTing(Slag::Tre, 50 + i, 40); g.hendelser.clear(); if (m) for (int i = 0; i < 2; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Vakt); g.tikk -= 1000; for (int i = 0; i < 1000 - fro * 37; ++i) g.Tikk(); while (g.tikk % DOGN < NATT - 5) g.Tikk(); Teller t; if (!Natten(g, t)) continue; if (m) { jaget += t.n[U::Jaget] + t.n[U::Felt]; varslet += t.n[U::Varsel]; tatt += t.n[U::Tok]; } else uten += t.n[U::Tok]; }
		Krev(jaget > 5 && varslet > 8 && tatt < uten, "vakt: jaget " + std::to_string(jaget) + ", varslet " + std::to_string(varslet) + ", mat tatt " + std::to_string(tatt) + " mot " + std::to_string(uten) + " uten");
	}
	{ // vakten sover om morgenen, og hjelper til ellers om dagen
		Bygd g = Land(); g.fare = 0; const int id = g.folk[0].id; g.GiJobb(id, Jobb::Vakt); int sov = 0, vakt = 0; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); const Folk& f = *g.Finn(id); const bool s = f.plan.gjor == Gjor::Sov; Krev(!s || !g.Natt(), "vakt: sover om natten"); if (s) ++sov; if (g.Natt() && f.plan.jobb == Jobb::Vakt) ++vakt; } Krev(sov > tall::VAKT_SOVER && vakt > DOGN - NATT, "vakt: sov " + std::to_string(sov) + ", på vakt " + std::to_string(vakt)); Krev(!g.Finn(id)->sultet, "vakt: får spise");
	}
	{ // den som er sulten når dagen begynner, og så blir vakt, spiser før den legger seg. Blir den sulten mens den sover, står den opp
		Bygd g = Land(); g.fare = 0; g.tikk = DOGN + 10; Folk* f = &g.folk[0]; const int id = f->id; f->sult = tall::SULT_SPISER - 100; g.GiJobb(id, Jobb::Vakt); bool spiste = false; for (int i = 0; i < tall::VAKT_SOVER - 100; ++i) { g.Tikk(); f = g.Finn(id); spiste |= f->sult > tall::SULT_SPISER; if (f->plan.gjor == Gjor::Sov) Krev(spiste, "vakt: la seg sulten"); } Krev(spiste && f->plan.gjor == Gjor::Sov, "vakt: spiser og sover");
		f->sult = tall::SULT_SPISER - 1; g.tikk = 2 * DOGN + 20; for (int i = 0; i < 600; ++i) g.Tikk(); Krev(g.Finn(id)->sult > tall::SULT_SPISER, "vakt: står opp for å spise");
	}
	{ // fire vakter uten tårn står aldri på samme rute, enda bare ett sted har mat
		Bygd g = Land(8); g.fare = 0; for (int i = 0; i < 4; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Vakt); int samme = 0, ute = 0; for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); std::map<int, int> n; for (auto& a : g.folk) if (a.plan.gjor == Gjor::Arbeid && a.plan.jobb == Jobb::Vakt) { ++ute; samme += n[a.plan.rute]++ > 0; } } Krev(ute > 0 && !samme, "vakt: to på samme rute, " + std::to_string(samme) + " av " + std::to_string(ute));
	}
	{ // tårnet: vakten der ser langt, tårnet lyser når noen står der, og det er plass til to
		Bygd g = Land(); const int h = g.NyTing(Slag::Vakttaarn, LX + 5, LY, 2, 2); for (int i = 0; i < 3; ++i) Krev(g.GiOppgave(g.folk[size_t(i)].id, LX + 5, LY) == (i < 2), "tårn: plass til to"); Krev(g.folk[0].hytte == h && g.folk[0].jobb == Jobb::Vakt, "tårn: jobben"); g.tikk -= 600; for (int i = 0; i < 595; ++i) g.Tikk(); g.hendelser.clear(); Teller t; bool lyste = false; Krev(Natten(g, t, [&] { lyste |= g.Lyser(g.ting.at(h)); }), "tårn: ulvene kom ikke"); Krev(lyste && t.n[U::Varsel] == 1, "tårn: skal lyse og varsle");
	}
	{ // den som sover langt fra bålet, kan bli bitt, og høyst én dør. Barn røres aldri
		int bitt = 0, dode = 0; for (int faa = 0; faa < 2; ++faa) for (int fro = 0; fro < 25; ++fro) { Bygd g = Land(8); g.ting.at(Lager(g)).varer[KAAL] -= 140; g.brukt[KAAL] += 140; for (int i = 0; i < fro; ++i) g.NyTing(Slag::Tre, 2, 2 + i); for (int i = 0; i < 4; ++i) { Folk& f = g.folk[size_t(i)]; f.x = f.tx = f.ox = 40 + i * 4 - 8; f.y = f.ty = f.oy = 36; } { const int h = g.NyTing(Slag::Haug, 38, 38); g.GiVarer(h, KAAL, 30); } g.folk[3].barn = true; g.folk[3].jobb = Jobb::Ingen; const int barn = g.folk[3].id; for (auto& f : g.folk) f.person.helse = 30; if (faa) for (size_t i = 0; i < g.folk.size(); ++i) if (i != 1 && i != 2) { g.folk[i].barn = true; g.folk[i].jobb = Jobb::Ingen; } // da er det bare to voksne, og ingen av dem kan dø
			Teller t; const auto antall = g.folk.size(); std::vector<std::pair<int, std::pair<int, int>>> fast; for (size_t i = 0; i < 4; ++i) fast.push_back({g.folk[i].id, {g.folk[i].x, 36}}); if (!Natten(g, t, [&] { if (g.ulver.ute && !g.ulver.rapport.bitt) for (auto& [id, p] : fast) if (Folk* f = g.Finn(id)) { f->x = f->tx = p.first; f->y = f->ty = p.second; f->steg = 0; f->bane.clear(); } })) continue; bitt += t.n[U::Bitt]; dode += t.n[U::Drept];
			if (t.n[U::Drept]) { const livslop::Grav& q = g.graver.back(); Krev(q.av == person::Dodsfall::Ulver && livslop::Tekst(q).find(q.hvem.navn + " was killed by wolves in year") == 0, "drept: graven sier " + livslop::Tekst(q)); Krev(!t.sagt.empty() && t.sagt.back().find(" and killed " + q.hvem.navn + ". They ") != std::string::npos, "drept: rapporten om morgenen sier ikke hvem"); }
			if (t.n[U::Bitt]) Krev(t.hylBitt, "bitt: noen ble bitt før ulvene hylte"); Krev(antall - g.folk.size() == size_t(t.n[U::Drept]) && t.n[U::Drept] <= !faa, "bitt: høyst én dør, og aldri de to siste voksne"); const Folk* b = g.Finn(barn); Krev(b && b->person.helse >= 30, "bitt: barnet er rørt"); }
		Krev(bitt > 5 && dode > 0, "bitt: " + std::to_string(bitt) + " bitt og " + std::to_string(dode) + " døde");
	}
	{ Bygd g = Land(); g.fare = 0; g.folk[0].person.helse = 30; Teller t; for (int i = 0; i < 12 * DOGN; ++i) { if (i % DOGN == 0 && g.Mat() < 60) g.GiVarer(Lager(g), KAAL, 60); g.Tikk(); t.Les(g); } int n = 0; for (int k : t.n) n += k; Krev(!n, "fare 0: ingen ulver"); Krev(g.folk[0].person.helse > 90, "helse: kommer tilbake"); }
}

// Hele år med ulver, vakter som kommer og går, fakler som bygges, og lagring midt på natten
static void Bygda(uint32_t fro)
{
	std::mt19937 r(fro); const auto slump = [&](int n) { return int(r() % uint32_t(n)); }; const std::string hvor = "bygd " + std::to_string(fro); Bygd g = Land(9); g.tikk = 0; for (int i = 0; i < 70; ++i) if (const int x = slump(70), y = slump(50); !g.Paa(x, y) && std::abs(x - 40) + std::abs(y - 25) > 9) g.NyTing(Slag::Tre, x, y); g.NyTing(Slag::Vakttaarn, 45, 18, 2, 2); g.NyTing(Slag::Hus, 44, 28, 4, 3); Teller t; int lagret = 0; long long mat = 0;
	for (int i = 0; i < 26 * DOGN; ++i)
	{
		if (i % DOGN == 0) { for (Vare v : {KAAL, VED}) if (g.Antall(v) < 80) g.GiVarer(Lager(g), v, 60); for (Folk& f : g.folk) if (!f.barn && slump(3) == 0) { const Jobb J[] = {Jobb::Vakt, Jobb::Vakt, Jobb::Hogg, Jobb::Bygg, Jobb::Baer, Jobb::Ingen}; g.GiJobb(f.id, J[slump(6)]); } g.Bygg(slump(3) ? Slag::Fakkel : Slag::Vakttaarn, 25 + slump(30), 12 + slump(25)); }
		const auto tapt = [&] { return g.teller.tapt[KAAL] + g.teller.tapt[FISK] + g.teller.tapt[BAER]; }; const long long foer = tapt(); const int tok = t.n[U::Tok]; const auto farer = g.farer; g.Tikk(); t.Les(g); if (i % 31 == 0) Regnskap(g, hvor);
		if (const long long n = tapt() - foer; n > 0) { if (t.n[U::Tok] > tok) mat += n; else Krev(!vinterfare::Tom(farer) || !vinterfare::Tom(g.farer), hvor + ": mat ble tapt uten ulver, rotter eller brann"); }
		if ((g.ulver.ute && i % 97 == 0) || i % 6001 == 0) { const std::string l = g.Lagre(); Bygd k; Krev(k.Last(l) && k.Lagre() == l && k.ulver == g.ulver, hvor + ": lagringen er ikke lik"); if (++lagret % 7 == 0) { Bygd m = g; for (int j = 0; j < 500; ++j) { m.Tikk(); k.Tikk(); } Krev(m.Lagre() == k.Lagre(), hvor + ": går annerledes etter lasting"); } }
	}
	Krev((mat > 0) == (t.n[U::Tok] > 0), hvor + ": maten ulvene tok, telles som tapt"); Krev(t.n[U::Kommer] > 2 && t.n[U::Kommer] == t.n[U::Slutt] + int(g.ulver.ute), hvor + ": ulvene kom " + std::to_string(t.n[U::Kommer]) + " ganger"); printf("%s: %d netter med ulver, %d varsler, %d ganger mat, %d bitt, %d drept, %d felt, %d jaget, %zu folk igjen\n", hvor.c_str(), t.n[U::Kommer], t.n[U::Varsel], t.n[U::Tok], t.n[U::Bitt], t.n[U::Drept], t.n[U::Felt], t.n[U::Jaget], g.folk.size());
}

int main() { Fare(); Netter(); printf("Enkeltprøver ferdige\n"); for (uint32_t fro = 1; fro <= 8; ++fro) Bygda(fro); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
