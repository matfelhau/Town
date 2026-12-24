#include "../Source/Gardsspill/Kjerne/Vaerkobling.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <array>
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
using V = vaer::Slag;
using Klokke = std::chrono::steady_clock;
static constexpr int AAR = 4 * AARSDAGER;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static std::string Lagre(const vaer::Tilstand& t)
{
	std::ostringstream s; vaer::Skriv(s, t); return s.str();
}

static void Last(vaer::Tilstand& t)
{
	std::istringstream s(Lagre(t)); t = {};
	Krev(vaer::Les(s, t), "lasting av vaer");
}

// Samme åker vannes med like mange tikk igjen hver dag. Høst ved kveld, så igjen neste dag.
struct Aaker
{
	int mengde = 0, kaal = 0;
	void Dag(bool vinter, int vekst)
	{
		if (vinter) { mengde = 0; return; }
		mengde += vekst;
		if (mengde >= Bygd::Moden()) { kaal += tall::GIR_KAAL; mengde = 0; }
	}
};

static void Tiaar(int fro)
{
	Bygd g; g.NyVerden(fro, 5);
	vaer::Tilstand t, fasit;
	std::array<int, int(V::Antall)> ny{};
	std::array<int, int(Vaer::Antall)> naa{};
	Aaker vanlig, med, tidlig;
	for (int dag = 1; dag <= 10 * AAR; ++dag)
	{
		if (dag > 1) Juks::Fram(g, 1);
		const auto d = vaer::Morgen(t, g);
		Krev(d.varsel == vaer::Varsel(t, int(g.Tid(dag + 1))), "varsel i neste aarstid");
		Krev(d == vaer::Morgen(fasit, g) && Lagre(t) == Lagre(fasit), "ulik fortsettelse");
		Krev(d.registrert == g.teller.vaer, "teller");
		Krev(g.Dag() == dag && t.dag == dag && d == vaer::Morgen(t, g), "to trekk samme dag");
		++ny[int(d.forslag)]; ++naa[int(d.registrert)];
		const bool vinter = g.Tid() == Aarstid::Vinter;
		const int tid = Bygd::Moden();
		const int vekst = vaer::Vekst(d, DOGN - tid, DOGN);
		Krev(vekst == (vinter ? 0 : tid * vaer::Virkning(t).vekst / 100), "sesong eller vekst");
		vanlig.Dag(vinter, tid); med.Dag(vinter, vekst);
		tidlig.Dag(vinter, vaer::Vekst(d, DOGN - 5000, DOGN));
		if (dag == 5 * AAR) Last(t);
	}
	std::cout << fro;
	for (int n : naa) std::cout << ',' << n;
	for (int n : ny) std::cout << ',' << n;
	std::cout << ',' << vanlig.kaal << ',' << med.kaal << ',' << tidlig.kaal << std::endl;
}

// Her går alle tikk i to uavhengige bygder. Bare den ene leses av koblingen.
static void Spill(int fro, int dager, Klokke::time_point frist)
{
	Bygd med, uten; med.NyVerden(fro, 5); uten.NyVerden(fro, 5);
	Provespiller p, q; vaer::Tilstand t, fasit;
	for (int dag = 1; dag <= dager; ++dag)
	{
		Krev(Klokke::now() < frist, "tidsgrense");
		const auto d = vaer::Morgen(t, med);
		Krev(d == vaer::Morgen(fasit, med) && Lagre(t) == Lagre(fasit), "vaer etter lasting");
		for (int i = 0; i < DOGN; ++i)
		{
			p.Tikk(med, 100); q.Tikk(uten, 100);
			med.Tikk(); uten.Tikk(); med.hendelser.clear(); uten.hendelser.clear();
		}
		const auto s = med.Lagre();
		Krev(s == uten.Lagre(), "koblingen endret bygda");
		if (dag == dager / 2) { Krev(med.Last(s), "lasting av bygda"); Last(t); }
	}
	std::cout << "Spilt fro " << fro << ", " << dager << " dogn OK" << std::endl;
}

int main(int argc, char** argv)
{
	int fro = 0;
	try
	{
		int antall = 1;
		if (argc > 1)
		{
			const std::string_view s(argv[1]); const auto [p, feil] = std::from_chars(s.data(), s.data() + s.size(), antall);
			Krev(argc == 2 && feil == std::errc{} && p == s.data() + s.size() && antall > 0 && antall <= 1000, "bruk vaerkobling [antall fro med to aar]");
		}
		const auto frist = Klokke::now() + std::chrono::seconds(argc > 1 ? 1100 : 18);
		for (auto slag : {V::Regn, V::Uvaer, V::Vind, V::Torke, V::Flom})
		{
			const vaer::Dag d{Vaer::Klart, slag, V::Klart, vaer::typer[int(slag)].effekt.vekst};
			int summen = 0;
			for (int i = 0; i < 100; ++i) summen += vaer::Vekst(d, i, i+1);
			Krev(summen == d.vekst, "avrunding per tikk");
		}
		std::cout << "fro,naa_klart,naa_regn,naa_uvaer,naa_sno,klart,regn,uvaer,sno,vind,torke,flom,kaal_naa,kaal_ny_4000,kaal_ny_5000\n";
		for (fro = 1; fro <= 10; ++fro) Tiaar(fro);
		for (fro = 1; fro <= antall; ++fro) Spill(fro, argc > 1 ? 2 * AAR : 3, frist);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Fro " << fro << ": " << e.what() << '\n'; return 1;
	}
}
