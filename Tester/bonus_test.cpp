// Fordelene folk velger når de blir flinke: at de virker i arbeidet, at regnskapet stemmer, og at de overlever lagring. Selve valgene prøves i kunnen_test og kunnenkobling_test.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
using namespace gard;
static long long sjekker = 0; static int feil = 0;
static void KREV(bool ok, const std::string& s) { ++sjekker; if (!ok) { ++feil; printf("FEIL %s\n", s.c_str()); } }
static bool Regnskap(const Bygd& g) { for (int v = 0; v < VARER; ++v) if (Juks::Avvik(g, Vare(v))) return false; return true; }

static Bygd Tomt()
{
	Bygd g; g.Start(40, 30); g.NyTing(Slag::Baal, 20, 14); g.GiVarer(g.NyTing(Slag::Lager, 16, 10, 3, 2), KAAL, 60); return g;
}
static Folk& En(Bygd& g, Jobb j, kunnen::Slag s) // en som er midt på treet i alt annet
{
	Folk& f = *g.Finn(g.NyFolk("Tor", 14, 14)); f.person = person::Person(); f.jobb = j; if (s != kunnen::Slag::Ingen) g.fordeler.folk[f.id].valgt[size_t(Bygd::Faget(j))][0] = s; return f;
}
static void Fart()
{
	using K = kunnen::Slag;
	for (const auto& [j, s] : {std::pair{Jobb::Hogg, K::HoggFort}, {Jobb::Gruve, K::GravFort}, {Jobb::Fiske, K::FiskFort}, {Jobb::Bygg, K::ByggFort}, {Jobb::Sank, K::SankFort}, {Jobb::Smi, K::SmiFort}})
	{
		Bygd g = Tomt(); Folk& f = En(g, j, s); f.plan.jobb = j; KREV(g.Fartsbonus(f, nullptr) == g.Bonus(f, s) && g.Bonus(f, s) > 0, std::string("fart: ") + kunnen::Navn(s));
		for (Jobb k : {Jobb::Hogg, Jobb::Gruve, Jobb::Fiske, Jobb::Bygg, Jobb::Sank}) if (k != j) { f.plan.jobb = k; KREV(!g.Fartsbonus(f, nullptr), "fart: fordelen virker i et annet fag"); }
	}
	Bygd g = Tomt(); Folk& f = En(g, Jobb::Dyrk, K::VannFort); f.plan.jobb = Jobb::Dyrk; Ting t; t.slag = Slag::Aaker; KREV(!g.Fartsbonus(f, &t), "vanning: virker når hen sår"); t.saadd = 1; KREV(g.Fartsbonus(f, &t) == 10, "vanning: virker ikke"); f.plan.antall = 2; KREV(!g.Fartsbonus(f, &t), "vanning: virker når hen høster");
	Folk& b = En(g, Jobb::Baer, K::MerLast); const int med = g.Baerer(b); b.jobb = Jobb::Hogg; KREV(med > g.Baerer(b), "last: bæreren bærer ikke mer");
}
// Det en får ut av det samme arbeidet, med og uten fordelen
static void Mer()
{
	Bygd g = Tomt(); Folk& f = En(g, Jobb::Dyrk, kunnen::Slag::StorreHost); long long sum = 0; for (int i = 0; i < 20000; ++i) sum += g.Mer(f, kunnen::Slag::StorreHost, tall::GIR_KAAL);
	const double snitt = double(sum) / 20000 / tall::GIR_KAAL; KREV(snitt > 1.11 && snitt < 1.13, "høsten: " + std::to_string(snitt)); const auto fro = g.Lagre(); KREV(g.Mer(f, kunnen::Slag::MerVed, 4) == 4 && !g.Sparer(f, kunnen::Slag::SparOks) && g.Lagre() == fro, "uten fordelen: noe endret seg");
}
static void Bygging()
{
	int spart = 0, hus = 0;
	for (int fro = 1; fro <= 12; ++fro) for (const auto s : {kunnen::Slag::SparVed, kunnen::Slag::Ingen})
	{
		Bygd g = Tomt(); for (int i = 0; i < fro; ++i) g.Tikk(); const int id = En(g, Jobb::Bygg, s).id; Ting& t = g.ting.at(g.Bygg(Slag::Hus, 24, 8)); int ved = 0, stein = 0; Bygd::Pris(Slag::Hus, ved, stein); const int tomt = t.id; g.GiVarer(tomt, VED, ved); g.GiVarer(tomt, STEIN, stein);
		for (int i = 0; i < 2 * DOGN && g.ting.at(tomt).slag == Slag::Tomt; ++i) { g.Tikk(); g.hendelser.clear(); KREV(Regnskap(g), "bygging: varene stemmer ikke"); }
		const bool ferdig = g.ting.at(tomt).slag == Slag::Hus; KREV(ferdig, "bygging: huset ble ikke ferdig"); hus += ferdig; const long long igjen = ved - g.brukt[VED];
		if (s == kunnen::Slag::Ingen) KREV(!igjen, "bygging: ved til overs uten fordelen"); else spart += int(igjen); KREV(g.Finn(id) && igjen >= 0 && igjen <= ved * 12 / 100 + 1, "bygging: for mye til overs, " + std::to_string(igjen));
	}
	KREV(spart > 0 && hus == 24, "bygging: ingen sparte ved");
}
// Hele bygder: valgene er alltid noe som virker, ferdigheten og tallet på skjermen er samme sett, regnskapet stemmer, og en lastet bygd går likt videre
static void Verdener(bool stor)
{
	int valg = 0, meldt = 0;
	for (uint32_t fro = 1; fro <= (stor ? 2u : 6u); ++fro)
	{
		Bygd g, h; if (stor) Juks::Lag(g, Juks::Oppsett::Stor, fro); else g.NyVerden(fro * 7919u); Provespiller p, q; const int dager = stor ? 6 : 4 * AARSDAGER; bool lastet = false; const std::string her = (stor ? "stor " : "verden ") + std::to_string(fro);
		for (int i = 0; i < dager * DOGN; ++i)
		{
			p.Tikk(g, 100); g.Tikk(); for (const Hendelse& e : g.hendelser) if (e.slag == Hendelse::Fordel) { ++meldt; KREV(!e.tekst.empty() && g.Finn(e.folk), her + ": tom beskjed"); } g.hendelser.clear();
			if (lastet) { q.Tikk(h, 100); h.Tikk(); h.hendelser.clear(); }
			if (i == dager * DOGN / 2) { lastet = h.Last(g.Lagre()); q = p; KREV(lastet && h.fordeler.folk == g.fordeler.folk, her + ": fordelene ble ikke lastet"); }
			if (i % 500) continue;
			KREV(Regnskap(g), her + ": varene stemmer ikke"); if (lastet && i % DOGN == 0) KREV(g.Lagre() == h.Lagre(), her + ": den lastede går annerledes, dag " + std::to_string(g.Dag()));
			for (const Folk& f : g.folk) if (!f.barn) for (int j = 1; j < int(Jobb::Antall); ++j) if (const int fag = int(Bygd::Faget(Jobb(j)))) KREV(f.evne[j] == 100 + f.person.ferdighet[fag] / 100, her + ": " + f.navn + " har to ulike tall for " + Bygd::Tekst(Jobb(j)));
		}
		for (const auto& [id, k] : g.fordeler.folk) for (const auto& fag : k.valgt) for (const auto s : fag) if (s != kunnen::Slag::Ingen) { ++valg; KREV(kunnen::Virker(s), her + ": valgte noe som ikke virker"); }
	}
	printf("%s: %d valg, %d beskjeder\n", stor ? "stor" : "ny", valg, meldt); KREV(valg > 0, "ingen valgte noe");
}
int main() { Fart(); Mer(); Bygging(); Verdener(false); Verdener(true); printf("bonus: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
