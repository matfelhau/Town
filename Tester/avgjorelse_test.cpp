// Prøver hvordan folk blir enige: hva hver svarer og hvorfor, hvem som vinner, rådet fra spilleren, og det byen har bestemt.
// g++ -std=c++20 -O2 Tester/avgjorelse_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/avgjorelse && /tmp/avgjorelse
#include "../Source/Gardsspill/Kjerne/Avgjorelse.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::avgjorelse; using person::Akse; using person::Person;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
constexpr int BY = 3;

struct Bygda
{
	std::vector<Person> p; std::vector<Velger> v; minner::Minnebok b;
	explicit Bygda(int n) : p(size_t(n)) { for (int i = 0; i < n; ++i) { p[size_t(i)].saer = uint32_t(i) * 7919u; Velger q; q.id = i; q.hvem = &p[size_t(i)]; v.push_back(q); } }
	void Hendt(minner::Slag s, int fra, int til) { minner::Hendelse h; h.slag = s; h.dag = 1; h.av.by = BY; std::vector<minner::Vitne> l; for (int i = fra; i < til; ++i) { minner::Vitne w; w.id = i; w.kilde = minner::Kilde::Rammet; w.naer = minner::Naer::Selv; l.push_back(w); } minner::Skjedde(b, h, l); }
};
static Spm Om(Slag s) { Spm q; q.slag = s; q.gjelder.by = BY; q.navn = "Oakford"; q.dag = 2; return q; }

int main()
{
	const Byen godt{8, 4, 0}, trangt{1, 0, 0};
	{ // uten noe å hevne vil de fleste holde seg hjemme. Etter et angrep vil de slåss, og grunnen er minnet
		Bygda g(20); const Utfall foer = Avgjor(Om(Slag::Krig), g.v, g.b, godt); KREV(foer.valg == 0 && foer.stemmer[0] == 20, "krig: uten grunn"); g.Hendt(minner::Slag::Angrep, 0, 20); const Utfall u = Avgjor(Om(Slag::Krig), g.v, g.b, godt); KREV(u.valg == 1 && u.stemmer[1] > 15 && u.svar[0].grunn == Grunn::Hevn && u.svar[0].minne == 1, "krig: etter et angrep");
		for (Velger& v : g.v) v.barn = true; for (Person& p : g.p) p.trekk[int(Akse::Mot)] = -1; const Utfall r = Avgjor(Om(Slag::Krig), g.v, g.b, {1, 0, -80}); KREV(r.valg == 0, "krig: redde, sultne og svake"); KREV(r.svar[0].poeng > 0 && r.svar[0].grunn == Grunn::Svake, "krig: grunnen til at de er redde");
		for (const Svar& s : u.svar) { const Svar en = Mener(Om(Slag::Krig), Velger{s.id, &g.p[size_t(s.id)]}, g.b, godt); (void)en; } const Utfall igjen = Avgjor(Om(Slag::Krig), g.v, g.b, {1, 0, -80}); for (size_t i = 0; i < 20; ++i) KREV(igjen.svar[i].valg == r.svar[i].valg && igjen.svar[i].poeng == r.svar[i].poeng, "samme spørsmål, ulikt svar");
	}
	{ // fred og flyktninger
		Bygda g(20); KREV(Avgjor(Om(Slag::Fred), g.v, g.b, godt).valg == 1, "fred: ingen er sinte"); KREV(Avgjor(Om(Slag::Flyktninger), g.v, g.b, godt).valg == 1, "flyktninger: det er plass og mat"); const Utfall u = Avgjor(Om(Slag::Flyktninger), g.v, g.b, trangt); KREV(u.valg == 0 && u.svar[0].grunn == Grunn::Sult, "flyktninger: sultne og uten senger");
		for (Person& p : g.p) { p.saertrekk = person::Saer::Gavmild; p.trekk[int(Akse::Selskap)] = 1; } KREV(Avgjor(Om(Slag::Flyktninger), g.v, g.b, {5, 0, 0}).valg == 1, "flyktninger: gavmilde gjør plass"); g.Hendt(minner::Slag::Brann, 0, 20); KREV(Avgjor(Om(Slag::Flyktninger), g.v, g.b, {5, 0, 0}).valg == 0, "flyktninger: de som brente husene våre");
	}
	{ // likt gir det som er i dag, og rådet kan vippe det, men ikke mer
		Bygda g(2); g.p[0].trekk[int(Akse::Mot)] = 1; g.p[1].trekk[int(Akse::Mot)] = -1; g.Hendt(minner::Slag::Slagsmaal, 0, 2); Utfall u = Avgjor(Om(Slag::Krig), g.v, g.b, godt); KREV(u.stemmer[0] == 1 && u.stemmer[1] == 1 && u.valg == 0, "likt: " + std::to_string(u.stemmer[0]) + " mot " + std::to_string(u.stemmer[1]));
		u = Avgjor(Om(Slag::Krig), g.v, g.b, godt, {1, 60}); KREV(u.valg == 1 && u.svar[1].valg == 1, "råd: hjalp ikke"); Bygda f(10); f.Hendt(minner::Slag::Angrep, 0, 10); KREV(Avgjor(Om(Slag::Krig), f.v, f.b, godt, {0, 20}).valg == 1, "råd: folk har ikke det siste ordet"); KREV(Avgjor(Om(Slag::Krig), {}, f.b, godt).valg == 0, "ingen å spørre");
	}
	for (int s = 0; s < int(Slag::Antall); ++s) { std::set<std::string> l; for (int i = 0; i < Valgene(Slag(s)); ++i) l.insert(Valget(Slag(s), i)); KREV(int(l.size()) == Valgene(Slag(s)) && !l.count("") && *Valget(Slag(s), VALG) == 0, "tekst: valgene"); const std::string q = Sporsmaal(Om(Slag(s))); KREV((s >= OM_BYER) == (q.find("Oakford") == std::string::npos) && q.find('%') == std::string::npos, "tekst: spørsmålet"); } for (int i = 0; i < int(Grunn::Antall); ++i) KREV(*Hvorfor(Grunn(i)), "tekst: grunnen");
	{ // det byen har bestemt
		Vedtakene v; KREV(Gjelder(v, Regel::Porsjon) == 0, "vedtak: ingenting"); Utfall u; u.stemmer[0] = 3; u.stemmer[2] = 9; Vedta(v, Regel::Porsjon, 2, 40, &u); KREV(Gjelder(v, Regel::Porsjon) == 2 && v.regler[0].med == 9 && v.regler[0].mot == 3, "vedtak"); std::ostringstream o; Skriv(o, v); std::istringstream i(o.str()); Vedtakene k; KREV(Les(i, k) && k == v, "vedtak: lagringen"); for (const char* x : {"", "2 0 ", "1 1 5 0 0 0 0 ", "1 1 0 -1 0 0 0 ", "1 2 0 1 "}) { std::istringstream d(x); Vedtakene q; KREV(!Les(d, q), "vedtak: ødelagt fil"); }
	}
	{ // 200 folk med fulle minner
		Bygda g(200); for (int i = 0; i < 16; ++i) g.Hendt(i % 3 ? minner::Slag::Tyveri : minner::Slag::Gave, 0, 200); const auto a = std::chrono::steady_clock::now(); int n = 0; for (int i = 0; i < 100; ++i) n += Avgjor(Om(Slag(i % 3)), g.v, g.b, godt).valg; const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 100; printf("200 folk svarer på %.3f ms (%d)\n", ms, n); KREV(ms < 2.0, "fart");
	}
	printf("%d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
