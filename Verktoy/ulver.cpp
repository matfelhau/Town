// clang++ -std=c++20 -O2 Verktoy/ulver.cpp Source/Gardsspill/Kjerne/Ulv.cpp -o ulver
// ./ulver [antall fro]  --  ti hele år per frø. Bare vinternettene teller i tabellen.
#include "../Source/Gardsspill/Kjerne/Ulv.h"
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string_view>

using namespace gard::ulv;
constexpr int VINTRE = 10, MIDT = KOMMER_FRA + 1, B = MIDT * 2 + 1, UTE = 180;
struct Vern { int fakler, vakter; };
constexpr Vern VALG[] = {{0,0}, {1,0}, {0,1}, {1,1}, {0,2}, {2,0}};
struct Sum { long long angrep = 0, mat = 0, bitt = 0, skade = 0, drept = 0, trygge = 0; };

static void Krev(bool ok, int fro, int dag, const char* hva)
{
	if (!ok) { std::cerr << hva << ", fro " << fro << ", dag " << dag << '\n'; std::exit(1); }
}

static void Spill(Sum& s, int fro, int folk, Vern vern)
{
	Land l{0, 0, B, B, std::vector<uint8_t>(B * B)};
	std::vector<Lys> lys{{MIDT, MIDT, BAAL_LYS}};
	Naa start; start.land = &l; start.tapbare = std::max(0, folk - gard::tall::MINST_FOLK);
	// To matlagre på hver sin side. En arbeider ved hvert er ute først på natten.
	// Første fakkel eller vakt dekker vest. I kombinasjon står vakten i øst.
	for (int i = 0; i < 2; ++i)
	{
		const int x = MIDT + (i ? 10 : -10);
		start.mat.push_back({i, x, MIDT, 1, 1, 48});
		start.folk.push_back({i, Rolle::Voksen, x, MIDT + 1});
		if (i < vern.fakler) lys.push_back({x, MIDT - 1, FAKKEL_LYS});
	}
	for (int j = 0; j < vern.vakter; ++j)
		start.folk.push_back({2 + j, Rolle::Vakt, start.mat[size_t(j + vern.fakler)].x, MIDT - 1});
	for (int id = int(start.folk.size()); id < folk; ++id) start.folk.push_back({id, Rolle::Voksen, MIDT, MIDT, true, false});
	const auto kart = Lyskart(l, lys); start.lys = &kart;
	Ulvene u; uint32_t rng = uint32_t(fro);
	const auto kast = [&]() { return rng = rng * 1664525u + 1013904223u; };
	const auto tap = s.mat + s.skade;
	for (int dag = 1; dag <= VINTRE * AAR; ++dag)
	{
		const Kveld k{dag, (dag - 1) % AAR >= AAR - gard::tall::AARSDAGER, folk};
		const auto natt = kast(), flokk = kast(); // samme to kast per dag uansett vern
		if (!Kommer(u, k, natt)) continue;
		Naa n = start; std::vector<Hendelse> ut;
		Krev(Start(u, k, n, MIDT, MIDT, flokk, ut), fro, dag, "mangler skogkant");
		int mat = 0, bitt = 0, skade = 0, drept = 0;
		for (int t = 0; u.ute; ++t)
		{
			Krev(t < gard::DOGN, fro, dag, "natten tar ikke slutt");
			n.natt = t < gard::DOGN - gard::NATT;
			if (t == UTE) n.folk[0].inne = n.folk[1].inne = true;
			ut.clear(); Tikk(u, n, ut);
			for (const auto& h : ut)
			{
				if (h.slag == Hendelse::Tok)
				{
					auto& m = n.mat.at(size_t(h.hvem));
					Krev(h.tall > 0 && m.mat >= h.tall && vern.fakler <= m.id, fro, dag, "mat");
					m.mat -= h.tall; mat += h.tall;
				}
				if (h.slag == Hendelse::Bitt)
				{
					auto& e = n.folk.at(size_t(h.hvem));
					Krev(h.tall > 0 && e.helse >= h.tall && !Trygg(n, e), fro, dag, "bitt");
					e.helse -= h.tall; skade += h.tall; ++bitt;
				}
				if (h.slag == Hendelse::Drept) { n.folk.at(size_t(h.hvem)).inne = true; ++drept; }
			}
		}
		Krev(mat == u.rapport.tatt && bitt == u.rapport.bitt && drept == int(u.rapport.drept >= 0), fro, dag, "ulikt nattregnskap");
		if (vern.fakler == 2) Krev(!mat && !skade, fro, dag, "tap i full belysning");
		if (k.vinter) { ++s.angrep; s.mat += mat; s.bitt += bitt; s.skade += skade; s.drept += drept; }
	}
	if (tap == s.mat + s.skade) ++s.trygge;
}

int main(int argc, char** argv)
{
	int antall = 1;
	if (argc > 1)
	{
		const std::string_view a(argv[1]); auto [slutt, feil] = std::from_chars(a.data(), a.data() + a.size(), antall);
		if (argc != 2 || feil != std::errc{} || slutt != a.data() + a.size() || antall < 1 || antall > 1000000) { std::cerr << "ulver [1..1000000]\n"; return 2; }
	}
	std::cout << "folk,fakler,vakter,fro,angrep,mat,bitt,skade,drept,fro_uten_tap,spart_mat,spart_skade,fro_med_mer_mattap\n";
	for (int folk : {4, 12, 30})
	{
		Sum uten; std::vector<long long> grunnlag(size_t(antall) + 1);
		for (auto v : VALG)
		{
			Sum s; int mer = 0;
			for (int fro = 1; fro <= antall; ++fro)
			{
				const auto forrige = s.mat;
				Spill(s, fro, folk, v);
				const auto tap = s.mat - forrige;
				if (!v.fakler && !v.vakter) grunnlag[size_t(fro)] = tap;
				else if (tap > grunnlag[size_t(fro)]) ++mer;
			}
			if (!v.fakler && !v.vakter) uten = s;
			std::cout << folk << ',' << v.fakler << ',' << v.vakter << ',' << antall << ',' << s.angrep << ',' << s.mat << ',' << s.bitt << ','
				<< s.skade << ',' << s.drept << ',' << s.trygge << ',' << uten.mat - s.mat << ',' << uten.skade - s.skade << ',' << mer << std::endl;
		}
	}
}
