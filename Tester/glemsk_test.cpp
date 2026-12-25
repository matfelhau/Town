// Hvem merker vinteren? Den som følger rådet på skjermen, skal klare seg på hard. Den som flytter hoggerne og glemmer vinteren, skal fryse, men ikke miste bygda
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>
using namespace gard;
static int sjekker = 0, feil = 0;
#define KREV(k, hva) do { ++sjekker; if (!(k)) { ++feil; std::cout << "  FEIL: " << hva << "\n"; } } while (0)

constexpr int BYGDER = 8, AAR = 3;
// På vanlig kan en gammel fryse i hjel når spilleren lar veden ta slutt midt på vinteren. Målt over tre år: 1 til 2 døde i 80 bygder, mot omtrent én i hver bygd på hard. Mer enn én per så mange bygder er for hardt
constexpr int DOEDE_VANLIG = 8;
struct Svar { int froes = 0, kalde = 0, doede = 0, flest = 0, minst = 99; double folk = 0; };
static Svar Spill(Vanskelighet v, bool glemmer, int bygder = BYGDER)
{
	Svar s; std::mutex laas; std::atomic<int> neste{0}; std::vector<std::thread> traader;
	for (int i = 0; i < 4; ++i) traader.emplace_back([&] { for (int k; (k = neste++) < bygder;)
	{
		Bygd g; g.NyVerden(uint32_t(k + 9) * 7919u, 41); g.vanskelighet = v; Provespiller p; p.glemmer = glemmer; int kalde = 0;
		for (int t = 0; t < AAR * 4 * AARSDAGER * DOGN; ++t) { p.Tikk(g, 600); g.Tikk(); for (const auto& h : g.hendelser) kalde += h.slag == Hendelse::Kaldt; g.hendelser.clear(); }
		std::lock_guard<std::mutex> l(laas); s.froes += kalde > 0; s.kalde += kalde; const int d = int(g.dode[int(person::Dodsfall::Kulde)]); s.doede += d; s.flest = std::max(s.flest, d); s.minst = std::min(s.minst, int(g.folk.size())); s.folk += double(g.folk.size()) / bygder;
	} });
	for (auto& t : traader) t.join();
	std::cout << (v == Vanskelighet::Hard ? "hard" : "vanlig") << (glemmer ? ", glemmer vinteren: " : ", følger med: ") << s.froes << " av " << bygder << " bygder frøs, " << s.kalde << " kalde, " << s.doede << " døde av kulde, " << s.folk << " folk, minst " << s.minst << "\n"; return s;
}

int main()
{
	const Svar med = Spill(Vanskelighet::Hard, false), uten = Spill(Vanskelighet::Hard, true), vanlig = Spill(Vanskelighet::Vanlig, true, 2 * BYGDER);
	KREV(!med.froes && !med.doede, "den som følger med, skal ikke fryse på hard");
	KREV(uten.froes * 3 >= BYGDER, "den som glemmer vinteren, skal merke den på hard");
	KREV(uten.folk < med.folk, "bygda skal vokse saktere når vinteren glemmes");
	KREV(uten.minst >= 2 && uten.doede <= BYGDER * AAR, "hard skal ikke være nådeløs");
	KREV(vanlig.froes < 2 * uten.froes, "vanlig skal være snillere enn hard");
	KREV(vanlig.doede <= 2 * BYGDER / DOEDE_VANLIG && vanlig.flest <= 1, "på vanlig skal en som glemmer vinteren, sjelden miste noen, og aldri mer enn én");
	std::cout << sjekker << " sjekker, " << feil << " feil\n"; return feil != 0;
}
