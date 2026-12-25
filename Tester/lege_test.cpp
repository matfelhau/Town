// Sårene for seg, og legehytta i en hel bygd: hvem som ligger der, stellet, regnskapet og lagringen.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <random>

using namespace gard;
static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil <= 30) printf("  FEIL: %s\n", hva.c_str()); }
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	long long n[VARER] = {}; for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v];
	for (auto& f : g.folk) { if (f.antall) n[f.vare] += f.antall; Krev(f.person.helse > 0 && f.person.helse <= 100 && f.saar.dybde >= 0 && f.saar.dybde <= lege::FULL, hvor + ": feil helse"); }
	for (int v = 0; v < VARER; ++v) Krev(n[v] == g.laget[v] - g.brukt[v], hvor + ": vare " + std::to_string(v) + " stemmer ikke");
	for (int id : g.Alle(Slag::Legehytte)) { int ligger = 0; for (auto& f : g.folk) ligger += f.plan.gjor == Gjor::Sov && f.plan.maal == id; Krev(ligger <= lege::SENGER, hvor + ": for mange i sengene"); Krev(g.ting.at(id).mengde <= tall::LEGE_FOLK * lege::PASIENTER, hvor + ": legen rakk for mange"); }
}

// ------------------------------------------------ reglene for seg
struct Forlop { int dager = 0; bool dod = false, varslet = false; };
static Forlop Til(int dybde, lege::Dogn d, uint32_t fro, int folk = 5)
{
	std::vector<lege::Saar> s(size_t(folk), lege::Saar{}); std::vector<person::Person> p(size_t(folk), person::Person{}); lege::Saaret(s[0], dybde); p[0].helse = 100 - s[0].dybde; std::mt19937 r(fro); Forlop u; bool varsel = false;
	for (; u.dager < 100 && s[0].dybde; ++u.dager)
	{
		std::vector<lege::En> l; for (int i = 0; i < folk; ++i) l.push_back({i, &s[size_t(i)], &p[size_t(i)], i ? lege::Dogn{} : d}); const auto m = lege::NyMorgen(l, false, r());
		Krev(p[0].helse >= 1 && p[0].helse <= std::max(1, 100 - s[0].dybde), "helsen er aldri bedre enn såret"); if (m.dod >= 0) { Krev(m.dod == 0 && varsel, "ingen dør uten varsel dagen før"); u.dod = true; return u; }
		varsel = false; for (const auto& n : m.nytt) { varsel |= n.slag == lege::Nytt::Doende; Krev(!lege::Tekst("Ida", n).empty(), "tekst"); } u.varslet |= varsel;
	}
	return u;
}
static void Reglene()
{
	using lege::Dogn; const Dogn hviler{false, false, true, false, false, false}, stelt{false, false, true, true, false, false}, sliter{}, elendig{false, true, true, true, true, true};
	{ lege::Saar s; lege::Saaret(s, 200); Krev(s.dybde == lege::TYNGST && lege::Trinnet(s) == lege::Trinn::Livsfarlig, "ingen dør av såret med en gang"); lege::Saaret(s, 0); Krev(s.dybde == lege::TYNGST, "ingen skade, ikke noe nytt"); }
	Krev(!lege::Ligger({25}, -1) && lege::Ligger({35}, 0) && !lege::Ligger({35}, 1) && lege::Ligger({60}, 1) && lege::Ligger({10, 0, 0, true}, 1), "de flittige arbeider med et dypere sår, men ikke med betennelse");
	double dagH = 0, dagS = 0; int dodH = 0, dodS = 0, dodSlit = 0, dodE = 0, dodLett = 0; const int N = 2000;
	for (int i = 0; i < N; ++i)
	{
		const auto h = Til(85, hviler, uint32_t(i)), s = Til(85, stelt, uint32_t(i)), l = Til(85, sliter, uint32_t(i)), e = Til(85, elendig, uint32_t(i)), lett = Til(25, sliter, uint32_t(i));
		if (!h.dod) dagH += h.dager; dagS += s.dager; dodH += h.dod; dodS += s.dod; dodSlit += l.dod; dodE += e.dod; dodLett += lett.dod; Krev(lett.dager <= 6, "et lett sår gror av seg selv");
	}
	dagH /= N - dodH; dagS /= N; printf("sår på 85: hvile %.1f dager og %.1f %% dør, stell %.1f dager og %.1f %%, arbeid %.1f %% dør\n", dagH, 100.0 * dodH / N, dagS, 100.0 * dodS / N, 100.0 * dodSlit / N);
	Krev(!dodS && !dodE && !dodLett, "den som blir stelt, eller har et lett sår, dør aldri"); Krev(dagS * 2 < dagH, "stell skal være minst dobbelt så raskt"); Krev(dodH > N / 50 && dodH < N / 5, "hvile alene: noen få dør"); Krev(dodSlit > dodH, "å arbeide med såret er farligere");
	for (int i = 0; i < 300; ++i) Krev(!Til(85, sliter, uint32_t(i), tall::MINST_FOLK).dod, "de to siste voksne dør ikke");
	const std::vector<lege::Pasient> l{{1, 40}, {2, 80}, {3, 35, true}, {4, 0}, {5, 40}, {6, 36, false, true}}; Krev(lege::Forst(l, 4) == std::vector<int>{2, 3, 6, 1} && lege::Forst(l, 99).size() == 5 && lege::Forst(l, 0).empty(), "de som har det verst, først");
}

// ------------------------------------------------ bygda
static Bygd Land(int folk = 6)
{
	Bygd g; g.Start(50, 40); g.fare = 0; g.NyTing(Slag::Baal, 24, 20); const int l = g.NyTing(Slag::Lager, 18, 16, 3, 2); g.GiVarer(l, KAAL, 140); g.GiVarer(l, VED, 140); for (int i = 0; i < 2; ++i) { const int h = g.NyTing(Slag::Hus, 28 + 6 * i, 14, 4, 3); (void)h; } for (int i = 0; i < folk; ++i) { const int id = g.NyFolk("F" + std::to_string(i), 22 + i % 5, 23 + i / 5); g.Finn(id)->person.trekk[int(person::Akse::Flid)] = 0; } return g;
}
static int Hytta(Bygd& g) { return g.NyTing(Slag::Legehytte, 12, 22, 3, 2); }
static void Kjor(Bygd& g, int tikk, const std::string& hvor) { for (int i = 0; i < tikk; ++i) { g.Tikk(); if (i % 97 == 0) Regnskap(g, hvor); } }
static void Bygdene()
{
	{ // hytta bygges av ved og stein, og et klikk på den gir jobben
		Bygd g = Land(); g.GiVarer(g.Alle(Slag::Lager)[0], STEIN, 30); const int id = g.Bygg(Slag::Legehytte, 12, 22); Krev(id >= 0, "hytta kan ikke bygges"); for (int i = 0; i < 2; ++i) g.GiJobb(g.folk[size_t(i)].id, Jobb::Bygg); for (int i = 0; i < 3 * DOGN && g.ting.at(id).slag != Slag::Legehytte; ++i) g.Tikk();
		Krev(g.ting.at(id).slag == Slag::Legehytte && g.brukt[STEIN] == tall::LEGE_STEIN, "hytta blir ikke ferdig"); const int a = g.folk[2].id; Krev(g.GiOppgave(a, 13, 22) && g.Finn(a)->jobb == Jobb::Lege && g.Finn(a)->hytte == id && g.Leger(id) == std::vector<int>{a}, "klikk på hytta gir jobben"); Kjor(g, 400, "bygget"); Krev(g.Finn(a)->grunn == Grunn::IngenSyke || g.Finn(a)->plan.gjor != Gjor::Ingenting, "legen har ingen å stelle");
	}
	{ // to like sårede, med og uten lege
		int dager[2] = {}; for (int m = 0; m < 2; ++m)
		{
			Bygd g = Land(); Hytta(g); const int syk = g.folk[0].id; if (m) g.GiJobb(g.folk[1].id, Jobb::Lege); Juks::Saar(g, syk, 80); Krev(g.Finn(syk)->person.helse == 20 && g.hendelser.back().slag == Hendelse::Varsel, "et livsfarlig sår meldes"); bool stelt = false, laa = false, hjemme = false;
			while (dager[m] < 40 && g.Finn(syk) && g.Finn(syk)->saar.dybde) { for (int i = 0; i < DOGN; ++i) { g.Tikk(); if (const Folk* f = g.Finn(syk)) { stelt |= f->stelt; const auto t = g.ting.find(f->plan.maal); if (f->plan.gjor == Gjor::Sov && t != g.ting.end()) (t->second.slag == Slag::Legehytte ? laa : hjemme) = true; if (f->plan.gjor == Gjor::Arbeid) Krev(!g.Holdersengen(*f), "den som holder sengen, arbeider ikke"); } if (i % 211 == 0) Regnskap(g, "stell"); } ++dager[m]; }
			Krev(stelt == (m == 1) && laa == (m == 1), m ? "legen skal stelle den som ligger i hytta" : "uten lege går ingen til hytta"); Krev(m || hjemme, "uten lege hviler hen hjemme");
		}
		printf("sår på 80 i bygda: %d dager uten lege, %d med\n", dager[0], dager[1]); Krev(dager[1] * 2 < dager[0] && dager[1] <= 4, "legen hjelper ikke");
	}
	{ // feber: en skrøpelig gammel blir ikke frisk av hvile alene, men av stell. Og den som er sykest, går foran i samme hytte som de sårede
		for (int m = 0; m < 2; ++m)
		{
			Bygd g = Land(); Hytta(g); const int syk = g.folk[0].id; if (m) g.GiJobb(g.folk[1].id, Jobb::Lege); for (auto& f : g.folk) f.syk.immun = 999; Folk& s = *g.Finn(syk); s.alder = person::Skropelig(s.person); s.syk = {60, 1, 0, 0, false};
			Krev(g.Sengeliggende(s) && !g.Holdersengen(s) && g.Pleiebehov(s) == 60, "den syke holder sengen"); bool laa = false, stelt = false, frisk = false;
			for (int i = 0; i < 6 * DOGN && g.Finn(syk) && !frisk; ++i) { g.Tikk(); if (const Folk* f = g.Finn(syk)) { const auto t = g.ting.find(f->plan.maal); laa |= f->plan.gjor == Gjor::Sov && t != g.ting.end() && t->second.slag == Slag::Legehytte; stelt |= f->stelt; frisk = !f->syk.tyngde; } if (i % 211 == 0) Regnskap(g, "feber"); }
			Krev(laa == (m == 1) && stelt == (m == 1), m ? "legen skal stelle den syke i hytta" : "uten lege går ingen syke til hytta"); Krev(frisk == (m == 1), m ? "stell skal gjøre den gamle frisk" : "uten lege blir den gamle ikke frisk");
		}
		Bygd g = Land(9); const int h = Hytta(g); g.GiJobb(g.folk[0].id, Jobb::Lege); for (int i = 1; i <= 4; ++i) Juks::Saar(g, g.folk[size_t(i)].id, 35); for (int i = 5; i <= 6; ++i) g.folk[size_t(i)].syk = {80, 2, 0, 0, true}; std::set<int> laa; int flest = 0;
		for (int i = 0; i < NATT; ++i) { g.Tikk(); const auto p = g.Pasienter(h); flest = std::max(flest, int(p.size())); for (int id : p) laa.insert(id); } Krev(flest <= lege::SENGER && laa.count(g.folk[5].id) && laa.count(g.folk[6].id), "de sykeste skal ha senger ved siden av de sårede");
	}
	{ // flere sårede enn senger: de som har det verst, får plass
		Bygd g = Land(9); const int h = Hytta(g); g.GiJobb(g.folk[0].id, Jobb::Lege); for (int i = 1; i <= 6; ++i) Juks::Saar(g, g.folk[size_t(i)].id, 35 + 8 * i); std::set<int> laa; int flest = 0;
		for (int i = 0; i < NATT; ++i) { g.Tikk(); const auto p = g.Pasienter(h); flest = std::max(flest, int(p.size())); for (int id : p) laa.insert(id); if (i % 50 == 0) Regnskap(g, "fullt"); }
		Krev(flest == lege::SENGER && laa.count(g.folk[6].id) && laa.count(g.folk[5].id) && !laa.count(g.folk[1].id), "de verste skal ha sengene"); int stelt = 0; for (auto& f : g.folk) stelt += f.stelt; Krev(stelt == lege::PASIENTER && g.ting.at(h).mengde == stelt, "legen rekker fire om dagen, ble " + std::to_string(stelt));
		while (g.tikk % DOGN) g.Tikk(); for (auto& f : g.folk) Krev(!f.stelt, "ny dag, ingen er stelt"); Krev(!g.ting.at(h).mengde, "ny dag, ny telling");
	}
	{ // en legen selv såret ligger, og da er det ingen lege. Er alle såret, går bygda likevel videre
		Bygd g = Land(); const int h = Hytta(g); g.GiJobb(g.folk[0].id, Jobb::Lege); Juks::Saar(g, g.folk[0].id, 60); Krev(g.Leger(h).empty(), "en såret lege steller ingen"); for (auto& f : g.folk) Juks::Saar(g, f.id, 75); for (int i = 0; i < 20; ++i) { for (Vare v : {KAAL, VED}) if (g.Antall(v) < 100) g.GiVarer(g.Alle(Slag::Lager)[0], v, 60); Kjor(g, DOGN, "alle såret"); } Krev(int(g.folk.size()) >= tall::MINST_FOLK, "de to siste lever"); for (auto& f : g.folk) Krev(!f.saar.dybde || f.saar.betent || f.saar.dager < 20, "sårene gror til slutt");
	}
	{ // lagring: midt i stellet, og en fil uten delen
		Bygd g = Land(); Hytta(g); g.GiJobb(g.folk[1].id, Jobb::Lege); Juks::Saar(g, g.folk[0].id, 80); g.folk[1].evne[int(Jobb::Lege)] = 150; bool midt = false; for (int i = 0; i < NATT && !midt; ++i) { g.Tikk(); midt = g.folk[1].plan.jobb == Jobb::Lege && g.folk[1].plan.begynt; } Krev(midt, "lagring: legen kom ikke i gang");
		const std::string s = g.Lagre(); Bygd k; Krev(k.Last(s) && k.Lagre() == s && k.folk[0].saar == g.folk[0].saar && k.folk[1].evne[int(Jobb::Lege)] >= 150 && k.folk[1].plan.hvor == g.folk[0].id, "lagring: ikke lik"); for (int i = 0; i < 2 * DOGN; ++i) { g.Tikk(); k.Tikk(); } Krev(g.Lagre() == k.Lagre(), "lagring: går ulikt videre");
		Krev(!g.Saartekst(g.folk[0]).empty() || !g.folk[0].saar.dybde, "teksten på personkortet");
	}
}

// Tilfeldig bygd: noen blir såret, jobber byttes, og alt skal stemme hele tiden
static void Vilkaarlig(uint32_t fro)
{
	std::mt19937 r(fro); const auto slump = [&](int n) { return int(r() % uint32_t(n)); }; const std::string hvor = "bygd " + std::to_string(fro); Bygd g = Land(10); Hytta(g); g.NyTing(Slag::Tre, 40, 30); int saaret = 0; const size_t foer = g.folk.size();
	for (int i = 0; i < 12 * DOGN; ++i)
	{
		if (i % 900 == 0 && !g.folk.empty()) { const Folk& f = g.folk[size_t(slump(int(g.folk.size())))]; if (slump(3) == 0) { Juks::Saar(g, f.id, 15 + slump(70)); ++saaret; } if (!f.barn) { const Jobb J[] = {Jobb::Lege, Jobb::Lege, Jobb::Hogg, Jobb::Vakt, Jobb::Baer, Jobb::Ingen}; g.GiJobb(f.id, J[slump(6)]); } for (Vare v : {KAAL, VED}) if (g.Antall(v) < 80) g.GiVarer(g.Alle(Slag::Lager)[0], v, 60); }
		g.Tikk(); if (i % 53 == 0) Regnskap(g, hvor);
	}
	const std::string s = g.Lagre(); Bygd k; Krev(k.Last(s) && k.Lagre() == s, hvor + ": lagringen er ikke lik"); printf("%s: %d sår, %zu av %zu folk igjen\n", hvor.c_str(), saaret, g.folk.size(), foer);
}

int main() { Reglene(); Bygdene(); for (uint32_t fro = 1; fro <= 6; ++fro) Vilkaarlig(fro); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
