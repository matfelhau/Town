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
struct Svar { int froes = 0, kalde = 0, doede = 0, minst = 99; double folk = 0; };
static Svar Spill(Vanskelighet v, bool glemmer, int bygder = BYGDER)
{
	Svar s; std::mutex laas; std::atomic<int> neste{0}; std::vector<std::thread> traader;
	for (int i = 0; i < 4; ++i) traader.emplace_back([&] { for (int k; (k = neste++) < bygder;)
	{
		Bygd g; g.NyVerden(uint32_t(k + 9) * 7919u, 41); g.vanskelighet = v; Provespiller p; p.glemmer = glemmer; int kalde = 0;
		for (int t = 0; t < AAR * 4 * AARSDAGER * DOGN; ++t) { p.Tikk(g, 600); g.Tikk(); for (const auto& h : g.hendelser) kalde += h.slag == Hendelse::Kaldt; g.hendelser.clear(); }
		std::lock_guard<std::mutex> l(laas); s.froes += kalde > 0; s.kalde += kalde; s.doede += int(g.dode[int(person::Dodsfall::Kulde)]); s.minst = std::min(s.minst, int(g.folk.size())); s.folk += double(g.folk.size()) / bygder;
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
	KREV(vanlig.froes < uten.froes && vanlig.doede <= 2, "vanlig skal være snillere enn hard, og én bygd av åtte er det meste som skal miste noen"); // målt over 32 bygder: én
	std::cout << sjekker << " sjekker, " << feil << " feil\n"; return feil != 0;
}
