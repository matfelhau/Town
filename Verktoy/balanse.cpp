// Fra roten: g++ -std=c++20 -O2 -pthread Verktoy/balanse.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/balanse
// /tmp/balanse [antall frø] [år] > balanse.csv
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <stdexcept>
using namespace gard;

enum class Stil { Rolig, Planlegger, Glemmer, Rask };

// Samme lysning og startvarer. Bare byggeplan og arbeidsdeling varierer.
static void Morgen(Bygd& g, Stil stil)
{
	auto bygg = [&](Slag s) {
		for (int y = 12; y <= 22; ++y) for (int x = 17; x <= 25; ++x)
			if (g.Bygg(s, x, y) >= 0) return true;
		return false;
	};
	const bool rask = stil == Stil::Rask, rolig = stil == Stil::Rolig;
	const int maal = rask ? 5 : 2;
	if (!rolig || g.Dag() % 4 == 1)
		while (int(g.Alle(Slag::Hus).size()+g.Alle(Slag::Tomt).size()) < maal && (rask || g.Alle(Slag::Tomt).empty()) && bygg(Slag::Hus)) {}
	if (g.Dag() == 1) while (g.Alle(Slag::Aaker).size() < (rolig ? 3u : 6u) && bygg(Slag::Aaker)) {}
	const bool vinter = g.Tid() == Aarstid::Vinter, bygger = !g.Alle(Slag::Tomt).empty();
	const bool plan = stil == Stil::Planlegger, glemmer = stil == Stil::Glemmer;
	const bool spar = plan && g.Antall(VED) < g.VedPerNatt()*g.Vinterdager()+10;
	const Jobb jobb[] = {glemmer && !bygger ? Jobb::Fiske : Jobb::Hogg,
		vinter && !glemmer ? Jobb::Fiske : Jobb::Dyrk, bygger ? Jobb::Bygg : spar ? Jobb::Hogg : Jobb::Baer,
		bygger && g.Antall(STEIN) < tall::HUS_STEIN ? Jobb::Gruve : Jobb::Fiske};
	int i = 0;
	for (const auto& f : g.folk) if (!f.barn)
	{
		Jobb j = i < 4 ? jobb[i] : rask && bygger && i == 4 ? Jobb::Bygg :
				(spar || (rolig && g.Antall(VED) < 50)) ? Jobb::Hogg : Jobb::Fiske;
		if (j != f.jobb) g.GiJobb(f.id, j);
		++i;
	}
}

int main(int argc, char** argv)
{
	int fro = 1;
	try
	{
		int antall = argc > 1 ? std::stoi(argv[1]) : 50, aar = argc > 2 ? std::stoi(argv[2]) : 2;
		if (antall < 1 || antall > 100000 || aar < 1 || aar > 100) throw std::runtime_error("ventet 1–100000 frø og 1–100 år");
		std::cout << "fro,aar,aarstid,folk,barn,mat,ved,dro,stil,grad\n";
		const char* navn[] = {"vaar","sommer","host","vinter"};
		const char* stiler[] = {"rolig","planlegger","glemmer","rask"};
		const char* grader[] = {"rolig","vanlig","hard"};
		for (int s = 0; s < 4; ++s) for (int v = 0; v < int(Vanskelighet::Antall); ++v)
		for (fro = 1; fro <= antall; ++fro)
		{
			Bygd g; g.NyDal(fro); g.vanskelighet = Vanskelighet(v);
			int dro = 0;
			while (g.Aar() <= aar)
			{
				const auto tid = g.Tid(); const int a = g.Aar();
				Morgen(g, Stil(s));
				for (int t = 0; t < DOGN; ++t) g.Tikk();
				for (auto& h : g.hendelser) if (h.slag == Hendelse::Dro) ++dro;
				g.hendelser.clear();
				if (g.Tid() == tid) continue;
				long long varer[VARER] = {};
				for (const auto& [id,t] : g.ting) for (int v=0; v<VARER; ++v) varer[v] += t.varer[v];
				for (const auto& f : g.folk) if (f.antall) varer[f.vare] += f.antall;
				for (int v=0; v<VARER; ++v) if (varer[v] != g.laget[v]-g.brukt[v]) throw std::runtime_error("regnskap på dag " + std::to_string(g.Dag()));
				int barn = 0;
				for (auto& f : g.folk) barn += f.barn;
				// Etter siste natt, inkludert utflytting ved morgenskiftet.
				std::cout << fro << ',' << a << ',' << navn[int(tid)] << ',' << g.folk.size() << ',' << barn << ',' << g.Mat() << ',' << g.Antall(VED) << ',' << dro << ',' << stiler[s] << ',' << grader[v] << '\n';
				dro = 0;
			}
		}
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
}
