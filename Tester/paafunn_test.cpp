// Prøver at den som ikke har noe å gjøre, finner på noe selv: nyttig arbeid når bygda mangler noe, ellers fritid. Jobben skal aldri endres.
// g++ -std=c++20 -O2 -pthread Tester/paafunn_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/paafunn && /tmp/paafunn
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <set>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

// Et lite land med vann nederst, bål og lager
static Bygd Tomt(int mat)
{
	Bygd g; g.Start(30, 20); for (int x = 0; x < 30; ++x) g.vann[size_t(19) * 30 + x] = 1;
	const int l = g.NyTing(Slag::Lager, 2, 2, 3, 2); g.NyTing(Slag::Baal, 12, 8); if (mat) g.GiVarer(l, KAAL, mat); return g;
}
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) { long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) if (f.antall && f.vare == v) n += f.antall; KREV(n == g.laget[v] - g.brukt[v], hvor + ": regnskapet stemmer ikke"); } }
static bool Hjelper(const Folk& f) { return f.plan.gjor == Gjor::Arbeid && f.plan.jobb != f.jobb; }

static void Mat()
{
	Bygd g = Tomt(2); g.NyTing(Slag::Tre, 20, 5); const int bo = g.NyFolk("Bo", 8, 8), ida = g.NyFolk("Ida", 9, 8); g.GiJobb(ida, Jobb::Dyrk); // det finnes ingen jorder
	std::set<int> hjalp; for (int i = 0; i < DOGN; ++i) { g.Tikk(); for (const Folk& f : g.folk) if (Hjelper(f)) { hjalp.insert(f.id); KREV(f.plan.jobb == Jobb::Fiske, "mat: gjør noe bygda ikke mangler"); } Regnskap(g, "mat"); }
	KREV(hjalp.size() == 2 && g.laget[FISK] > 0, "mat: ingen fisket da maten tok slutt"); KREV(g.Finn(bo)->jobb == Jobb::Ingen && g.Finn(ida)->jobb == Jobb::Dyrk, "mat: jobben ble endret"); KREV(g.laget[VED] == 0, "mat: noen hogde uten å ha fått beskjed");
	// et jorde gjør at Ida har noe i sin egen jobb, og den går foran
	for (int i = 0; i < 6; ++i) g.Bygg(Slag::Aaker, 14 + i % 3, 12 + i / 3); bool egen = false; for (int i = 0; i < DOGN / 2; ++i) { g.Tikk(); egen |= g.Finn(ida)->plan.jobb == Jobb::Dyrk; } KREV(egen, "mat: Ida gikk ikke tilbake til jorden");
}

static void Nok()
{
	Bygd g = Tomt(60); g.NyFolk("Bo", 8, 8); g.NyFolk("Ida", 9, 8); for (int i = 0; i < NATT; ++i) { g.Tikk(); for (const Folk& f : g.folk) KREV(!Hjelper(f), "nok: arbeider uten at noe mangler"); }
	// om høsten og vinteren må bygda styres til å samle
	Bygd h = Tomt(1); h.NyFolk("Bo", 8, 8); while (h.Tid() < Aarstid::Host) { if (h.Mat() < 6) h.GiVarer(h.Alle(Slag::Lager)[0], KAAL, 6); h.Tikk(); }
	for (int i = 0; i < NATT; ++i) { h.Tikk(); for (const Folk& f : h.folk) KREV(!Hjelper(f) || f.plan.begynt, "høst: samler til vinteren uten beskjed"); }
}

static void Stein()
{
	Bygd g = Tomt(60); g.GiVarer(g.Alle(Slag::Lager)[0], VED, 40); g.NyTing(Slag::Berg, 22, 6); g.NyFolk("Bo", 8, 8); g.NyFolk("Ida", 9, 8); const int h = g.Bygg(Slag::Hus, 15, 10); KREV(h >= 0, "stein: tomta");
	for (int i = 0; i < 2 * DOGN && g.ting.at(h).slag == Slag::Tomt; ++i) { g.Tikk(); Regnskap(g, "stein"); } KREV(g.ting.at(h).slag == Slag::Hus, "stein: de ledige bygde ikke huset ferdig"); int sten = 0; for (int i = 0; i < DOGN; ++i) { g.Tikk(); for (const Folk& f : g.folk) sten += f.plan.jobb == Jobb::Gruve && f.plan.gjor == Gjor::Arbeid && !f.plan.begynt; } KREV(sten == 0, "stein: hakker videre uten at noen tomt trenger det");
}

// Halv fart: to tomter med alt på plass, en byggmester og en ledig, like flinke
static void Fart()
{
	int tid[2] = {}; for (int k = 0; k < 2; ++k)
	{
		Bygd g = Tomt(60); const int bo = g.NyFolk("Tor", 14, 13), h = g.Bygg(Slag::Hus, 15, 10); Ting& t = g.ting.at(h); Bygd::Pris(Slag::Hus, t.varer[VED], t.varer[STEIN]); g.laget[VED] = t.varer[VED]; g.laget[STEIN] = t.varer[STEIN]; if (k) g.GiJobb(bo, Jobb::Bygg);
		while (g.ting.at(h).slag == Slag::Tomt && tid[k] < 5 * DOGN) { g.Tikk(); tid[k] += g.Finn(bo)->plan.gjor == Gjor::Arbeid && g.Finn(bo)->plan.begynt; }
	}
	KREV(tid[0] * tall::HJELP_FART > tid[1] * 90 && tid[0] * tall::HJELP_FART < tid[1] * 110, "fart: en som hjelper til, brukte " + std::to_string(tid[0]) + " tikk, og byggmesteren " + std::to_string(tid[1]));
}

// Et barn med lett arbeid og ingenting å bære hjelper ikke til med det som er for voksne
static void Barna()
{
	Bygd g = Tomt(150); const int mor = g.NyFolk("Tor", 14, 13), barn = Juks::NyttBarn(g, mor, 14, 14); Folk& b = *g.Finn(barn); b.alder = skole::SKOLE_FRA + 1; g.VelgDag(barn, skole::Vil::Arbeid, Jobb::Baer);
	for (int x : {15, 21}) { Ting& t = g.ting.at(g.Bygg(Slag::Hus, x, 8)); Bygd::Pris(Slag::Hus, t.varer[VED], t.varer[STEIN]); g.laget[VED] += t.varer[VED]; g.laget[STEIN] += t.varer[STEIN]; }
	int voksen = 0, tungt = 0; for (int i = 0; i < DOGN; ++i) { g.Tikk(); const Folk &m = *g.Finn(mor), &q = *g.Finn(barn); voksen += Hjelper(m) && m.plan.jobb == Jobb::Bygg; tungt += q.plan.gjor == Gjor::Arbeid && !skole::Lett(person::Fag(int(q.plan.jobb))); }
	KREV(g.Finn(barn)->jobb == Jobb::Baer && voksen > 0 && !tungt, "barna: barnet hjalp til med tungt arbeid i " + std::to_string(tungt) + " tikk, og den voksne i " + std::to_string(voksen));
}

static void Fritiden()
{
	Bygd g = Tomt(150); g.NyTing(Slag::Hus, 18, 8, 4, 3); for (int i = 0; i < 12; ++i) g.NyTing(Slag::Tre, 14 + i, 3); const int bo = g.NyFolk("Bo", 8, 8); std::vector<int> v; for (int i = 0; i < 4; ++i) v.push_back(g.NyFolk("F" + std::to_string(i), 9 + i, 9));
	g.Finn(v[0])->partner = v[1]; g.Finn(v[1])->partner = v[0]; g.GiJobb(bo, Jobb::Hogg); const int foer = g.Finn(v[2])->person.ferdighet[int(Jobb::Hogg)] + g.Finn(v[3])->person.ferdighet[int(Jobb::Hogg)]; std::set<Fritid> sett; Bygd to; bool har = false;
	for (int i = 0; i < 6 * DOGN; ++i)
	{
		if (g.Alle(Slag::Tre).empty() && i % 900 == 0)
			for (int x = 14; x < 26; ++x) for (Bygd* b : {&g, &to}) if (b->B && b->KanBygge(Slag::Aaker, x, 3) && !b->Paa(x, 3)) b->NyTing(Slag::Tre, x, 3);
		if (i == DOGN + 700) { const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s, "fritid: lagringen"); har = true; }
		g.Tikk(); if (har && i < 2 * DOGN) { to.Tikk(); if (i == 2 * DOGN - 1) KREV(to.Lagre() == g.Lagre(), "fritid: går annerledes etter lasting"); }
		for (const Folk& f : g.folk) if (f.plan.gjor == Gjor::Ingenting)
		{
			sett.insert(f.fritid); if (f.grunn == Grunn::TrengerOppgave) KREV(g.Gjoremaal(f).find('?') == std::string::npos, "fritid: spør fortsatt hva hen skal gjøre");
			if (f.fritid == Fritid::Stell) KREV(f.partner >= 0, "fritid: steller ved et hus som ikke er deres");
			if (f.fritid == Fritid::Laer) KREV(g.Finn(f.med) || f.med < 0, "fritid: lærer av noen som ikke finnes");
		}
	}
	for (Fritid q : {Fritid::Rusle, Fritid::Sitt, Fritid::Prat, Fritid::Laer, Fritid::Stell}) KREV(sett.count(q), std::string("fritid: ingen gjorde dette: ") + Bygd::Tekst(q));
	const int etter = g.Finn(v[2])->person.ferdighet[int(Jobb::Hogg)] + g.Finn(v[3])->person.ferdighet[int(Jobb::Hogg)]; KREV(etter > foer, "fritid: ingen lærte noe av Bo"); KREV(g.Finn(v[2])->jobb == Jobb::Ingen, "fritid: jobben ble endret");
}

int main() { Mat(); Nok(); Stein(); Fart(); Barna(); Fritiden(); printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
