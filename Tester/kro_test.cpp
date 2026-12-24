// Kroa i en hel bygd: hvem som går dit og når, plassene, maten, de reisende, humøret, regnskapet og lagringen.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <set>

using namespace gard;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil <= 30) printf("  FEIL: %s\n", hva.c_str()); }
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (auto& f : g.folk) if (f.antall) n[f.vare] += f.antall; for (auto& f : g.ferder) for (auto& q : f.folk) if (q.antall) n[q.vare] += q.antall;
	for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke");
}

static Bygd Land(int folk, int mat = 140)
{
	Bygd g; g.Start(60, 40); g.fare = 0; g.NyTing(Slag::Baal, 24, 20); const int l = g.NyTing(Slag::Lager, 18, 16, 3, 2); if (mat) g.GiVarer(l, KAAL, mat); g.GiVarer(l, VED, 140); for (int i = 0; i < (folk + 3) / 4; ++i) g.NyTing(Slag::Hus, 28 + 5 * i, 12, 4, 3);
	for (int i = 0; i < folk; ++i) g.NyFolk("F" + std::to_string(i), 20 + i % 8, 23 + i / 8);
	return g;
}
static int Kroen(Bygd& g, int x = 30, int y = 22) { return g.NyTing(Slag::Kro, x, y, 5, 3); }
static void Kjed(Bygd& g, int prosent = 45) { for (Folk& f : g.folk) for (behov::Slag s : {behov::Slag::Prat, behov::Slag::Moro}) f.behov.tall[int(s)] = behov::Prosent(prosent); }
static constexpr int APNER = (behov::KVELD * NATT + 99) / 100;
static void Til(Bygd& g, int klokke) { while (g.tikk % DOGN != klokke) g.Tikk(); }

static void Kvelden()
{
	Bygd g = Land(8, 0); g.GiVarer(g.Alle(Slag::Lager)[0], FISK, 150); g.GiVarer(g.Alle(Slag::Lager)[0], KAAL, 150); const int id = Kroen(g); g.folk[7].barn = true; g.folk[7].alder = 6; const int barn = g.folk[7].id;
	while (g.tikk % DOGN < APNER) { g.Tikk(); Krev(g.Krogjester(id).empty(), "ingen går dit før kvelden"); }
	Kjed(g); for (Folk& f : g.folk) f.sult = 12000; size_t flest = 0; std::set<int> var; const long long brukt = g.brukt[KAAL] + g.brukt[FISK];
	while (!g.Natt()) { g.Tikk(); const auto n = g.Krogjester(id); flest = std::max(flest, n.size()); var.insert(n.begin(), n.end()); for (const int q : n) Krev(g.Gjoremaal(*g.Finn(q)) == "At the inn", "kortet sier hvor de er"); Regnskap(g, "kvelden"); }
	Krev(flest >= 4 && !var.count(barn), "de voksne går på kroa, og barna gjør det ikke"); g.Tikk(); const auto& s = g.kroer.hus.at(id).sist;
	Krev(s.dag == 1 && s.gjester == int(var.size()) && !s.reisende && s.historie < 0, "kvelden huskes"); Krev(g.kroer.hus.at(id).gjester.empty(), "en ny kveld begynner uten gjester");
	Krev(s.maaltider > 0 && g.brukt[KAAL] + g.brukt[FISK] - brukt >= s.maaltider, "maten føres i regnskapet"); Regnskap(g, "etter kvelden");
	for (const int q : var) { bool glad = false; for (const auto& x : g.Grunner(*g.Finn(q))) glad |= x.tekst == "A good evening at the inn"; Krev(glad, "en god kveld merkes på humøret"); }
	int kjent = 0; for (const Folk& f : g.folk) kjent += !f.pratet.empty(); Krev(kjent >= int(var.size()) - 1, "de ble kjent med hverandre"); Til(g, NATT / 2); Til(g, APNER - 1); Til(g, NATT / 2); Til(g, APNER - 1);
	for (const Folk& f : g.folk) for (const auto& x : g.Grunner(f)) if (x.tekst == "A good evening at the inn") Krev(g.kroer.glad.count(f.id) && g.Dag() - g.kroer.glad.at(f.id) <= vertshus::GLAD_DAGER, "det går over");
}

static void Mat() // den tar aldri av det bygda trenger, og et måltid går aldri til spille
{
	Bygd g = Land(8, 60); const int id = Kroen(g); Til(g, APNER); Kjed(g); for (Folk& f : g.folk) f.sult = 12000; Til(g, NATT); g.Tikk(); Krev(g.kroer.hus.at(id).sist.gjester > 0 && !g.kroer.hus.at(id).sist.maaltider, "med lite mat serveres det ikke");
	Bygd m = Land(4, 150); const int k = Kroen(m); Til(m, APNER); Kjed(m); for (Folk& f : m.folk) f.sult = tall::METT; Til(m, NATT); m.Tikk(); Krev(m.kroer.hus.at(k).sist.gjester > 0 && !m.kroer.hus.at(k).sist.maaltider, "de mette spiser ikke");
}

static void Plassene()
{
	Bygd g = Land(24, 150); const int id = Kroen(g); Til(g, APNER); Kjed(g); while (!g.Natt()) { g.Tikk(); int vei = 0; for (const Folk& f : g.folk) vei += f.plan.gjor == Gjor::Dekk && f.plan.hvor == int(behov::Sted::Vertshus) && f.plan.maal == id; Krev(vei <= vertshus::PLASSER, "aldri flere enn det er plass til"); }
	g.Tikk(); Krev(g.kroer.hus.at(id).sist.gjester >= vertshus::PLASSER - 2, "den blir nesten full");
	// de som hater hverandre, sitter ikke der sammen
	Bygd h = Land(2); const int k = Kroen(h); for (int i = 0; i < 2; ++i) { auto& b = h.folk[size_t(i)].person.kjente[h.folk[size_t(1 - i)].id]; b.tall = -90; b.nivaa = person::Forhold::Fiende; } Krev(person::Til(h.folk[0].person, h.folk[1].id) == person::Forhold::Fiende, "prøven: de er fiender");
	Til(h, APNER); Kjed(h); bool noen = false; while (!h.Natt()) { h.Tikk(); const auto n = h.Krogjester(k); noen |= !n.empty(); Krev(n.size() < 2, "fiender deler ikke bord"); } Krev(noen, "den ene går likevel");
}

static bool Sett(Bygd& g, Slag s) // nærmest bålet
{
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int d = 3; d < 30; ++d) for (int y = b.y - d; y <= b.y + d; ++y) for (int x = b.x - d; x <= b.x + d; ++x) if (std::max(std::abs(x - b.x), std::abs(y - b.y)) == d && g.KanBygge(s, x, y)) { g.Bygg(s, x, y); Juks::Ferdigstill(g); return true; }
	return false;
}
static void Reisende()
{
	int fikk = 0;
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, fro); g.fare = 0; if (!Sett(g, Slag::Kro)) continue; const int id = g.Alle(Slag::Kro)[0]; if (Juks::Besok(g, nabo::Aerend::Handel, 4) < 0) continue;
		for (nabo::Flokk& f : g.utland.flokker) if (f.til == nabo::VI && !f.hjem && (fro % 2 || g.utland.tilbud.by != f.fra)) { f.vist = true; f.framme = g.Dag() + 1; } // et vanlig besøk som blir til neste morgen. I de andre dalene venter de på svar på et tilbud
		const int n = int(g.Overnatter(id).size()); if (!n) continue; ++fikk; Krev(n <= vertshus::REISENDE, "de reisende tar ikke alle plassene"); Til(g, NATT); g.Tikk(); const auto& s = g.kroer.hus.at(id).sist;
		Krev(s.reisende == n && s.gjester >= n && !s.forteller.empty() && !s.fra.empty() && *vertshus::Historie(s.historie), "de reisende sover der, og én forteller"); Krev(g.Lyser(g.ting.at(id)) && g.Kroa(id) >= n, "det er lys så lenge noen er der"); Regnskap(g, "reisende"); if (fro == 1) printf("%s fra %s: %s\n", s.forteller.c_str(), s.fra.c_str(), vertshus::Historie(s.historie));
	}
	Krev(fikk >= 3, "prøven: for få besøk");
}

static void Bygget()
{
	Bygd g = Land(6); g.GiVarer(g.Alle(Slag::Lager)[0], STEIN, 40); const int id = g.Bygg(Slag::Kro, 30, 22); Krev(id >= 0, "den kan bygges"); for (int i = 0; i < 3; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Bygg); for (int i = 0; i < 4 * DOGN && g.ting.at(id).slag != Slag::Kro; ++i) { g.Tikk(); if (i % 199 == 0) Regnskap(g, "bygging"); }
	Krev(g.ting.at(id).slag == Slag::Kro && g.brukt[STEIN] == vertshus::KRO_STEIN && g.JobbPaa(31, 23) == Jobb::Ingen, "den blir ferdig, og er ingen arbeidsplass"); Krev(!g.Fri(31, 23) && g.ting.at(id).b == 5 && g.ting.at(id).h == 3, "den har vegger");
}

static void Lagringen() // midt på kvelden, og lenge etterpå, skal en lastet bygd gå helt likt
{
	int medgjester = 0;
	for (uint32_t fro = 1; fro <= 3; ++fro)
	{
		Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, fro); if (!Sett(g, Slag::Kro)) continue; Til(g, APNER); Kjed(g); for (int i = 0; i < 260; ++i) g.Tikk(); medgjester += !g.kroer.hus.empty() && !g.kroer.hus.begin()->second.gjester.empty();
		Bygd l; const std::string s = g.Lagre(); Krev(l.Last(s) && l.kroer == g.kroer && l.Lagre() == s, "lagringen gir det samme"); for (int d = 0; d < 3; ++d) { for (int i = 0; i < DOGN; ++i) { g.Tikk(); l.Tikk(); } Krev(l.Lagre() == g.Lagre(), "samme fortsettelse etter lasting"); Regnskap(g, "lang tid"); }
	}
	Krev(medgjester > 0, "prøven: lagret med gjester inne"); Bygd u = Land(4); Krev(u.Lagre().find("DEL KRO ") == std::string::npos, "en bygd uten kro lagrer ingenting om den");
}

static void Lysten() // de som har alt de trenger, går også ut, og den selskapelige oftere enn den stille
{
	int stille = 0, sosial = 0; for (int d = 0; d < 40; ++d)
	{
		Bygd g = Land(8); const int id = Kroen(g); g.tikk = d % 6 * DOGN; for (Folk& f : g.folk) { f.id += d * 8; f.person.trekk[int(person::Akse::Selskap)] = f.id % 2 ? 1 : -1; } Til(g, APNER - 200); Kjed(g, 95); std::set<int> var; while (!g.Natt()) { g.Tikk(); for (const int q : g.Krogjester(id)) var.insert(q); } for (const int q : var) (q % 2 ? sosial : stille)++;
	}
	printf("av 160 kvelder hver: %d ute for de selskapelige, og %d for de stille\n", sosial, stille); Krev(sosial > stille * 5 / 4 && stille > 20 && sosial < 150, "lysten følger personligheten");
}

int main() { Lysten(); Kvelden(); Mat(); Plassene(); Reisende(); Bygget(); Lagringen(); printf("kro: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
