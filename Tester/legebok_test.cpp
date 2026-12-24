#include "../Source/Gardsspill/Kjerne/Legebok.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::legebok;
static int sjekker = 0;
static uint32_t fro = 0;
#define KREV(x) do { ++sjekker; if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

template<class T> static T Last(const T& t)
{
	std::stringstream s; Skriv(s, t); T n; KREV(Les(s, n) && n == t); return n;
}
template<class T> static void Avvis(T t, const char* tekst)
{
	T gammel = t; std::istringstream i(tekst); KREV(!Les(i, t) && t == gammel);
}

static void Vakta()
{
	Bok bok; Besok b{8, Plage::Maaneuro, {3, 3, 3}};
	std::vector<Hjelper> v;
	KREV(Natt(bok, v, b, fro) == Svar{});
	v = {{8}, {7, Rolle::Nabo}, {4, Rolle::Laerling}, {3}, {2}, {1, Rolle::Antall}};
	v[3].kan.trinn[0] = 1; KREV(Natt(bok, v, b, fro).hjelper == 3);
	v[3].syk = true; KREV(Natt(bok, v, b, fro).hjelper == 2);
	v[4].syk = true; b.pasient = 8; KREV(Natt(bok, v, b, fro).hjelper == 4);
	v[2].vil = false; KREV(Natt(bok, v, b, fro).hjelper == 7);
	v[1].syk = true; const Bok tom = bok; const auto forrige = v;
	KREV(Natt(bok, v, b, fro) == Svar{} && tom == bok && v == forrige);
	b.pasient = 2; KREV(Natt(bok, v, b, fro).hjelper == 8); // legen selv får hjelp
	v = {{8}, {2}}; KREV(Natt(bok, v, {9, b.plage}, fro).hjelper == 2);
	b.plage = Plage::Antall; KREV(Natt(bok, v, b, fro) == Svar{});
	b.plage = Plage::Tussefrys; b.pasient = INGEN; KREV(Natt(bok, v, b, fro) == Svar{});
}

static void Valg()
{
	for (int p = 0; p < PLAGER; ++p) for (int r = 0; r < int(Rolle::Antall); ++r)
	{
		int uten = 0, med = 0;
		for (fro = 0; fro < PROSENT; ++fro)
		{
			Besok b{17, Plage(p), {1, 1, 1}}; Bok bok; std::vector<Hjelper> v{{1, Rolle(r)}};
			const Svar s = Natt(bok, v, b, fro);
			KREV(s.hjelper == 1 && s.brukt == 1 && s.urt < Urt::Antall && !s.leste);
			KREV(s.hjalp == (s.urt == PLAGE[p].hjelper) && s.skrev == s.hjalp && s.ekstraTimer == (s.hjalp ? 0 : EKSTRA_TIMER));
			KREV(bok.sider[p].antall == int(s.hjalp) && v[0].kan.trinn[p] == UTEN_BOK);
			uten += s.hjalp;
			if (!s.hjalp) { v[0].kan = {}; KREV(Natt(bok, v, b, 0).skrev); }
			KREV(bok.sider[p].skrev == 1 && bok.sider[p].pasient == 17);
			v = {{2, Rolle(r)}}; b.pasient = 18; const Svar t = Natt(bok, v, b, fro); med += t.hjalp;
			KREV(t.leste && v[0].kan.trinn[p] == MED_BOK && bok.sider[p].skrev == (t.hjalp ? 2 : 1));
			b.harBok = false; v = {{2, Rolle(r)}}; const Bok forrige = bok; const Svar u = Natt(bok, v, b, fro);
			KREV(!u.leste && !u.skrev && u.urt == s.urt && bok == forrige);
			b.harBok = true; b.plage = Plage((p + 1) % PLAGER);
			KREV(!Natt(bok, v, b, fro).leste);
		}
		KREV(uten == TREFF[r] && med == TREFF[r] + MED_NOTAT);
	}
}

static void Lager()
{
	Bok bok; std::vector<Hjelper> v{{3}}; Besok b{4, Plage::Tussefrys};
	for (fro = 0; fro < 2 * PROSENT; ++fro) for (int maske = 0; maske < (1 << URTER); ++maske)
	{
		v[0].kan = {}; bok = {};
		for (int u = 0; u < URTER; ++u) b.lager[u] = (maske >> u) & 1;
		const Svar s = Natt(bok, v, b, fro);
		if (!s.brukt) KREV(s.urt == Urt::Antall && !s.ekstraTimer && !s.skrev && v[0].kan == Erfaring{});
		else KREV(s.brukt == 1 && s.urt < Urt::Antall && b.lager[int(s.urt)] == 1);
		if (fro % PROSENT < TREFF[0]) KREV(s.hjalp == (b.lager[int(Urt::Lysblad)] == 1));
	}
	fro = 99; b.lager = {1, 1, 1}; v[0].kan.trinn[1] = OEVET; bok.sider[1] = {MAKS_NOTATER, 1, 2};
	KREV(Natt(bok, v, b, fro).hjalp && Last(bok).sider[1].antall == MAKS_NOTATER && Last(v[0].kan).trinn[1] == OEVET);
}

static void Fortsett()
{
	Bok bok; std::vector<Hjelper> v{{2}, {1, Rolle::Nabo}}; Besok b{8, Plage::Skyggedrom, {100, 100, 100}};
	fro = 0; KREV(Natt(bok, v, b, fro).skrev);
	Bok ny = Last(bok); auto w = v; for (auto& h : w) h.kan = Last(h.kan); std::reverse(w.begin(), w.end());
	for (fro = 1; fro <= 80; ++fro)
	{
		b.plage = Plage(fro % PLAGER); v[0].syk = w[1].syk = fro % 2 == 0;
		const Svar s = Natt(bok, v, b, fro); KREV(s == Natt(ny, w, b, fro) && bok == ny && v[0] == w[1] && v[1] == w[0]);
		KREV(s.brukt == 1 && --b.lager[int(s.urt)] >= 0);
	}
	for (auto s : {"", "2 0 -1 -1 0 -1 -1 0 -1 -1", "1 0 -1 -1 0 -1 -1", "1 0 1 2 0 -1 -1 0 -1 -1", "1 1 1 1 0 -1 -1 0 -1 -1", "1 1 -1 2 0 -1 -1 0 -1 -1", "1 10000 1 2 0 -1 -1 0 -1 -1", "1 -1 -1 -1 0 -1 -1 0 -1 -1"}) Avvis(bok, s);
	for (auto s : {"2 1 1 1", "1 0 1", "1 -1 0 0", "1 1 5 1"}) Avvis(v[0].kan, s);
}
int main() { Vakta(); Valg(); Lager(); Fortsett(); std::cout << sjekker << " sjekker, 0 feil\n"; }
