// clang++ -std=c++20 -O2 -pthread Verktoy/behov.cpp Source/Gardsspill/Kjerne/*.cpp -o behov
// ./behov [antall fro]  -- samme voksne, samme verden og et merket berg per avstand
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace gard;
constexpr int DAGER = 3, LENGST = 220;
constexpr int LENGDER[] = {5, 10, 20, 30, 40, 60, 80, 100, 120, 140, 160, 180, 200, LENGST};
enum Bruk { Arbeid, Gange, Mat, Sovn, Behov, Rest, Antall };
struct Tid
{
	long long behovsvei = 0, tikk[Antall] = {}, annetBerg = 0, utenArbeid = 0, stein = 0;
	int n = 0;
};

static Bruk Na(const Folk& f)
{
	if (f.steg || !f.bane.empty()) return Gange;
	switch (f.plan.gjor)
	{
	case Gjor::Arbeid: return f.plan.begynt ? Arbeid : Rest;
	case Gjor::Spis: return Mat;
	case Gjor::Sov: return Sovn;
	case Gjor::Dekk: return Behov;
	default: return Rest;
	}
}

// Korteste antall skritt fra første arbeider. En diagonal krever åpne ruter på begge sider.
// Et nytt berg ett skritt lenger ute har arbeidsplass i ønsket avstand langs en av sidene.
static std::vector<int> Finn(const Bygd& g, const Folk& f)
{
	const int start = f.y * g.B + f.x;
	std::vector<int> avstand(size_t(g.B) * g.H, -1), ko{start}, plass(LENGST + 1, -1);
	avstand[start] = 0;
	for (size_t i = 0; i < ko.size(); ++i)
	{
		const int r = ko[i], x = r % g.B, y = r / g.B, d = avstand[r];
		if (d > LENGST) break;
		for (int b = y - 1; b <= y + 1; ++b) for (int a = x - 1; a <= x + 1; ++a)
		{
			if (!g.Fri(a, b) || !g.Fri(a, y) || !g.Fri(x, b)) continue;
			const int q = b * g.B + a;
			if (avstand[q] < 0) { avstand[q] = d + 1; ko.push_back(q); }
			if (avstand[q] == d + 1 && (a == x || b == y) && plass[d] < 0 && Juks::KanSette(g, Slag::Berg, a, b)) plass[d] = q;
		}
	}
	return plass;
}

static void Spill(Bygd g, int id, int r, Tid& s, int fro, int d)
{
	const int x = r % g.B, y = r / g.B;
	const auto feil = [&](const char* hva) { std::cerr << hva << ", fro " << fro << ", skritt " << d << '\n'; std::exit(1); };
	int berg = -1;
	const auto nytt = [&]() {
		berg = Juks::Sett(g, Slag::Berg, x, y);
		if (berg < 0 || g.Marker({berg}, true) != 1) feil("kunne ikke merke");
	};
	nytt();
	if (!g.GiOppgave(id, x, y) || g.Finn(id)->jobb != Jobb::Gruve) feil("oppgave");
	const auto fra = g.laget[STEIN];
	for (int dag = 0; dag < DAGER; ++dag)
	{
		const auto forrige = s.tikk[Arbeid];
		for (int t = 0; t < DOGN; ++t)
		{
			if (!g.ting.count(berg)) nytt();
			g.Tikk();
			const Folk* f = g.Finn(id); if (!f) feil("arbeider borte");
			const auto hva = Na(*f);
			++s.tikk[hva];
			const Gjor p = f->plan.gjor;
			if (hva == Gange && (p == Gjor::Spis || p == Gjor::Dekk || p == Gjor::Sov)) ++s.behovsvei;
			if (hva == Arbeid && f->plan.maal != berg) ++s.annetBerg;
		}
		++s.n; s.utenArbeid += forrige == s.tikk[Arbeid];
	}
	s.stein += g.laget[STEIN] - fra;
}

int main(int argc, char** argv)
{
	int antall = 1;
	if (argc > 1)
	{
		const std::string_view a(argv[1]); const auto [p, e] = std::from_chars(a.data(), a.data() + a.size(), antall);
		if (argc != 2 || e != std::errc{} || p != a.data() + a.size() || antall < 1 || antall > 100000) return 2;
	}
	std::array<Tid, LENGST + 1> sum{};
	for (int fro = 1; fro <= antall; ++fro)
	{
		Bygd g; g.NyVerden(fro, 15); const auto& f = g.folk.front();
		Juks::Avdekk(g, f.x, f.y, LENGST + 5);
		Juks::Mat(g, DAGER + 1);
		const auto plass = Finn(g, f);
		for (const int d : LENGDER) if (plass[d] >= 0) Spill(g, f.id, plass[d], sum[d], fro, d);
		else std::cerr << "mangler plass, fro " << fro << ", skritt " << d << '\n';
	}
	std::cout << "skritt,dogn,arbeid,gange,mat,sovn,behov,rest,gange_til_behov,annet_berg_tikk,dogn_uten_arbeid,stein_pr_dogn\n" << std::fixed << std::setprecision(2);
	for (const int d : LENGDER)
	{
		const Tid& s = sum[d]; if (!s.n) continue;
		std::cout << d << ',' << s.n;
		for (auto t : s.tikk) std::cout << ',' << 100.0 * t / s.n / DOGN;
		std::cout << ',' << 100.0 * s.behovsvei / s.n / DOGN << ',' << s.annetBerg << ',' << s.utenArbeid << ',' << double(s.stein) / s.n << std::endl;
	}
}
