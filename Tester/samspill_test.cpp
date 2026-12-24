// Samme vinterdag, med og uten lasting mellom hendelsene. Kjør fra prosjektroten.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdlib>
#include <iostream>
using namespace gard;

static int tilfelle;
static std::string rekke;
#define KREV(x) do { if (!(x)) { std::cerr << "Tilfelle " << tilfelle << ", " << rekke << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Hel(Bygd& g)
{
	long long varer[VARER]{}; int senger = 0;
	for (const auto& [id,t] : g.ting)
	{
		for (int v = 0; v < VARER; ++v) { KREV(t.varer[v] >= 0); varer[v] += t.varer[v]; }
		if (t.slag == Slag::Hus) { KREV(g.hus.count(id)); senger += husbygg::Senger(g.Huset(id)); }
	}
	KREV(senger == g.Sengene());
	for (const Folk& f : g.folk)
	{
		if (f.antall) { KREV(f.antall > 0 && f.vare >= 0 && f.vare < VARER); varer[f.vare] += f.antall; }
		if (f.partner >= 0) { auto* p = g.Finn(f.partner); KREV(p && p->partner == f.id && p->id != f.id); }
		if (f.barn) { KREV(f.mor != f.far && (g.Finn(f.mor) || g.Finn(f.far))); KREV(f.jobb == Jobb::Ingen); }
		KREV(Gyldig(f.jobb) && Gyldig(f.plan.jobb));
		if (f.plan.gjor == Gjor::Arbeid && f.plan.jobb == Jobb::Bygg)
			{
			// En som er på vei kan ha fått huset ferdig av en annen før han når fram.
			KREV(g.ting.count(f.plan.maal));
			const Ting& t = g.ting.at(f.plan.maal);
			KREV(g.Bygges(t) || (!f.plan.begynt && t.slag == Slag::Hus));
		}
	}
	for (int v = 0; v < VARER; ++v) KREV(varer[v] + g.ISlaget(v) == g.laget[v] - g.brukt[v]);
}

static Bygd Start()
{
	Bygd g; g.Start(40,24); g.tikk = 9 * DOGN;
	g.NyTing(Slag::Baal,18,14); const int l = g.NyTing(Slag::Lager,20,9,3,2);
	g.GiVarer(l,VED,140); g.GiVarer(l,STEIN,100); g.GiVarer(l,KAAL,100);
	g.GiVarer(g.NyTing(Slag::Lager,10,15,3,2),VED,140);
	g.GiVarer(g.NyTing(Slag::Lager,4,15,3,2),VED,140);
	for (int x : {7,12}) g.NyTing(Slag::Hus,x,6,4,3);
	int x = 15; for (const char* navn : {"Ida","Bo","Ned","Ada","Rosa","Tor","Finn"}) { g.NyFolk(navn,x,12); ++x; }
	KREV(Juks::FinnPartner(g,g.folk.front().id) == g.folk[1].id);
	KREV(g.Bygg(Slag::Hus,26,6) >= 0 && g.Tid() == Aarstid::Vinter);
	return g;
}

template<class Vilkaar> static void Vent(Bygd& g, Vilkaar klar)
{
	const int dag = g.Dag();
	while (!klar() && g.Dag() == dag) g.Tikk();
	KREV(g.Dag() == dag && klar());
}

static void Utfor(Bygd& g, char hva)
{
	const int id = g.folk.front().id;
	if (hva == 'B') // fødsel på siste seng
	{
		KREV(g.Sengene() == int(g.folk.size()) + 1);
		const int barn = Juks::Fodsel(g,id);
		KREV(barn >= 0 && g.Finn(barn)->barn && g.Sengene() == int(g.folk.size()));
	}
	if (hva == 'D' || hva == 'R') // byggmester dør, eller bærer drar
	{
		if (hva == 'R') g.NyTing(Slag::Tre,23,13);
		const int arbeider = hva == 'D' ? id : g.folk[3].id;
		KREV(g.GiJobb(arbeider,hva == 'D' ? Jobb::Bygg : Jobb::Hogg));
		Vent(g,[&] { const Folk& f = *g.Finn(arbeider); return hva == 'D' ? f.plan.gjor == Gjor::Arbeid && f.plan.jobb == Jobb::Bygg && f.plan.begynt : f.antall > 0; });
		if (hva == 'D') KREV(Juks::Do(g,arbeider,person::Dodsfall::Angrep));
		else KREV(Juks::Reis(g,arbeider));
		KREV(!g.Finn(arbeider));
	}
	if (hva == 'S') // feber i en sultevinter
	{
		const int syk = g.folk[2].id;
		KREV(Juks::Mat(g,0) == 0 && g.Tid() == Aarstid::Vinter);
		Juks::Sett(g,syk,Juks::Behov::Utsultet);
		KREV(Juks::Feber(g,syk,sykdom::Trinn::Feber));
		KREV(sykdom::Trinnet(g.Finn(syk)->syk) == sykdom::Trinn::Feber);
	}
	if (hva == 'P') // bytt rasjon under et måltid
	{
		if (!g.Mat()) Juks::Mat(g,1);
		const int spiser = g.folk[1].id;
		Juks::Sett(g,spiser,Juks::Behov::Utsultet);
		Vent(g,[&] { const Plan& p = g.Finn(spiser)->plan; return p.gjor == Gjor::Spis && p.begynt; });
		KREV(g.VelgPorsjon(rasjon::Porsjon::Halv) && g.porsjon.valg == rasjon::Porsjon::Halv);
	}
}

static void Spill()
{
	Bygd g = Start(), k = Start(); const int dag = g.Dag();
	for (char h : rekke)
	{
		Utfor(g,h); Utfor(k,h); Hel(g); Hel(k);
		KREV(g.Dag() == dag && g.Lagre() == k.Lagre());
		const auto s = k.Lagre(); Bygd ny; KREV(ny.Last(s) && ny.Lagre() == s); k = std::move(ny);
	}
	const int slutt = dag * DOGN + 100;
	while (g.tikk < slutt)
	{
		g.Tikk(); k.Tikk();
		if (g.tikk % 300 == 0) { Hel(g); Hel(k); KREV(g.Lagre() == k.Lagre()); }
	}
	Hel(g); Hel(k); KREV(g.Lagre() == k.Lagre());
}
int main()
{
	const std::string valg = "DRSP";
	for (char a : "BDRSP") if (a) for (char b : valg) if (b != a)
	{
		rekke = {a,b}; ++tilfelle; Spill();
		for (char c : valg) if (c != a && c != b) { rekke = {a,b,c}; ++tilfelle; Spill(); }
	}
	KREV(tilfelle == 52); std::cout << tilfelle << " kombinasjoner OK\n";
}
