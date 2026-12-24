// C149. Samme tre hus i tjue år. Ingen Bygd og ingen endringer i modulene.
// Bygg med -std=c++20 -I Source/Gardsspill/Kjerne og .cpp-filene nedenfor, også Familie.cpp.
// Marked finnes på claude/marked 4109c8f8. Legg uendrede Marked.{h,cpp} i en midlertidig
// mappe og gi -I for den og ta med Marked.cpp. Uten begge filene utgår bare markedsmålingen.
// Fem funn med frø 6 på a7eed45 og modulene fra C104–106 og 4109c8f8.
// 1. Markedet lar bod 3 starte 60 av 60 ganger. Selv med 20 starter hver blir
//    deltakelsene 40/0/40. Id 5–8 lager bare honning og leker. Alle tre hus lager
//    honning, og uten barn har leker verdi 0. Ingen vil bytte til seg overskuddet.
// 2. Dag 3 tar bryllupet 2 av 108 måltider. 106/36 er bare 2 hele dager. Rekken
//    med 3 gode morgener brytes, så landsby kommer dag 6 mot dag 3 uten festen.
// 3. Dag 12 stopper sultevinteren festen. Dag 13 er første stille dag, men
//    festen går likevel. Reserven på 36 er én matdag, matbidraget er -10 og
//    fisk verdsettes til 378 av 400 ved 12 fisk i et hus med fire voksne.
// 4. Etter tap av seng og varme på dag 61 står en medeier på -20 og en uten
//    andel på -40. Bare den siste passerer grensen for å ville dra (174 dager).
//    Byen beholder trinnet selv om den mangler en seng gjennom alle 180 dagene.
// 5. Samarbeid gir tredje valg dag 60 i stedet for 90. TrygtFiske og MerFisk
//    bruker 27 av 30 prosent, så FiskFort gir 3 av mulige 10. Vi fant ingen
//    helt tapt fordel, og ingen avvik i markedsregnskapet.
// Tallene gjelder de valgte forutsetningene, ikke en frekvens for vanlige byer.
#include "../Source/Gardsspill/Kjerne/Eie.h"
#include "../Source/Gardsspill/Kjerne/Verdi.h"
#include "../Source/Gardsspill/Kjerne/Kunnen.h"
#include "../Source/Gardsspill/Kjerne/Mening.h"
#include "../Source/Gardsspill/Kjerne/Bytrinn.h"
#include "../Source/Gardsspill/Kjerne/Laerling.h"
#include "../Source/Gardsspill/Kjerne/Bryllup.h"
#include "../Source/Gardsspill/Kjerne/Skikker.h"
#if __has_include("Marked.h")
#include "Marked.h"
#define MED_MARKED 1
#else
#define MED_MARKED 0
#endif
#include <array>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace gard;
constexpr int FRO = 6, AAR = skikker::AAR, FOLK = 12, HUS = 3, DAGSBEHOV = 3 * FOLK;
using Husene = std::array<eie::Hus, HUS>;

void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Frø %d: %s\n", FRO, hva); std::exit(1); }
}

#if MED_MARKED
struct Torg
{
	marked::Tilstand m;
	int dager = 0, bytter = 0;
	std::array<int, HUS> foerst{}, handler{};
	void Morgen(const Husene& hus, int dag, bool ruller)
	{
		std::vector<marked::Bod> boder;
		for (const auto& h : hus)
		{
			const int start = 4 * (h.id - 1) + 1;
			boder.push_back({h.id, start + dag % 4, 4, 0});
		}
		const int dato = (dag - 1) % AAR;
		if (dato < 3 * tall::AARSDAGER && dato % tall::AARSDAGER == tall::AARSDAGER / 2)
		{
			// Marked sorterer etter hus og roterer med dag modulo antall boder.
			const int tur = ruller ? dager + 1 : dag;
			++dager; ++foerst[tur % HUS];
			bytter += marked::Marked(m, boder, tur);
			for (const auto& b : m.sist) { ++handler[b.hus - 1]; ++handler[b.tilHus - 1]; }
		}
		if (dato == 3 * tall::AARSDAGER) marked::Slit(m);
		for (auto b : boder) for (int id = 4 * b.hus - 3; id <= 4 * b.hus; ++id)
			if ((dag + id) % marked::HVER == 0) marked::Lag(m, b, id);
		for (int i = 0; i < marked::TING; ++i) Krev(marked::Avvik(m, marked::Kram(i)) == 0, "markedsregnskap");
	}
	void Vis() const
	{
		std::printf("Marked: først %d/%d/%d, %d bytter, deltakelser %d/%d/%d\n",
			foerst[0], foerst[1], foerst[2], bytter, handler[0], handler[1], handler[2]);
	}
};
#endif

struct Elev
{
	person::Person p{};
	kunnen::Kunnen k;
	laerling::Laeretid l;
	int valg = 0, sisteDag = 0, bonus = 0, foerTak = 0;
	void Morgen(int dag, bool sammen)
	{
		constexpr auto fag = person::Fag::Fiske;
		const laerling::Person mester{2, fag, person::MESTER};
		int& f = p.ferdighet[int(fag)];
		const laerling::Person elev{1, fag, f};
		if (dag == 1) Krev(l.Velg(elev, true, {{mester, false, false}}) == 2, "ingen mester");
		f += l.Ov(elev, mester, sammen, 100);
		if (valg < kunnen::VALG && f >= kunnen::GRENSER[valg])
		{
			const auto s = kunnen::Velg(k, fag, p, FRO + 6 * valg);
			kunnen::Kunnen alene; alene.valgt[int(fag)][0] = s;
			foerTak = kunnen::Bonus(alene, s); bonus = kunnen::Bonus(k, s);
			++valg; sisteDag = dag;
		}
	}
};
}

int main()
{
	using namespace gard;
	std::printf("Frø %d, %d dager, %d voksne, %d hus\n", FRO, 20 * AAR, FOLK, HUS);
	Husene hus{};
	bryllup::By by;
	for (int id = 1; id <= FOLK; ++id)
	{
		familie::Person p; p.id = id; by.her.push_back(p);
		auto& h = hus[(id - 1) / 4]; h.id = (id - 1) / 4 + 1; h.eiere.push_back(id);
	}
	bryllup::Plan fest;
	bytrinn::Tilstand trinn, utenFest;
	mening::Tilstand leier, eier;
	skikker::Skikker minne;
	Elev elev, alene;
#if MED_MARKED
	Torg torg, rotasjon;
#endif
	int rykk = 0, uten = 0, dra = 0, beholdt = 0, rolige = 0, vielser = 0;
	for (int dag = 1; dag <= 20 * AAR; ++dag)
	{
		skikker::Morgen(minne, dag);
		// Kontrollert lager ved daggry. Hver vanlig morgen er tre dagers mat tilgjengelig.
		by.sultevinter = dag == AAR;
		by.mat = by.sultevinter ? DAGSBEHOV : dag == AAR + 1 ? DAGSBEHOV + 2 : 3 * DAGSBEHOV;
		if (by.sultevinter) skikker::Merk(minne, skikker::Hendelse::Sultevinter);
		const bool stille = !skikker::Idag(minne).empty();
		rolige += stille;
		if (dag == 1) fest = bryllup::Avtal(by, 1, 2, dag, FRO + 1);
		if (dag == AAR - 1) fest = bryllup::Avtal(by, 5, 6, dag, FRO);
		const bytrinn::By foer{FOLK, dag <= 60 ? FOLK : FOLK - 1, HUS, by.mat / DAGSBEHOV};
		if (bytrinn::Morgen(utenFest, foer, dag)) uten = dag;
		const auto plan = fest;
		const int kost = bryllup::Morgen(fest, by, dag);
		if (kost)
		{
			by.mat -= kost;
			by.her[plan.a - 1].partner = plan.b; by.her[plan.b - 1].partner = plan.a;
			++vielser;
			std::printf("Vielse dag %d (avtalt %d), kost %d, igjen %d, stille dag %d\n", dag, plan.dag, kost, by.mat, int(stille));
		}
		auto etter = foer; etter.matdager = by.mat / DAGSBEHOV;
		if (bytrinn::Morgen(trinn, etter, dag)) rykk = dag;
		if (dag == 3 || dag == AAR + 1)
		{
			const int pris = verdi::Verdi(FISK, {by.mat / HUS, 4, 0});
			const auto bidrag = mening::Regnskap({etter.matdager});
			std::printf("Dag %d: %d hele matdager, fisk i husstand på fire %d, matbidrag %+d\n", dag, etter.matdager, pris, bidrag[int(mening::Sak::Mat)]);
		}
		// Etter fem år mister én beboer senga og eierandelen. Kontrollpersonen beholder andelen.
		if (dag == 61) Krev(eie::Flytt(hus[0], {2, 3, 4}, dag), "eierskifte");
		mening::Forhold f{etter.matdager, dag <= 60, dag <= 60, 0, 0, eie::EierAv(hus[0], 1), 40, true};
		mening::Morgen(leier, f); f.bosted = true; mening::Morgen(eier, f);
		dra += mening::VilDra(leier); beholdt += mening::VilDra(eier);
		elev.Morgen(dag, true); alene.Morgen(dag, false);
#if MED_MARKED
		torg.Morgen(hus, dag, false); rotasjon.Morgen(hus, dag, true);
#endif
	}
	std::printf("Opprykk med/uten fest dag %d/%d. Vielser %d, stille dager %d\n", rykk, uten, vielser, rolige);
	std::printf("Mening uten/med andel %d/%d, dager med ønske om å dra %d/%d\n", leier.mening, eier.mening, dra, beholdt);
	std::printf("Tredje valg sammen/alene dag %d/%d, bonus alene %d, faktisk %d\n", elev.sisteDag, alene.sisteDag, elev.foerTak, elev.bonus);
#if MED_MARKED
	torg.Vis(); rotasjon.Vis();
#else
	std::puts("Marked.h mangler. Målingen av markedet er utelatt.");
#endif
	Krev(vielser == 2 && rykk && uten && elev.valg == 3 && alene.valg == 3, "ufullstendig måling");
}
