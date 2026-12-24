// Prøver vernereglene i Utviklingsplan.md, også unntaket for krig.
// g++ -std=c++20 -O2 -pthread Tester/vern_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/vern && /tmp/vern
#include "../Source/Gardsspill/Kjerne/Feide.h"
#include "../Source/Gardsspill/Kjerne/Herjing.h"
#include "../Source/Gardsspill/Kjerne/Livslop.h"
#include "../Source/Gardsspill/Kjerne/Sykdom.h"
#include "../Source/Gardsspill/Kjerne/Ulv.h"
#include <cstdio>
#include <cstdlib>
using namespace gard;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Vern: %s\n", hva); std::exit(1); }
}

static void Par()
{
	using namespace familie;
	for (int alder = 0; alder <= VOKSEN_ALDER; ++alder)
	{
		Folkeliste folk(2); folk[0].id = 1; folk[0].alder = ALDER_VOKSEN;
		auto& ung = folk[1]; ung.id = 2; ung.barn = true; ung.alder = alder;
		const bool voksen = alder == VOKSEN_ALDER;
		Krev(BlirVoksen(ung) == voksen, "feil dag for å bli voksen");
		if (voksen) ung.barn = false;
		Krev(KanBliPar(folk, 1, 2) == voksen && KanBliPar(folk, 2, 1) == voksen, "barn i par");
		// Selv en uriktig partneroppføring skal stoppes før noen får barn.
		folk[0].partner = 2; ung.partner = 1;
		Krev(KanFaaBarn(folk, 1, 2, 1, 1000, false) == voksen && KanFaaBarn(folk, 2, 1, 1, 1000, false) == voksen, "barn som forelder");
	}
}

static void SisteVoksne(int voksne)
{
	// Flere barn enn voksne. Teller noen hoder i stedet for voksne, forsvinner vernet.
	const int n = voksne + 4;
	for (bool sult : {true, false})
	{
		std::vector<livslop::Liv> liv(n); std::vector<person::Person> folk(n); std::vector<livslop::En> alle;
		for (int i = 0; i < n; ++i)
			alle.push_back({i, &liv[i], &folk[i], {i >= voksne, i >= voksne ? 0 : familie::ALDER_VOKSEN, 0, sult ? DOGN : 0, sult ? 0 : DOGN}});
		for (int dag = 1; dag <= livslop::KRITISK + 2; ++dag)
		{
			const auto m = livslop::NyMorgen(alle, dag);
			if (voksne == 2) Krev(m.dod < 0, sult ? "de to siste voksne ved sult" : "de to siste voksne ved kulde");
			else if (dag > livslop::KRITISK)
			{
				Krev(m.dod >= 0 && m.dod < voksne && m.av == (sult ? person::Dodsfall::Sult : person::Dodsfall::Kulde), "tre voksne, feil offer eller årsak");
				break;
			}
			else Krev(m.dod < 0, "sult eller kulde før varslene");
		}
	}

	std::vector<sykdom::Syk> syke(n); std::vector<person::Person> folk(n); std::vector<sykdom::En> alle;
	for (int i = 0; i < n; ++i)
	{
		sykdom::Dogn d; d.barn = i >= voksne; d.kald = d.sulten = true;
		syke[i] = {sykdom::FULL, 6, 3, 0, true};
		alle.push_back({i, &syke[i], &folk[i], d});
	}
	const auto m = sykdom::NyMorgen(alle, {}, 1);
	Krev(voksne == 2 ? m.dod < 0 : m.dod >= 0 && m.dod < voksne, "feber, de to siste voksne eller barn før voksne");
}

static bool Drap(int barn, uint32_t fro)
{
	std::vector<person::Person> folk(6); std::vector<feide::En> alle; feide::Feider f;
	for (int id = 1; id <= 6; ++id)
	{
		feide::En e; e.id = id; e.voksen = id != barn; e.hvem = &folk[id - 1]; e.navn = "N" + std::to_string(id); alle.push_back(e);
	}
	person::Endre(folk[0], 2, alle[1].navn, -95, person::Aarsak::Sjalusi, 1);
	alle[0].naer = {2}; alle[0].humor = 10;
	for (int dag = 1; dag <= 60; ++dag)
	{
		for (auto& p : folk) person::NyDag(p, dag);
		const auto m = feide::NyMorgen(f, alle, dag, {}, fro * 7919u + dag);
		if (m.dod >= 0) return true;
	}
	return false;
}

static void Ulv()
{
	using namespace ulv;
	Land l{0, 0, 9, 9, std::vector<uint8_t>(81)}; const auto lys = Lyskart(l, {});
	for (bool barn : {true, false})
	{
		En e; e.id = 1; e.rolle = barn ? Rolle::Barn : Rolle::Voksen; e.x = 4; e.y = 5; e.helse = 1;
		Naa n; n.land = &l; n.lys = &lys; n.tapbare = 1; n.folk = {e};
		Ulvene u; u.ute = true; u.ulver.resize(1); u.ulver[0].x = u.ulver[0].y = 4;
		std::vector<Hendelse> ut; Tikk(u, n, ut);
		Krev(barn ? u.rapport.drept < 0 && !u.rapport.bitt : u.rapport.drept == e.id, "ulven og den som står nærmest");
		for (auto h : ut) if (barn) Krev(h.slag != Hendelse::Drept && h.slag != Hendelse::Bitt, "ulv rammet barn");
	}
}

static void Krig()
{
	using namespace herjing;
	// Her kan også barn og gamle dø. Alle er allerede falt og ingen kan hjelpe.
	Slag s = NyttSlag(12, 12, 1); s.minst = tall::MINST_FOLK;
	for (Rolle r : {Rolle::Barn, Rolle::Gammel, Rolle::Voksen, Rolle::Vakt, Rolle::Voksen})
	{
		Kar k; k.rolle = r; k.id = int(s.folk.size()) + 1; k.x = k.id; k.y = 4;
		k.liv = 0; k.stand = Stand::Nede; k.nede = BLOR - 1; s.folk.push_back(k);
	}
	Start(s, false); Tikk(s);
	Krev(s.folk[0].stand == Stand::Dod && s.folk[1].stand == Stand::Dod, "krig har eget vern for barn og gamle");
	int igjen = 0;
	for (const Kar& k : s.folk) if (k.rolle == Rolle::Voksen || k.rolle == Rolle::Vakt) igjen += k.stand != Stand::Dod;
	Krev(igjen == 2, "to voksne skal overleve i krig");
}

int main()
{
	Par(); SisteVoksne(2); SisteVoksne(3); Ulv(); Krig();
	int drap = 0;
	for (uint32_t fro = 1; fro <= 32; ++fro)
	{
		drap += Drap(-1, fro);
		Krev(!Drap(2, fro), "barn som offer for drap");
		Krev(!Drap(1, fro), "barn som drapsmann");
	}
	Krev(drap > 0, "ingen drap mellom voksne i kontrollen");
	std::printf("Vern: par, sult, kulde, feber, ulv, krig og drap. %d drap i kontrollen med voksne.\n", drap);
}
