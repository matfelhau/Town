#include "../Source/Gardsspill/Kjerne/Baatlag.h"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard::baatlag;
using namespace gard::seilas;
static unsigned fro;
#define KREV(x) do { if (!(x)) { std::cerr << "Frø " << fro << ", linje " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (false)

static void Deling()
{
	for (int antall = MINST; antall <= MEST; ++antall)
	{
		Hjemkomst h;
		for (int i = 0; i < antall; ++i) h.tur.folk.push_back({i, 50});
		for (int n = 0; n <= LAST + 1; ++n)
		{
			const int fisk = n > LAST ? INT_MAX : n;
			h.tur.fisk = fisk; const auto a = Del(h);
			long long sum = a.lager;
			KREV(a.suppe == (fisk > 0 && fisk < 2 * antall));
			KREV(a.lott.size() == (fisk ? size_t(antall) : 0));
			for (const auto& [id, del] : a.lott) { KREV(id >= 0 && id < antall && del == fisk / (2 * antall)); sum += del; }
			KREV(sum == fisk && a.lager >= fisk / 2);
		}
		h.baat = false; KREV(Del(h) == Fangst{});
	}
}

static int Reis(Flaate& f, int baat, const Valg& valg, int dag)
{
	return f.LaUt(baat, Maal::Fiske, 0, 0, 100, 0, valg.lag, 100, 100, dag, Vaer::Stille);
}

static std::string ToBaater(bool last)
{
	Flaate f; f.fro = fro; Brygge b;
	const int en = f.NyBaat("Gull"), to = f.NyBaat("Idun");
	const std::vector<Person> folk{{0, 80}, {1, 80}, {0, 80}, {2, 100, false}, {3, 100, true, false}, {4, 70}, {5, 70}};
	KREV(Velg(b, f, folk, MINST-1).lag.empty());
	const auto lag = Velg(b, f, folk, 2);
	KREV((lag.lag == std::vector<Deltaker>{{0, 80}, {1, 80}}));
	const int a = Reis(f, en, lag, 1); KREV(a > 0 && Reis(f, to, lag, 1) == -1);
	const auto neste = Velg(b, f, folk, MEST);
	KREV((neste.lag == std::vector<Deltaker>{{4, 70}, {5, 70}}));
	const int d = Reis(f, to, neste, 1); KREV(d > 0 && Velg(b, f, folk, MEST).lag.empty());
	const std::vector<Person> venter{{0, 80}, {7, 70, true, true, 5}, {8, 70}};
	Morgen(b, f, venter); KREV(b.lys.empty());
	f.turer.at(a).sent = f.turer.at(d).sent = true;
	Morgen(b, f, venter); KREV(b.lys.size() == 2 && b.lys.at(a) == 8 && b.lys.at(d) == 7);
	KREV(Velg(b, f, venter, 2).lag.empty());
	if (last)
	{
		std::stringstream fil; Skriv(fil, b); f.Skriv(fil); b = {}; f = {};
		KREV(Les(fil, b) && f.Les(fil));
	}
	std::ostringstream svar; Skriv(svar, b);
	for (int dag = 2; dag <= 4; ++dag)
	{
		const auto hjemme = f.Morgen(dag, Vaer::Stille, fro + dag, {});
		Morgen(b, f, {{6, 60}, {7, 70}, {8, 70}});
		if (dag < 4) KREV(b.lys.at(a) == 8 && b.lys.at(d) == 7);
		else KREV(b.lys.empty() && hjemme.size() == 2);
		for (const auto& h : hjemme)
		{
			const Fangst fangst = Del(h);
			svar << fangst.lager << ' ' << fangst.suppe << ' ';
			for (const auto& [id, n] : fangst.lott) svar << id << ' ' << n << ' ';
		}
	}
	KREV(Velg(b, f, folk, 2) == lag);
	f.Skriv(svar); return svar.str();
}

static void Sjoebein()
{
	Flaate f; f.fro = fro;
	int id = 0; while (id < 1000 && !f.Sjosyk(id)) ++id;
	KREV(id < 1000);
	const int baat = f.NyBaat("Storm");
	int dag = 1;
	for (int tur = 0; tur < SJOBEIN; ++tur)
	{
		KREV(Velg({}, f, {{id, 49}}, 2).bryggefiske == std::vector<int>{id});
		const auto lag = Velg({}, f, {{id, 50}, {1001, 100}}, 2);
		f.Lapp(baat, 100); KREV(Reis(f, baat, lag, dag) > 0);
		for (int i = 0; i < 3; ++i) { ++dag; f.Morgen(dag, Vaer::Stille, fro + dag, {}); }
		KREV(!f.Paa(id));
	}
	KREV(Velg({}, f, {{id, 49}, {1001, 100}}, 2).lag.size() == 2);
}

static void Grenser()
{
	Flaate f; Brygge b; f.turer[1].sent = true;
	Morgen(b,f,{{-1,90},{0,80},{1,70}}); KREV(b.lys.contains(1) && b.lys.at(1) == 0);
	const auto valg = Velg({},f,{{-1,100},{8,80},{1,80},{4,90},{0,60}},3);
	KREV((valg.lag == std::vector<Deltaker>{{4,90},{1,80},{8,80}}));

	Hjemkomst h; h.tur.fisk = 8; h.druknet = 2;
	h.tur.folk = {{-1,50},{0,50},{2,50}};
	const auto del = Del(h);
	KREV(del.lager == 4 && del.lott.size() == 1 && del.lott.contains(0) && del.lott.at(0) == 4);

	std::istringstream tom("1 0"); KREV(Les(tom,b) && b.lys.empty());
	std::stringstream full; full << "1 10000 ";
	for (int i = 0; i < 10000; ++i) full << i+1 << ' ' << i << ' ';
	KREV(Les(full,b) && b.lys.size() == 10000 && b.lys.contains(1) && b.lys.at(1) == 0);
}

int main()
{
	Grenser();
	Deling();
	Brygge b; b.lys[2] = 0;
	for (const char* feil : {"2 0", "1 -1", "1 10001", "1 1 0 3", "1 1 1 -1", "1 2 1 2 1 3", "1 2 1 3 2 3", "1 1 2"})
	{
		const auto gammel = b; std::istringstream inn(feil); KREV(!Les(inn, b) && b == gammel);
	}
	for (fro = 1; fro <= 100; ++fro)
	{
		const auto svar = ToBaater(false); KREV(svar == ToBaater(true) && svar == ToBaater(false)); Sjoebein();
	}
	std::cout << "Båtlag: 100 frø, to båter, lys på bryggen, sjøbein og deling av fangst OK\n";
}
