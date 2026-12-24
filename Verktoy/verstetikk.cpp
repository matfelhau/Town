// C114. Bygg først vanlig med Kjerne/*.cpp. --kopi lager tre filer til et eget målebygg, se Dokumenter/Gjennomgang/verste-tikk.md.
#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace verste
{
using Klokke = std::chrono::steady_clock;
enum Del { VelgJobb, VelgSeng, VelgMat, SpiserFoerst, VelgBehov, HaFri, Utfor, NyMorgen, Velg, Annet };
constexpr const char* NAVN[] = {"VelgJobb","VelgSeng","VelgMat","SpiserFoerst","VelgBehov","HaFri","Utfor","NyMorgen","Velg","Annet"};
struct Sok
{
	int starter = 0, naa = 0, avstand = 0, ruter = 0, radius = 0, baner = 0, lengst = 0;
	void LeggTil(const Sok& s)
	{
		starter += s.starter; naa += s.naa; avstand += s.avstand; ruter += s.ruter; baner += s.baner;
		radius = std::max(radius, s.radius); lengst = std::max(lengst, s.lengst);
	}
};
struct Tikk
{
	int nr = 0;
	std::array<double, Annet + 1> ms{};
	std::map<int, Sok> folk;
	double tid = 0;
};
inline Tikk naa;
inline Sok* hvem = nullptr; // settes i Vandre, også når to folk bruker samme avstandstabell
inline Del del = Annet;
inline Klokke::time_point start;
inline void Bytt(Del ny)
{
	const auto slutt = Klokke::now();
	naa.ms[del] += std::chrono::duration<double, std::milli>(slutt - start).count();
	start = slutt; del = ny;
}
struct Maal
{
	Del foer = del;
	explicit Maal(Del ny) { Bytt(ny); }
	~Maal() { Bytt(foer); }
};
}

#ifndef VERSTE_KOPI
#include "../Tester/storbygd.h"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>

namespace verste
{
// Sett målerne i egne kopier. Stopp dersom en funksjon er flyttet eller ikke lenger er entydig.
static int Kopi(const std::filesystem::path& mappe)
{
	if (!std::filesystem::create_directory(mappe)) { std::fprintf(stderr, "Bruk en ny mappe\n"); return 1; }
	for (const std::string navn : {"Bygd.cpp", "Vei.cpp", "Dagligliv.cpp"})
	{
		std::ifstream inn("Source/Gardsspill/Kjerne/" + navn);
		std::string s{std::istreambuf_iterator<char>(inn), {}};
		const auto sett = [&](const std::string& merke, const std::string& kode) {
			const auto i = s.find(merke);
			if (i == std::string::npos || s.find(merke, i + 1) != std::string::npos) { std::fprintf(stderr, "Sjekk %s i %s\n", merke.c_str(), navn.c_str()); std::exit(1); }
			s.insert(i + merke.size(), kode);
		};
		if (navn == "Vei.cpp")
		{
			sett("void Bygd::Vandre(const Folk& f)\n{", " verste::hvem = &verste::naa.folk[f.id];");
			sett("avst[s] = 0; vandretFra = s;", " ++verste::hvem->starter;");
			sett("int Bygd::Naa(const Ting& t) const\n{", " if (verste::hvem) ++verste::hvem->naa;");
			sett("int Bygd::Avstand(int r) const {", " if (verste::hvem) ++verste::hvem->avstand;");
			sett("\n\tna.clear();", " if (verste::hvem && !siste.empty()) { verste::hvem->ruter += int(siste.size()); verste::hvem->radius = std::max(verste::hvem->radius, d); }");
			sett("r = best;\n\t}", " ++verste::hvem->baner; verste::hvem->lengst = std::max(verste::hvem->lengst, int(f.bane.size()));");
		}
		else for (int i = 0; i < Annet; ++i) if ((i == VelgBehov) == (navn == "Dagligliv.cpp"))
		{
			const std::string merke = std::string(" Bygd::") + NAVN[i] + "(";
			const auto pos = s.find(merke), klamme = s.find('{', pos);
			if (klamme == std::string::npos) return 1;
			sett(s.substr(pos, klamme - pos + 1), std::string(" verste::Maal maaling(verste::") + NAVN[i] + ");");
		}
		std::ofstream ut(mappe / navn);
		ut << "#define VERSTE_KOPI\n#include \"verstetikk.cpp\"\n" << s;
		if (!ut.flush()) return 1;
	}
	return 0;
}

static void Vis(const Tikk& t, bool kort)
{
	Sok sum;
	for (const auto& [id, s] : t.folk) sum.LeggTil(s);
	const auto rad = [](const Sok& s) { std::printf(",%d,%d,%d,%d,%d,%d,%d", s.starter, s.naa, s.avstand, s.ruter, s.radius, s.baner, s.lengst); };
	std::printf("%d,%.3f,alle", t.nr, t.tid); rad(sum);
	for (double ms : t.ms) std::printf(",%.3f", ms);
	std::puts("");
	if (!kort) for (const auto& [id, s] : t.folk) { std::printf("%d,,%d", t.nr, id); rad(s); std::puts(""); }
}

static int Spill(int folk, int tikk, bool kort)
{
	auto g = storbygd::Verden(432,306,432,306,folk);
	if (int(g.folk.size()) != folk) return 1;
	std::vector<Tikk> topp; double sum = 0;
	bool spor = false;
	for (int i = 1; i <= tikk; ++i)
	{
		naa = {}; naa.nr = i; hvem = nullptr; start = Klokke::now();
		const auto fra = start;
		g.Tikk();
		Bytt(Annet);
		naa.tid = std::chrono::duration<double, std::milli>(start - fra).count(); sum += naa.tid;
		spor |= !naa.folk.empty(); g.hendelser.clear();
		if (topp.size() < 20 || naa.tid > topp.back().tid)
		{
			topp.push_back(std::move(naa));
			std::sort(topp.begin(), topp.end(), [](const Tikk& a, const Tikk& b) { return a.tid > b.tid; });
			if (topp.size() > 20) topp.pop_back();
		}
	}
	uint32_t h = 2166136261u; for (unsigned char c : g.Lagre()) h = (h ^ c) * 16777619u;
	std::printf("# folk %d, tikk %d, sum %.3f ms, avtrykk %08x\n", folk, tikk, sum, h);
	if (!spor) std::puts("# Uten målere. For søk og deltid, bygg med --kopi som i verste-tikk.md.");
	std::printf("tikk,ms,id,start,naa,avstand,ruter,radius,baner,lengst");
	for (auto n : NAVN) std::printf(",%s", n);
	std::puts("");
	for (const auto& t : topp) Vis(t, kort);
	return 0;
}
}

int main(int argc, char** argv)
{
	if (argc == 3 && std::string_view(argv[1]) == "--kopi") return verste::Kopi(argv[2]);
	int folk = 300, tikk = gard::DOGN;
	const auto les = [](std::string_view s, int& n) {
		const auto [slutt, feil] = std::from_chars(s.data(), s.data() + s.size(), n);
		return feil == std::errc{} && slutt == s.data() + s.size() && n > 0;
	};
	if (argc > 4 || (argc >= 2 && !les(argv[1], folk)) || folk > 300 || (argc >= 3 && !les(argv[2], tikk)) || tikk > gard::DOGN ||
		(argc == 4 && std::string_view(argv[3]) != "kort")) return 2;
	return verste::Spill(folk, tikk, argc == 4);
}
#endif
