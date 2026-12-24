#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdlib>
#include <iostream>
#include <string>
using namespace gard;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø 1, linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

// C148 på a7eed45. En rettet feil skal ut av listen. «krav» viser feilstatus også for kjente funn.
static int kjente;
static void Kjent(const char* navn, bool fortsatt)
{
	std::cout << (fortsatt ? "KJENT FEIL: " : "RYDD LISTEN: ") << navn << std::endl;
	KREV(fortsatt); ++kjente;
}

static void Varer(const Bygd& g)
{
	for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0);
}

static void Last(const Bygd& g, Bygd& kopi)
{
	Varer(g); const auto fil = g.Lagre(); KREV(kopi.Last(fil) && kopi.Lagre() == fil); Varer(kopi);
}

static void Bud()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, 1, 41);
	KREV(Juks::Byvenn(g, 0, 60));
	const int id = g.krigsfolk.venner.back().hvem;
	KREV(Juks::Feber(g, id, sykdom::Trinn::Kritisk) && g.Sengeliggende(*g.Finn(id)));
	int ledige = 0;
	for (const Folk& f : g.folk) if (!f.barn && !f.gammel && !g.Sengeliggende(f)) ++ledige;
	KREV(ledige > 0);
	g.aand.konto.poeng = 20;
	const auto tegn = g.SendTegn(tegn::Motiv::IldTre, g.OmAllianse(0));
	const auto p = g.Pakten(0);
	KREV(!tegn.tanker.empty() && p.ja > p.nei);
	std::cout << "Tegn " << tegn.tanker.size() << ", ja " << p.ja << ", nei " << p.nei << ", friske voksne i arbeidsalder " << ledige << std::endl;
	// Bruk samme knapp som allianse_test. Ingen person er valgt av prøven.
	nabo::Bygda vi = g.Vi(); byskjerm::Omgivelser o; o.pakt = [&](int by) { return g.Pakten(by); };
	byskjerm::Valg q; q.side = byskjerm::Ark::Allianse; q.by = 0; byskjerm::Svar u;
	for (const auto& k : byskjerm::Lag(g.utland, vi, g.dagbok, q, o).knapper) if (k.b == 100)
	{
		o.musx = k.x + 5; o.musy = k.y + 5; u = byskjerm::Klikk(g.utland, vi, g.dagbok, q, o);
	}
	g.Gjennomfor(u);
	Kjent("sengeliggende bud", g.Borte(id) && g.Sengeliggende(*g.Borte(id)));
	KREV(g.Ute() == 1 && !g.Finn(id));
	Bygd kopi; Last(g, kopi);
	int dager = 0;
	while (g.Ute() && dager < 6)
	{
		Juks::Fram(g, 1); Juks::Fram(kopi, 1); ++dager;
		KREV(g.Lagre() == kopi.Lagre()); Varer(g);
	}
	std::cout << "Bud " << id << " hjemme etter " << dager << " morgener\n";
	KREV(g.Finn(id) && !g.Borte(id) && !g.Ute());
}

static bool DrapMinne(const Bygd& g, int id, int offer)
{
	if (const auto i = g.minnebok.folk.find(id); i != g.minnebok.folk.end())
		for (const auto& m : i->second)
		{
			const auto& h = g.minnebok.hendt.at(m.nr);
			if (h.slag == minner::Slag::Drap && h.mot.id == offer) return true;
		}
	return false;
}

static void Familie(bool kryss)
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, 1, 41);
	const int x = g.folk.front().x, y = g.folk.front().y;
	const auto ny = [&]() { return Juks::NyVoksen(g,true,false,x,y); };
	const int a = ny(), b = ny(), c = ny(); KREV(a >= 0 && b >= 0 && c >= 0);
	g.Finn(a)->partner = b; g.Finn(b)->partner = a;
	const int eldre = Juks::NyttBarn(g,a,x,y); KREV(eldre >= 0);
	Juks::Eldre(g,eldre,familie::VOKSEN_ALDER); KREV(Juks::Skill(g,a));
	g.Finn(a)->partner = c; g.Finn(c)->partner = a;
	const int liten = Juks::NyttBarn(g,kryss ? c : a,x,y); KREV(liten >= 0);
	KREV(g.Finn(eldre)->mor == a && (kryss ? g.Finn(liten)->far : g.Finn(liten)->mor) == a);
	KREV(Juks::Feber(g, eldre, sykdom::Trinn::Kritisk));
	g.Finn(eldre)->vare = VED; g.Finn(eldre)->antall = 2; g.laget[VED] += 2;
	const auto antall = g.folk.size();
	KREV(Juks::Drep(g,g.folk[0].id,eldre,Juks::Drap::Kjent));
	KREV(g.folk.size()+1 == antall && !g.Finn(eldre) && g.graver.back().hvem.id == eldre);
	Bygd kopi; Last(g,kopi);
	const auto& barn = *kopi.Finn(liten);
	const bool slekt = kopi.Naerheten(barn,eldre) == minner::Naer::Familie, minne = DrapMinne(kopi,liten,eldre);
	std::cout << "Felles forelder " << a << ", ulike felt " << kryss << ", familie " << slekt << ", minne " << minne << ", tap " << barn.person.tap << std::endl;
	if (kryss) Kjent("halvsøsken mister drapsminnet og sorgen", !slekt && !minne && !barn.person.tap);
	else KREV(slekt && minne && barn.person.tap > 0);
}

static void Mur()
{
	Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, 1, 41);
	const auto& baal = g.ting.at(g.Alle(Slag::Baal).front());
	int x = 0, y = 0;
	for (int dy = -8; dy < 9 && !x; ++dy) for (int dx = -8; dx < 9; ++dx)
	{
		const int a = baal.x+dx, b = baal.y+dy;
		if (g.HindringPort(a,b,false) != Byggfeil::Ingen) continue;
		const auto ledig = g.HindringMur({{a,b},{a+1,b}});
		if (ledig[0] == Byggfeil::Ingen && ledig[1] == Byggfeil::Ingen) { x = a; y = b; break; }
	}
	KREV(x && g.ByggMur({{x,y},{x+1,y}}) == 2);
	for (int j = 0; j < 2; ++j) g.GiVarer(g.Paa(x+j,y)->id,VED,1);
	const int id = g.folk.front().id, offer = Juks::Offer(g,id);
	KREV(offer >= 0 && Juks::Feber(g,offer,sykdom::Trinn::Verre));
	auto& f = *g.Finn(offer); f.vare = VED; f.antall = 2; f.tilTomt = g.Paa(x,y)->id; g.laget[VED] += 2;
	Varer(g); const auto antall = g.folk.size();
	KREV(Juks::Drep(g,id,offer,Juks::Drap::Skjult));
	KREV(g.savnede.size() == 1 && g.savnede.front().hvem.id == offer && g.folk.size()+1 == antall);
	Varer(g); const int port = g.ByggPort(x,y,false);
	KREV(port >= 0 && g.ting.at(port).varer[VED] == 2);
	Bygd kopi; Last(g,kopi);
	for (auto* b : {&g,&kopi}) { KREV(b->RivMur({{x,y},{x+1,y}}) == 1); Varer(*b); }
	int dager = 0;
	while (!g.savnede.empty() && dager < feide::FUNNET_SENT)
	{
		Juks::Fram(g,1); Juks::Fram(kopi,1); ++dager;
		Varer(g); KREV(g.Lagre() == kopi.Lagre());
	}
	int graver = 0; for (const auto& grav : g.graver) graver += grav.hvem.id == offer;
	std::cout << "Mur " << x << "," << y << ", funnet etter " << dager << " morgener, graver " << graver << std::endl;
	KREV(!g.Finn(offer) && g.savnede.empty() && graver == 1);
}

int main(int argc, char** argv)
{
	Bud(); Familie(false); Familie(true); Mur();
	std::cout << "Frø 1. Kjente feil: " << kjente << std::endl;
	return argc > 1 && std::string(argv[1]) == "krav" && kjente ? 1 : 0;
}
