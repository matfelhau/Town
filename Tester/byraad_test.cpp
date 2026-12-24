#include "../Source/Gardsspill/Kjerne/Byraad.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
using namespace gard::byraad;
#define KREV(x) do { if (!(x)) throw std::runtime_error("linje " + std::to_string(__LINE__) + " " #x); } while (false)

static Plan Last(Plan p)
{
	std::stringstream s; Skriv(s,p); Plan ny;
	KREV(Les(s,ny) && ny == p && Hvorfor(ny) == Hvorfor(p)); return ny;
}

static void Grenser()
{
	By b{30,21,12,8,20,{100,0,0,0},1};
	const Forhold svak{1,-100,0,0,2,0,1}, sterk{2,-100,0,0,20,0,1};
	const std::vector<Forhold> naboer{sterk,svak};
	const Plan angrep = Tenk(b,naboer,{},0);
	KREV(angrep.hva == Valg::Angripe && angrep.mot == 1 && KanUtfore(angrep));
	KREV(Hvorfor(angrep,"Oakrest").find("Oakrest is planning an attack") == 0);
	b.dag = 2; b.matdager = 0;
	KREV(Tenk(b,naboer,{},1).hva == Valg::SamleMat);
	const Plan venter = Last(Tenk(b,naboer,angrep,1));
	KREV(venter.hva == angrep.hva && venter.siden == 1 && !KanUtfore(venter));
	b.dag = 3; b.matdager = 8;
	KREV(!KanUtfore(Tenk(b,{sterk},venter,3)));
	KREV(Tenk(b,naboer,venter,3) == angrep);
	b.dag = 4; b.matdager = 0;
	KREV(Tenk(b,naboer,venter,1).hva == Valg::SamleMat);
	// Bare ett poeng skiller å samle mat og å handle. Sittende plan beholdes.
	b.matdager = 5; b.lynne = {};
	Plan mat{Valg::SamleMat,INGEN,1,Grunn::Mat};
	KREV(Tenk(b,{{1,0,0,7}},mat,2) == mat);
	KREV(Tenk(b,{{1,0,0,0,0,4}},mat,2).hva == Valg::Handle);
	KREV(Tenk({},naboer,angrep,0) == Last({}));
	for (const char* feil : {"2 1 -2 1 1","1 10 -2 1 2","1 1 0 1 1","1 6 -2 1 6","1 6 0 1 3","1 2 1 0 2","1 0"})
	{
		std::istringstream inn(feil); Plan p = angrep;
		KREV(!Les(inn,p) && p == angrep);
	}
}

static void Valgene()
{
	By b{4,4,2,6,2,{100,0,100,100},12};
	Forhold f{SPILLER,-1,0,0,1};
	const auto velg = [&](Valg v) {
		const Plan p = Tenk(b,{f},{},0);
		KREV(p.hva == v && p.siden == b.dag && KanUtfore(p));
		KREV(p.mot == (v == Valg::SamleMat || v == Valg::Vokse ? INGEN : f.by));
		KREV(Last(p) == p);
	};
	// To vakter er nok mot én, men ikke mot to. Krav krever både mat og mistillit.
	velg(Valg::Kreve);
	f.styrke = 2; velg(Valg::SamleMat);
	b.vakter = 1; f.styrke = 0; velg(Valg::SamleMat);
	b.vakter = 2; b.matdager = SULT; velg(Valg::SamleMat);
	b.matdager = SULT + 1; velg(Valg::Kreve);
	b.matdager = 6; f.tillit = 0; velg(Valg::Handle);
	f.tillit = 39; velg(Valg::Handle);
	f.tillit = 40; velg(Valg::Forbund);
	b.lynne.graadighet = 0; b.matdager = SULT; velg(Valg::Hjelp);
	f.tillit = 39; velg(Valg::SamleMat);
	b.lynne.graadighet = 100; b.matdager = 6; f.tillit = -30; f.sisteUrett = 0; b.dag = 11; velg(Valg::Kreve);
	f.sisteUrett = 1; b.dag = 12; velg(Valg::Angripe);
	++b.dag; velg(Valg::Kreve);
	f.sisteUrett = b.dag + 1; velg(Valg::Kreve);
	f.sisteUrett = b.dag; velg(Valg::Angripe);
	f.tillit = -29; velg(Valg::Kreve);
	f.tillit = -30; b.matdager = SULT; velg(Valg::SamleMat);
	b.matdager = 6; f.styrke = 2; velg(Valg::SamleMat);
	f.frykt = 59; velg(Valg::SamleMat);
	f.frykt = 60; velg(Valg::Ruste);
	b.voksne = 0; velg(Valg::SamleMat);
	b.hus = 1; velg(Valg::Vokse);
	b.matdager = SULT; velg(Valg::SamleMat);
	b.dag = 0; KREV(Tenk(b,{f},{},0) == Plan{});
	b.dag = 1; b.folk = 0; KREV(Tenk(b,{f},{},0) == Plan{});
}

static void LikVekt()
{
	By b{4,4,2,6,2,{0,0,0,0},4};
	// Mat gir 20 poeng, handel 36 minus avstand. Ved likhet starter trekningen på mat eller handel.
	Forhold f{3,0,0,16}, a{2,0,0,16};
	KREV(Tenk(b,{f},{},1).hva == Valg::SamleMat);
	KREV(Tenk(b,{f,a},{},2).mot == 2 && Tenk(b,{a,f},{},2).mot == 2);
	f.avstand = 5;
	const Plan mat{Valg::SamleMat,INGEN,1,Grunn::Mat};
	KREV(Tenk(b,{f},mat,0) == mat);
	--f.avstand; KREV(Tenk(b,{f},mat,0).hva == Valg::Handle);
	Plan gammel{Valg::Handle,3,4,Grunn::Bytte};
	KREV(Tenk(b,{f},gammel,0) == gammel);
	a.avstand = 0; KREV(Tenk(b,{a},gammel,0).hvorfor == Grunn::Vent);
	gammel.siden = 5; KREV(Tenk(b,{a},gammel,0).mot == 2);
	b.dag = 1; gammel.siden = 0; KREV(Tenk(b,{a},gammel,0).mot == 2);
	a.by = INGEN; KREV(Tenk(b,{a},{},0).hva == Valg::SamleMat);
	KREV(!KanUtfore({}) && !KanUtfore(Last({Valg::Handle,SPILLER,1,Grunn::Vent})));
	KREV(KanUtfore(Last({Valg::Vokse,INGEN,1,Grunn::Plass})));
	for (const char* s : {"1 -1 -2 1 0","1 9 -2 0 8","1 8 -2 1 8","1 8 -2 0 9","1 0 -2 1 -1","1 0 -2 1 9","1 2 -2 1 2","1 2 -1 -1 2"})
	{
		std::istringstream inn(s); Plan p = mat;
		KREV(!Les(inn,p) && p == mat);
	}
}

using Tall = std::array<int,int(Valg::Antall)>;
static Tall Spill(int fro)
{
	std::mt19937 r(fro);
	const auto trekk = [&](int n) { return int(r() % n); };
	By b; b.lynne = {trekk(101),trekk(101),trekk(101),trekk(101)};
	b.folk = 12 + trekk(90); b.voksne = b.folk * 3 / 4;
	Plan p, lest; Tall antall{};
	std::vector<Forhold> naboer;
	for (b.dag = 1; b.dag <= 50*12; ++b.dag)
	{
		if ((b.dag - 1) % 6 == 0)
		{
			b.hus = b.folk/4 + trekk(7) - 2; b.matdager = trekk(10); b.vakter = trekk(b.voksne/2 + 1);
			naboer.clear();
			for (int i = -1; i < 3; ++i) naboer.push_back({i,trekk(201)-100,trekk(101),trekk(25),trekk(24),trekk(11),trekk(2) ? b.dag : 0});
		}
		const uint32_t kast = uint32_t(r());
		const Plan ny = Tenk(b,naboer,p,kast);
		if (b.dag == 300) lest = Last(lest);
		lest = Tenk(b,naboer,lest,kast);
		KREV(lest == ny && ny == Tenk(b,naboer,p,kast));
		std::reverse(naboer.begin(),naboer.end());
		KREV(ny == Tenk(b,naboer,p,kast));
		if (p.hva != Valg::Antall && (p.hva != ny.hva || p.mot != ny.mot)) KREV(b.dag-p.siden >= 3 && ny.siden == b.dag);
		if (ny.hva == Valg::Angripe && KanUtfore(ny))
		{
			KREV(b.matdager > 2);
			auto i = std::find_if(naboer.begin(),naboer.end(),[&](auto& f){ return f.by == ny.mot; });
			KREV(i != naboer.end() && i->styrke < b.vakter);
		}
		KREV(ny.hva != Valg::Antall && !Hvorfor(ny).empty());
		++antall[int(ny.hva)]; p = ny;
	}
	return antall;
}

int main()
{
	int fro = 0;
	try
	{
		Valgene(); LikVekt(); Grenser(); Tall sum{};
		for (fro = 1; fro <= 100; ++fro)
		{
			const Tall t = Spill(fro); KREV(t == Spill(fro));
			for (size_t i = 0; i < sum.size(); ++i) { KREV(t[i] <= 360); sum[i] += t[i]; }
		}
		for (int n : sum) { std::cout << n << " "; KREV(n > 0 && n <= 36000); }
		std::cout << "bydager\n";
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << ", " << e.what() << "\n"; return 1; }
}
