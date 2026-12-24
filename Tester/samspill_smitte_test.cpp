// clang++ -std=c++20 Tester/samspill_smitte_test.cpp Source/Gardsspill/Kjerne/{Smitte,Isolasjon,Legebok,Gjenreising}.cpp -o /tmp/samspill && /tmp/samspill
#include "../Source/Gardsspill/Kjerne/Smitte.h"
#include "../Source/Gardsspill/Kjerne/Legebok.h"
#include "../Source/Gardsspill/Kjerne/Gjenreising.h"
#include <cstdlib>
#include <iostream>
#include <sstream>

namespace sm = gard::smitte;
namespace iso = gard::isolasjon;
namespace bok = gard::legebok;
namespace gj = gard::gjenreising;
#define KREV(x) do { if (!(x)) { std::cerr << "Linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

// Dager og personer fra 1 passer i alle fire. Familien i hus 10 består av 1 og legen 3.
// Det finnes ingen felles urtetabell. Her er hostemerket knyttet til den oppdiktede Tussefrys.
// Bare Legebok tar ut en urt. Isolasjon avgjør døra og maten. Ingen av dem flytter merkets dager.
constexpr auto PLAGE = bok::Plage::Tussefrys;
constexpr int SIDE = int(PLAGE), URT = int(bok::PLAGE[SIDE].hjelper);
struct Spill
{
	sm::Tilstand merker;
	std::map<int,iso::Hus> hus{{10,{}},{20,{}}};
	bok::Bok bokverk;
	std::array<bok::Erfaring,3> erfaring{};
	std::array<gj::Tvil,3> tvil{};
	int paaLager = 1, urter = 2, spist = 0, brukt = 0;
};
static std::string Lagre(const Spill& s)
{
	std::ostringstream o; Skriv(o,s.merker);
	for (const auto& [id,h] : s.hus) { o << id << ' '; Skriv(o,h); }
	Skriv(o,s.bokverk);
	for (const auto& e : s.erfaring) Skriv(o,e);
	for (const auto& t : s.tvil) Skriv(o,t);
	o << s.paaLager << ' ' << s.urter << ' ' << s.spist << ' ' << s.brukt;
	return o.str();
}
static Spill Last(const Spill& s)
{
	const auto tekst = Lagre(s); std::istringstream i(tekst); Spill ny;
	KREV(Les(i,ny.merker));
	for (auto& [id,h] : ny.hus) { int nr; KREV(i >> nr && nr == id && Les(i,h)); }
	KREV(Les(i,ny.bokverk));
	for (auto& e : ny.erfaring) KREV(Les(i,e));
	for (auto& t : ny.tvil) KREV(Les(i,t));
	KREV(i >> ny.paaLager >> ny.urter >> ny.spist >> ny.brukt);
	KREV(Lagre(ny) == tekst); return ny;
}

static void Dogn(Spill& s, int dag)
{
	const bool a = sm::Hoster(s.merker,1,dag), b = sm::Hoster(s.merker,2,dag);
	const iso::Person en[] = {{-1,-1,-1},{-1,-1,-1}}, to[] = {{-1,-1,-1}};
	iso::Morgen(s.hus.at(10),a,en,99); iso::Morgen(s.hus.at(20),b,to,99);
	KREV((s.hus.at(10).valg == iso::Valg::Stengt) == (dag <= 2));
	KREV((s.hus.at(20).valg == iso::Valg::Stengt) == (dag == 4 || dag == 5));
	const std::vector<sm::En> folk{{1,10},{2,20},{3,10}};
	const auto sted = dag < 4 ? sm::Sted::Besok : sm::Sted::Stell;
	const auto d = sm::Dag(s.merker,dag,folk,s.hus,{{1,2,sted}});
	KREV(s.merker.sist == dag && d.nyBolge == (dag == 4));
	KREV(d.nye == (dag == 3 ? std::vector<int>{2} : std::vector<int>{}));
	KREV(d.hoster == (a ? std::vector<int>{1} : b ? std::vector<int>{2} : std::vector<int>{}));
	KREV(d.hjelper == (b ? std::vector<int>{1} : std::vector<int>{}));

	// Bare den ekstra porsjonen på trappen regnes her. Legg fram to nye til andre bølge.
	if (d.nyBolge) s.paaLager += 2;
	int mangler = 0;
	for (int id : d.hoster)
	{
		const auto m = iso::Mat(s.hus.at(folk.at(id-1).hus),1,0,s.paaLager);
		s.paaLager -= m.paaTrappen; s.spist += m.paaTrappen; mangler += m.mangler;
	}
	KREV(s.paaLager >= 0 && s.paaLager + s.spist == (dag < 4 ? 1 : 3));
	// Manglende måltider går til rådet. Stengte dører er ikke tap av voksne.
	gj::Bygda by{3,3,0,mangler,0};
	KREV(gj::Haster(by) == (dag == 2 ? gj::Behov::Mat : gj::Behov::Ingen));
	for (auto& t : s.tvil)
	{
		KREV(gj::Morgen(t,dag,by,0) == gj::Valg::Blir && t.dag == dag);
		KREV(!gj::Kveld(t,dag,by.voksne));
	}
	// Ett besøk ved første host. Legen i huset skriver. En frisk nabo leser ved neste bølge.
	if (d.forst >= 0 || d.nyBolge)
	{
		const int pasient = d.hoster.at(0), id = d.nyBolge ? d.hjelper.at(0) : 3;
		std::vector<bok::Hjelper> vakt{{id,d.nyBolge ? bok::Rolle::Nabo : bok::Rolle::Lege,false,true,s.erfaring.at(id-1)}};
		bok::Besok besok{pasient,PLAGE}; besok.lager[URT] = s.urter;
		const auto svar = bok::Natt(s.bokverk,vakt,besok,30);
		KREV(svar.hjalp && svar.skrev && svar.leste == d.nyBolge && svar.hjelper == id);
		KREV(int(svar.urt) == URT && svar.brukt == 1);
		s.erfaring.at(id-1) = vakt.front().kan;
		s.urter -= svar.brukt; s.brukt += svar.brukt;
		const auto& side = s.bokverk.sider[SIDE];
		KREV(side.pasient == pasient && side.skrev == id && side.antall == s.brukt);
	}
	KREV(s.urter >= 0 && s.urter + s.brukt == 2);
}

int main()
{
	Spill s; KREV(sm::Start(s.merker,1,1));
	Dogn(s,1); Spill kopi = Last(s);
	for (int dag = 2; dag <= 7; ++dag)
	{
		Dogn(s,dag); Dogn(kopi,dag); KREV(Lagre(s) == Lagre(kopi));
		if (dag == 3 || dag == 4) kopi = Last(kopi);
	}
	KREV(sm::FriskIgjen(s.merker,1,7) && sm::FriskIgjen(s.merker,2,7));
	KREV(s.spist == 3 && s.brukt == 2 && s.erfaring[0].trinn[SIDE] == bok::MED_BOK && s.erfaring[2].trinn[SIDE] == bok::UTEN_BOK);
	std::cout << "To bølger OK. 7 dager, 3 porsjoner, 2 urter, 2 notater.\n";
}
