// Fra roten: g++ -std=c++20 -O2 -pthread Verktoy/modulfart.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/modulfart
// /tmp/modulfart [antall_fro] [forste_fro] [tidsgrense_sekunder]
// Ingen Bygd::Tikk. Faste innbyggere. Døgnanslaget antar ett nytt kartfelt i døgnet og én synsoppdatering per tikk.
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace gard;
using Klokke = std::chrono::steady_clock;
static Klokke::time_point frist;
static void Sjekk() { if (Klokke::now() >= frist) throw std::runtime_error("Tidsgrensen er nådd. Reduser antall frø."); }
static int Tall(const char* s, int maks)
{
	const char* slutt = s + std::char_traits<char>::length(s); int n;
	const auto r = std::from_chars(s, slutt, n);
	if (r.ec != std::errc{} || r.ptr != slutt || n < 0 || n > maks) throw std::runtime_error("Ugyldig argument");
	return n;
}
struct Maaling
{
	uint32_t fro; int folk, byer;
	template<class F> void Ta(const char* modul, const char* enhet, int antall, int perDogn, F arbeid) const
	{
		Sjekk(); long long kontroll = 0; const auto start = Klokke::now();
		for (int i = 0; i < antall; ++i)
		{
			kontroll += arbeid(i);
			if (i % 64 == 63) Sjekk();
		}
		const double ms = std::chrono::duration<double, std::milli>(Klokke::now() - start).count() / antall;
		std::cout << fro << ',' << folk << ',' << byer << ',' << modul << ',' << enhet << ',' << antall << ',' << ms << ',' << ms * perDogn << ',' << kontroll << std::endl;
		Sjekk();
	}
};

static void Maal(const Maaling& m, const Kart& kart, const nabo::Verden& byer, nabo::Bygda vi)
{
	vi.folk = vi.voksne = m.folk; vi.lager[nabo::Mat] = 12 * m.folk; vi.lager[nabo::Ved] = 6 * m.folk;
	nabo::Verden v = byer;
	m.Ta("Nabo", "morgen", 2 * nabo::AAR, 1, [&](int i) {
		vi.dag = i + 1; vi.tid = i / tall::AARSDAGER % 4;
		return nabo::NyMorgen(v, vi).size();
	});
	// Samme felt ved alle folketall. Kart kjenner verken folketallet eller stedene folk står.
	m.Ta("Kart", "felt", 12, 1, [&](int i) {
		const auto f = LagFelt(kart, 2 + i % 4, i / 4 - 1);
		return f.traer.size() + f.berg.size();
	});

	Bygd g; g.NyVerden(m.fro, 7); const auto baal = g.ting.at(g.Alle(Slag::Baal).front());
	while (int(g.folk.size()) < m.folk)
	{
		const int j = int(g.folk.size()); g.NyFolk("F" + std::to_string(j), baal.x + j % 20 - 10, baal.y + j / 20 - 7);
	}
	if (!g.Vokser() || !g.Synlig(baal.x, baal.y)) throw std::runtime_error("Fant ikke synlig bål");
	m.Ta("Syn", "tikk", DOGN, DOGN, [&](int) { ++g.tikk; return g.Synlig(baal.x, baal.y); });
	g.tikk = 0;
	// Fyll alle prøvepunktene i tolv år uten å kjøre spillet. Mål deretter et helt døgn, også mellom punktene.
	gard::stat::Statistikk s; s.Start(g);
	constexpr int dager = 12 * person::AAR;
	for (int i = 0; i < dager * gard::stat::PR_DOGN; ++i)
	{
		if (i % gard::stat::PR_DOGN == 0) Sjekk();
		g.tikk += gard::stat::STEG; s.Folg(g);
	}
	if (s.Dager() != dager) throw std::runtime_error("Feil lengde på statistikken");
	m.Ta("Statistikk", "tikk", DOGN, DOGN, [&](int) { ++g.tikk; s.Folg(g); return s.Dager(); });

	behov::Stund stund; stund.arbeider = true; stund.selskap = true;
	m.Ta("Behov", "tikk", DOGN, DOGN, [&](int) {
		int n = 0; for (Folk& f : g.folk) n += int(behov::Tikk(f.behov, f.person, stund)); return n;
	});

	// Alle har fire i nærheten. Hver femte er sulten og uvenn med sidemannen.
	feide::Feider feider; feide::Natt natt; natt.rolig = true; std::vector<feide::En> alle;
	for (int i = 0; i < m.folk; ++i)
	{
		Folk& f = g.folk[i]; feide::En e; e.id = f.id; e.navn = f.navn; e.hvem = &f.person; e.sulten = i % 5 == 0; e.mett = !e.sulten;
		for (int d : {-2, -1, 1, 2}) e.naer.push_back(g.folk[(i + d + m.folk) % m.folk].id);
		const auto& naboen = g.folk[(i + 1) % m.folk];
		if (e.sulten) person::Endre(f.person, naboen.id, naboen.navn, -person::VENN, person::Aarsak::Mat, 1);
		alle.push_back(e);
	}
	m.Ta("Feide", "morgen", 2 * person::AAR, 1, [&](int i) {
		return feide::NyMorgen(feider, alle, i + 2, natt, katalog::Bland(m.fro, uint32_t(i))).hendelser.size();
	});
}

int main(int argc, char** argv) try
{
	const int antall = argc > 1 ? Tall(argv[1], 1000000) : 1, fra = argc > 2 ? Tall(argv[2], 1000000000) : 1;
	const int sekunder = argc > 3 ? Tall(argv[3], 1200) : 45;
	if (argc > 4 || !antall || !sekunder) throw std::runtime_error("Bruk modulfart [antall_fro] [forste_fro] [sekunder]");
	frist = Klokke::now() + std::chrono::seconds(sekunder);
	std::cout << "fro,folk,byer,modul,enhet,antall,ms_per_enhet,anslag_ms_per_dogn,kontroll\n" << std::fixed << std::setprecision(6);
	for (int i = 0; i < antall; ++i)
	{
		const uint32_t fro = uint32_t(fra + i); const Kart kart = LagKart(fro); nabo::Bygda vi; vi.x = kart.sx; vi.y = kart.sy;
		auto v = nabo::NyeByer(kart, fro, vi);
		for (int dx : {-3000, 0, 3000}) for (int dy : {-3000, 0, 3000})
		{
			Sjekk(); if (v.byer.size() < 100) nabo::Vekk(v, kart, vi, vi.x + dx, vi.y + dy, 40);
		}
		for (int n : {30, 100, 300}) Maal({fro, n, int(v.byer.size())}, kart, v, vi);
	}
}
catch (const std::exception& feil) { std::cerr << feil.what() << '\n'; return 1; }
