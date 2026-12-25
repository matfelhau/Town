// Reglene om samfunnet koblet til bygda: bytrinnene, hvem som eier husene, og hva folk synes om byen. Selve reglene prøves i bytrinn_test, eie_test og mening_test. Her prøves det at bygda melder riktig, at alt lagres, og at resten av spillet går helt likt.
//   g++ -std=c++20 -O2 -pthread Tester/samfunn_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/samfunn && /tmp/samfunn
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <string>
using namespace gard; using bytrinn::Trinn;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static bool Likt(const Bygd& g) { Bygd k; const std::string s = g.Lagre(); return k.Last(s) && k.Lagre() == s; }
static bool Har(const Bygd& g, const char* del) { return g.Lagre().find(std::string("DEL ") + del + " ") != std::string::npos; }
static void Glem(Bygd& g) { g.bytrinnet = {}; g.eiere.clear(); g.meninger.clear(); g.marked = {}; g.samlinger = {}; g.rykte = {}; } // som om systemene ikke fantes

/** Ingen døde eller borte eier noe, og bare ferdige hus har en eier. */
static void Eierne(Bygd& g, const std::string& hvor)
{
	for (const auto& [id, h] : g.eiere)
	{
		const auto t = g.ting.find(id); Krev(t != g.ting.end() && t->second.slag == Slag::Hus && h.id == id && !h.eiere.empty(), hvor + ": noe som ikke er et hus, har en eier");
		for (const int e : h.eiere) Krev(g.Finn(e) || g.Borte(e), hvor + ": en som er borte, eier et hus");
	}
	for (const auto& m : g.meninger) { const Folk* f = g.Finn(m.first); if (!f) f = g.Borte(m.first); Krev(f && !f->barn, hvor + ": en som er borte, eller et barn, mener noe"); }
}

/** Den samme bygda med og uten systemene. Alt annet skal være helt likt. */
static void SammeSpill()
{
	for (int fro = 1; fro <= 2; ++fro)
	{
		Bygd a, b; a.NyVerden(uint32_t(fro) * 7919u); b.NyVerden(uint32_t(fro) * 7919u); a.veivekst.neste = b.veivekst.neste = 1 << 29; /* folk legger steinvei først i landsbyen, så veiene ville vært ulike. De prøves i veivekst_test */ Provespiller p, q; const std::string hvor = "verden " + std::to_string(fro); Krev(!Har(a, "BYTRINN") && !Har(a, "EIE") && !Har(a, "MENING"), hvor + ": en ny bygd lagrer noe den ikke har");
		for (int t = 0; t < 4 * person::AAR * DOGN; ++t)
		{
			p.Tikk(a, 100); q.Tikk(b, 100); a.Tikk(); b.Tikk(); a.hendelser.clear(); b.hendelser.clear(); Glem(b); a.marked = {}; a.samlinger = {}; a.styret = {}; b.styret = {}; /* markedet, samlingene og den som styrer endrer hva folk gjør, og prøves i marked_test, samling_test og styring_test */
			if (t % (3 * DOGN) == 700) { Krev(Likt(a), hvor + ": lagringen ble endret"); Eierne(a, hvor); Bygd c; Krev(c.Last(a.Lagre()), hvor + ": kan ikke lastes"); Glem(c); Krev(c.Lagre() == b.Lagre(), hvor + ": spillet går annerledes dag " + std::to_string(a.Dag())); }
		}
	}
}

/** Fra leir til landsby: tre morgener på rad, én beskjed, og ingen vei tilbake. */
static void Trinnene()
{
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; int meldt = 0; std::string tekst; const auto morgen = [&] { Juks::Mat(g, 20); const int d = g.Dag(); while (g.Dag() == d) { g.Tikk(); for (const auto& h : g.hendelser) if (h.slag == Hendelse::Trinn) { ++meldt; tekst = h.tekst; } g.hendelser.clear(); } };
	Krev(g.bytrinnet.trinn == bytrinn::Trinn::Leir && !bytrinn::Mangler(bytrinn::Neste(g.bytrinnet.trinn, g.TilTrinn())).empty(), "en ny bygd er en leir som mangler noe");
	for (int i = 0; i < 12; ++i) g.NyFolk("F" + std::to_string(i), x, y); morgen(); morgen(); morgen(); Krev(!meldt && g.bytrinnet.trinn == bytrinn::Trinn::Leir, "opprykk uten hus og senger");
	for (int k = 3; k < 40 && int(g.Alle(Slag::Hus).size()) < 6; ++k) for (int s = -k; s <= k && int(g.Alle(Slag::Hus).size()) < 6; s += 4) for (const int o : {-k, k}) if (g.KanBygge(Slag::Hus, x + s, y + o)) { int b = 1, h = 1; Bygd::Storrelse(Slag::Hus, b, h); g.NyTing(Slag::Hus, x + s, y + o, b, h); }
	const bytrinn::By naa = g.TilTrinn(); printf("  %d folk, %d hus og %d senger\n", naa.folk, naa.hus, naa.senger); Krev(naa.hus == 6 && naa.senger >= 12, "husene telles ikke");
	morgen(); morgen(); Krev(!meldt && g.bytrinnet.dager == 2 && Har(g, "BYTRINN") && Likt(g), "to gode morgener er ikke nok, og de lagres"); { Bygd k; Krev(k.Last(g.Lagre()) && k.bytrinnet.dager == 2, "ventetiden ble borte i lagringen"); g = k; }
	morgen(); Krev(meldt == 1 && g.bytrinnet.trinn == bytrinn::Trinn::Landsby && tekst == "Our camp has grown into a village", "ingen beskjed om landsbyen: " + tekst); morgen(); morgen(); Krev(meldt == 1, "samme beskjed to ganger");
	while (g.folk.size() > 3) Krev(Juks::Fjern(g, g.folk.back().id), "kan ikke fjernes"); morgen(); Krev(g.bytrinnet.trinn == bytrinn::Trinn::Landsby && bytrinn::Truet(g.bytrinnet.trinn, g.TilTrinn()) && Likt(g), "landsbyen falt tilbake");
}

/** Et par flytter inn, får et barn, og huset går i arv: til den andre, så barnet, og til slutt tilbake til bygda. */
static void Arven()
{
	const auto morgen = [](Bygd& g) { Juks::Mat(g, 20); Juks::Ved(g, 5); const int d = g.Dag(); while (g.Dag() == d) g.Tikk(); g.hendelser.clear(); };
	const auto eier = [](const Bygd& g, int hus) { const auto i = g.eiere.find(hus); return i == g.eiere.end() ? std::vector<int>() : i->second.eiere; };
	for (const bool drar : {false, true})
	{
		Bygd g; g.NyVerden(7919u); const std::string hvor = drar ? "drar" : "dør"; const int x = g.folk[0].x, y = g.folk[0].y;
		int hus = -1; for (int k = 3; k < 30 && hus < 0; ++k) if (g.KanBygge(Slag::Hus, x + k, y)) hus = Juks::Sett(g, Slag::Hus, x + k, y); Krev(hus >= 0, "ikke plass til huset"); morgen(g); Krev(g.eiere.empty(), "et hus uten familie er felles");
		int a = -1, b = -1; for (const Folk& f : g.folk) if (!f.barn) { a = f.id; b = Juks::FinnPartner(g, a); if (b >= 0) break; } Krev(b >= 0, "ingen ble et par"); morgen(g);
		Krev(eier(g, hus) == std::vector<int>{std::min(a, b), std::max(a, b)} && Har(g, "EIE") && Likt(g), hvor + ": paret eier ikke huset sitt"); const int siden = g.eiere.at(hus).siden; Krev(siden == g.Dag(), "feil dag");
		const int barn = Juks::NyttBarn(g, a, x, y); morgen(g); Krev(barn >= 0 && eier(g, hus).size() == 2 && g.eiere.at(hus).siden == siden, hvor + ": barnet eier med foreldrene");
		const auto vekk = [&](int id) { Krev(drar ? Juks::Fjern(g, id) : Juks::Do(g, id, person::Dodsfall::Alder), hvor + ": gikk ikke"); };
		vekk(a); Krev(eier(g, hus) == std::vector<int>{b} && Likt(g), hvor + ": den andre arvet ikke"); morgen(g); Krev(eier(g, hus) == std::vector<int>{b}, hvor + ": enken mistet huset");
		vekk(b); if (drar) Krev(!g.Finn(barn) && eier(g, hus).empty(), "barnet som ble med, eier fortsatt"); // barnet følger den siste
		else { Krev(eier(g, hus) == std::vector<int>{barn} && Likt(g), "barnet arvet ikke"); morgen(g); morgen(g); Krev(eier(g, hus) == std::vector<int>{barn}, "barnet mistet arven"); vekk(barn); Krev(eier(g, hus).empty() && !Har(g, "EIE") && Likt(g), "et hus uten arvinger ble ikke felles"); }
	}
	// søsken arver når det ikke er noen nærmere, og et hus som rives, har ingen eier
	Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y, mor = g.folk[0].id, s = Juks::NyttBarn(g, mor, x, y); int hus = -1; for (int k = 3; k < 30 && hus < 0; ++k) if (g.KanBygge(Slag::Hus, x + k, y)) hus = Juks::Sett(g, Slag::Hus, x + k, y);
	morgen(g); const int t = Juks::NyttBarn(g, mor, x, y); morgen(g); Krev(eier(g, hus) == std::vector<int>{mor}, "en mor med to barn eier huset"); Juks::Do(g, mor, person::Dodsfall::Alder); Krev(eier(g, hus) == std::vector<int>{s, t}, "søsknene deler ikke arven"); Juks::Do(g, s, person::Dodsfall::Alder); Krev(eier(g, hus) == std::vector<int>{t}, "den andre overtok ikke");
	std::string skadd = g.Lagre(); const auto del = skadd.find("DEL EIE "); Krev(del != std::string::npos, "mangler delen"); const std::string dod = " " + std::to_string(t) + " "; const auto p = skadd.rfind(dod); if (p != std::string::npos && p > del) { skadd.replace(p, dod.size(), " " + std::string(dod.size() - 2, '9') + " "); Bygd k; Krev(!k.Last(skadd), "en eier som ikke finnes, ble godtatt"); }
	const Ting& h = g.ting.at(hus); Juks::Rydd(g, h.x, h.y); Krev(!g.ting.count(hus) && !g.eiere.count(hus) && Likt(g), "et hus som er borte, har fortsatt en eier");
}

/** Alle voksne mener noe hver morgen, og grunnene stemmer med det som skjer i bygda. */
static void Meningene()
{
	using mening::Sak; Bygd g; g.NyVerden(7919u); const int x = g.folk[0].x, y = g.folk[0].y; const auto morgen = [&](int mat) { const int d = g.Dag(); while (g.Dag() == d) { Juks::Mat(g, mat); g.Tikk(); } g.hendelser.clear(); };
	const auto poeng = [&](int id, Sak s) { return g.meninger.at(id).bidrag[size_t(s)]; }; const int a = g.folk[0].id, barn = Juks::NyttBarn(g, a, x, y); morgen(20);
	Krev(g.meninger.size() == g.folk.size() - 1 && !g.meninger.count(barn) && Har(g, "MENING") && Likt(g), "alle voksne, og bare de, skal mene noe"); Krev(poeng(a, Sak::Mat) > 0 && poeng(a, Sak::Hjem) < 0 && poeng(a, Sak::Vei) == 0 && poeng(a, Sak::Sorg) == 0 && poeng(a, Sak::Rett) > 0, "feil grunner den første morgenen");
	int hus = -1; for (int k = 3; k < 30 && hus < 0; ++k) if (g.KanBygge(Slag::Hus, x + k, y)) hus = Juks::Sett(g, Slag::Hus, x + k, y); const int foer = g.meninger.at(a).mening; morgen(20); Krev(poeng(a, Sak::Hjem) > 0 && poeng(a, Sak::Seng) > 0 && g.meninger.at(a).mening > foer, "et eget hus gjorde det ikke bedre");
	int b = -1; for (const Folk& f : g.folk) if (!f.barn && f.id != a) b = f.id; const int c = [&] { for (const Folk& f : g.folk) if (!f.barn && f.id != a && f.id != b) return f.id; return -1; }(); Juks::Porsjon(g, rasjon::Porsjon::BarnaForst); Juks::Do(g, b, person::Dodsfall::Alder); Krev(!g.meninger.count(b) && Likt(g), "en død mener noe"); morgen(1);
	Krev(poeng(a, Sak::Sorg) < 0 && poeng(a, Sak::Mat) < 0 && poeng(a, Sak::Rett) > 0 && poeng(c, Sak::Rett) < 0, "dødsfall, lite mat og urettferdig mat synes ikke"); const auto o = g.Bymening(); Krev(o.antall > 0 && *o.vanligst.tekst && o.snitt >= -100 && o.snitt <= 100, "ingen oversikt over byen");
}

int main() { SammeSpill(); Trinnene(); Arven(); Meningene(); printf("SAMFUNN: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
