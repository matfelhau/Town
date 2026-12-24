// C258. Bygg med Tyveri.cpp, Vitne.cpp, Spor.cpp, Rykte.cpp, Rettssak.cpp og Soning.cpp.
// Dag 5 stjeles én ved. Dag 6 kommer vitnet fram og saken avgjøres. Dag 7 gjøres opp, dag 8 får tyven jobb.
// 1. Tyveri bruker lager-id. Vitne, Spor og Soning bruker person-id. Rettssak::anklaget er tillit, ikke id.
// 2. Kall Spor::Morgen én gang per ny dag. Vitne og Soning tar dagnummer, Spor teller hvert kall.
// 3. Mistanke er poeng uten øvre grense på 100. Retten krever bevis innenfor ±100. Her gir ett poeng
//    ti i bevis opp til 100. Vitnet får tale én gang. Ryktets alvor får ingen egen bevisvekt.
// 4. Retten gir utfall. Koblingen velger selv skadetall og bot. Her svarer én ved til to i Soning.
//    Bare ved er felles vare. Korn og dyr må aldri leses fra samme plass i Tyveri sitt lager.
#include "../Source/Gardsspill/Kjerne/Tyveri.h"
#include "../Source/Gardsspill/Kjerne/Vitne.h"
#include "../Source/Gardsspill/Kjerne/Spor.h"
#include "../Source/Gardsspill/Kjerne/Rykte.h"
#include "../Source/Gardsspill/Kjerne/Rettssak.h"
#include "../Source/Gardsspill/Kjerne/Soning.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace gard;

#define KREV(x) do { if (!(x)) throw std::runtime_error("Linje " + std::to_string(__LINE__) + ": " #x); } while (false)
constexpr int EIER = 11, TYV = 23, VITNE = 31, VENN = 42, DOMMER = 54;
constexpr int RUTE = 203, REDSKAP = 74, VERDI = 2, BOTVED = int(soning::Vare::Ved);
constexpr rettssak::Lov LOV{60,2,5}; // prøveverdier, som bevisvekten og tilliten under
const std::vector<int> her{EIER,TYV,VITNE,VENN,DOMMER};
const std::vector<vitne::Baand> baand{{VITNE,VENN,80},{VENN,TYV,90}};

struct Sak
{
	int dag = 0;
	tyveri::Lager eier{111}, egen{223};
	tyveri::Tilstand tyveri;
	vitne::Sak vitner;
	spor::Sak spor;
	rykte::Historie historie;
	rettssak::Sak rett;
	soning::Sak soning;
};

static std::string Lagre(const Sak& s)
{
	std::ostringstream o; o << s.dag << ' ';
	for (const auto* l : {&s.eier,&s.egen}) { o << l->id << ' '; for (int n : l->varer) o << n << ' '; }
	Skriv(o,s.tyveri); Skriv(o,s.vitner); Skriv(o,s.spor); Skriv(o,s.historie); Skriv(o,s.rett); Skriv(o,s.soning);
	return o.str();
}

static void Last(Sak& s)
{
	const auto lagret = Lagre(s); std::istringstream i(lagret);
	Sak t; KREV(i >> t.dag);
	for (auto* l : {&t.eier,&t.egen}) { KREV(i >> l->id); for (int& n : l->varer) KREV(i >> n); }
	KREV(Les(i,t.tyveri) && Les(i,t.vitner) && Les(i,t.spor) && Les(i,t.historie) && Les(i,t.rett) && Les(i,t.soning));
	KREV(Lagre(t) == lagret); s = t;
}

static void Regnskap(const Sak& s)
{
	for (int v = 0; v < VARER; ++v)
	{
		KREV(s.eier.varer[v] >= 0 && s.egen.varer[v] >= 0);
		KREV(s.eier.varer[v]+s.egen.varer[v] == (v == VED ? 3 : v == STEIN ? 7 : 0));
	}
}

static int Bevis(const spor::Sak& s) { return std::min(rettssak::MAKS,10*spor::Mistanke(s,s.anklaget)); }

static soning::Svar Oppgjor(Sak& s)
{
	soning::Lager egen{}, eier{}; egen[BOTVED] = s.egen.varer[VED]; eier[BOTVED] = s.eier.varer[VED];
	soning::Dagen d; d.her = d.eierHer = true; d.naboer = {{VENN,70,true}};
	const auto svar = soning::Morgen(s.soning,s.dag,d,egen,eier);
	// Soning har alt flyttet veden. Kopier saldoene, ikke trekk svar.flyttet én gang til.
	s.egen.varer[VED] = egen[BOTVED]; s.eier.varer[VED] = eier[BOTVED]; Regnskap(s);
	return svar;
}

static std::string Prov(bool last, unsigned trekk)
{
	Sak s; s.eier.varer[VED] = 3; s.egen.varer[STEIN] = 7;
	for (s.dag = 1; s.dag < 5; ++s.dag)
		KREV(!tyveri::Morgen(s.tyveri,s.dag,{false,false,true},s.eier,s.egen,false).antall);

	// Sett er en observasjon. Vitnet venter med å fortelle til frykten avtar.
	s.vitner = vitne::Hendelse(s.dag,TYV,{{TYV,3,2},{VITNE,4,2,true,60},{VENN,17,4}},baand);
	const auto h = tyveri::Morgen(s.tyveri,s.dag,{false,false,true},s.eier,s.egen,s.vitner.minner.at(VITNE).saa);
	KREV(h.sett && h.fra == s.eier.id && h.til == s.egen.id && h.vare == VED && h.antall == 1);
	KREV(s.vitner.minner.at(VITNE).fortalt == -1 && vitne::GiAlibi(s.vitner,VENN,TYV,her,baand));
	KREV(!vitne::Avslort(s.vitner,VENN));
	KREV(spor::Legg(s.spor,spor::Slag::Fot,TYV,RUTE) && spor::Legg(s.spor,spor::Slag::Borte,TYV,REDSKAP));
	KREV(spor::Let(s.spor,RUTE) == 1 && !spor::Anklag(s.spor,TYV));
	Regnskap(s); if (last) Last(s);
	auto retur = s;
	KREV(tyveri::Natt(retur.tyveri,retur.dag,100,trekk,retur.eier,retur.egen,false).antall == 1);
	KREV(retur.eier.varer[VED] == 3); Regnskap(retur); // ingen utestående ved i denne varianten
	KREV(!tyveri::Natt(s.tyveri,s.dag,0,trekk,s.eier,s.egen,false).antall && s.egen.varer[VED] == 1);

	++s.dag; spor::Morgen(s.spor,true);
	KREV(s.spor.tegn.at(0).funnet && s.spor.tegn.at(1).dager == spor::VARIGHET-1);
	KREV(spor::Undersok(s.spor,REDSKAP) && spor::Anklag(s.spor,TYV));
	const auto saFra = vitne::Morgen(s.vitner,s.dag,her,baand);
	KREV(saFra.size() == 1 && saFra.front() == VITNE && vitne::Avslort(s.vitner,VENN));
	const auto& m = s.vitner.minner.at(VITNE);
	KREV(m.fortalt == s.dag && m.til == VENN && rykte::Start(s.historie,saFra.front(),h.antall));
	KREV(rykte::Fortell(s.historie,{VITNE,m.til,rykte::Sted::Baal,0,true,false},0));
	const bool spredt = rykte::Fortell(s.historie,{m.til,DOMMER,rykte::Sted::Sti,1,true,true},trekk);
	KREV(spredt == (trekk < 30));
	KREV(rykte::Avvik(s.historie,DOMMER) == (spredt ? 1 : -1));

	s.rett.skade = h.antall*VERDI; s.rett.bevis = Bevis(s.spor);
	using enum rettssak::Side; using enum rettssak::Utfall;
	KREV(s.rett.bevis == 40 && rettssak::Hor(s.rett,Klager,50));
	KREV(rettssak::Vurder(s.rett,LOV,false).utfall == Venter);
	KREV(rettssak::Hor(s.rett,Anklaget,50) && rettssak::Vurder(s.rett,LOV,false).utfall == Fri);
	if (last) Last(s);
	KREV(rettssak::Hor(s.rett,Vitne,20) && !rettssak::Hor(s.rett,Vitne,20));
	KREV(rettssak::Vurder(s.rett,LOV,false).utfall == Dom);
	KREV(spor::Oppklar(s.spor,s.vitner.skyldig) && !spor::FeilPerson(s.spor));
	KREV(soning::Start(s.soning,{s.spor.anklaget,EIER,DOMMER,s.dag,s.rett.skade,s.rett.skade}));
	KREV(s.soning.dom.hvem == TYV && soning::Igjen(s.soning) == 2);
	if (last) Last(s);

	++s.dag; const auto svar = Oppgjor(s);
	KREV(svar.ferdig && svar.flyttet[BOTVED] == 1 && s.eier.varer[VED] == 3 && s.egen.varer[STEIN] == 7);
	KREV(s.soning.ferdig == 7 && !soning::Igjen(s.soning) && Oppgjor(s) == soning::Svar{});
	if (last) Last(s);
	++s.dag; KREV(Oppgjor(s).jobbHos == VENN && s.soning.venn == VENN);
	return Lagre(s);
}

int main()
{
	try
	{
		for (unsigned i = 0; i < 100; ++i) KREV(Prov(false,i) == Prov(true,i));
		spor::Sak mange;
		for (int i = 0; i < 51; ++i) KREV(spor::Legg(mange,spor::Slag::Fot,TYV,i) && spor::Let(mange,i) == 1);
		KREV(spor::Anklag(mange,TYV) && spor::Mistanke(mange,TYV) == 102);
		rettssak::Sak rett; rett.bevis = spor::Mistanke(mange,TYV);
		KREV(!rettssak::Hor(rett,rettssak::Side::Klager,50));
		rett.bevis = Bevis(mange); KREV(rettssak::Hor(rett,rettssak::Side::Klager,50));
	}
	catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
	std::cout << "OK: 100 trekk, seks moduler, fire lastinger, tre ved og sju stein i behold\n";
}
