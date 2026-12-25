// Prøver styreformene og lovene sammen: hvem som endrer en lov under hver styreform, og at misnøyen med lovene når fram til lederen.
// g++ -std=c++20 -O2 Tester/styrelov_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/styrelov && /tmp/styrelov
#include "../Source/Gardsspill/Kjerne/Lov.h"
#include "../Source/Gardsspill/Kjerne/Styre.h"
#include <cstdio>
using namespace gard; using person::Akse; using person::Person;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 30) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)
int main()
{
	int vedtak[styre::FORMER] = {}, stemt[styre::FORMER] = {}, misnoyde = 0;
	for (int f = 0; f < styre::FORMER; ++f) for (int fro = 0; fro < 6; ++fro)
	{
		uint32_t x = uint32_t(fro * 7 + f + 1) * 2654435761u; const auto kast = [&](int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return int(x % uint32_t(n)); };
		constexpr int N = 55; std::vector<Person> p(N); std::vector<styre::Borger> v; std::vector<lov::Borger> l; minner::Minnebok m; avgjorelse::Vedtakene vedtatt; lov::Lovbok bok;
		for (int i = 0; i < N; ++i) { p[size_t(i)].saer = uint32_t(kast(1 << 24)); for (int k = 0; k < 3; ++k) p[size_t(i)].trekk[kast(person::AKSER)] = kast(2) * 2 - 1; for (int k = 0; k < N; ++k) if (k != i) p[size_t(i)].kjente[k].tall = kast(121) - 50; styre::Borger b; b.id = i; b.hvem = &p[size_t(i)]; b.alder = 40 + 2 * i; b.gammel = b.alder > 130; b.fag = person::Fag(1 + i % 6); b.mening = kast(60); v.push_back(b); lov::Borger q; q.v.id = i; q.v.hvem = b.hvem; q.v.gammel = b.gammel; q.v.barn = kast(2); q.alder = b.alder; l.push_back(q); }
		styre::Tilstand t; t.form = styre::Form(f); t.mest = N; styre::Byen b; b.folk = b.senger = N; b.veddager = 20;
		for (int dag = 1; dag <= 5 * person::AAR; ++dag)
		{
			const int mat = dag / 20 % 2 ? 2 : 14; b.matdager = mat; lov::Sted s; s.byen.matdager = mat; t.byttet = dag - 1; // styreformen står fast i denne prøven
			for (const lov::Misnoye& q : lov::Misfornoyde(bok, vedtatt, l, m, s, dag)) { KREV(q.tall >= 0 && q.tall <= 100, "misnøyen"); v[size_t(q.id)].urett = q.tall; misnoyde += q.tall > 0; }
			styre::Morgen(t, v, b, dag, uint32_t(kast(1 << 24))); const styre::Myndighet w = styre::Hvem(t, v, styre::Emne::Lov); lov::Styret styret{w.hvordan, w.hvem, w.folket}; if (dag % 25 == 0) styret = {avgjorelse::Bestemmer::Alle, {}, false}; // en dag uten leder
			if (const auto l1 = lov::Lov(kast(lov::LOVER)); dag % 5 == 0) lov::Foreslaa(bok, vedtatt, l1, 1 + kast(2), s, dag); // spilleren foreslår stadig noe nytt
			const auto foer = vedtatt; const auto h = lov::NyMorgen(bok, vedtatt, l, m, s, styret, dag); if (styret.hvem.empty()) KREV(foer == vedtatt, "uten leder endres ingen lov");
			for (const lov::Hendelse& e : h) { if (e.slag == lov::Hendelse::Vedtatt || e.slag == lov::Hendelse::Bestemt) ++vedtak[f]; stemt[f] += e.slag == lov::Hendelse::Vedtatt || e.slag == lov::Hendelse::Avslaatt; KREV(!w.folket || e.slag != lov::Hendelse::Bestemt, "en leder endret loven uten å spørre"); if (e.slag == lov::Hendelse::Vedtatt) KREV(e.utfall.svar.size() == styret.hvem.size() && (t.form != styre::Form::Raad || e.utfall.stemmer[e.valg] >= 3) && (t.form != styre::Form::Eldste || e.utfall.stemmer[e.valg] == int(styret.hvem.size())), "hvor mange som måtte være for"); }
		}
	}
	for (int f = 0; f < styre::FORMER; ++f) printf("  %s: %d avstemninger og %d lover endret i seks byer på fem år\n", styre::Navn(styre::Form(f)), stemt[f], vedtak[f]);
	KREV(misnoyde > 0, "ingen er misfornøyd med en lov"); for (const int n : stemt) KREV(n > 0, "ingen avstemninger"); printf("styrelov_test: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
