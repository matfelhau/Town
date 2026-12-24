// Fra roten: g++ -std=c++20 -O2 -pthread Verktoy/balanse.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/balanse
// /tmp/balanse [antall frø] [år] > balanse.csv
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <stdexcept>
using namespace gard;

// Bygg i lysningen. Samme enkle prioritering hver morgen, uten påfyll.
static void Morgen(Bygd& g)
{
	auto bygg = [&](Slag s) {
		for (int y = 12; y <= 22; ++y) for (int x = 17; x <= 25; ++x)
			if (g.Bygg(s, x, y) >= 0) return true;
		return false;
	};
	if (g.Alle(Slag::Hus).size() < 2 && g.Alle(Slag::Tomt).empty()) bygg(Slag::Hus);
	if (g.Dag() == 1) while (g.Alle(Slag::Aaker).size() < 6 && bygg(Slag::Aaker)) {}
	const bool vinter = g.Tid() == Aarstid::Vinter, bygger = !g.Alle(Slag::Tomt).empty();
	const Jobb jobb[] = {Jobb::Hogg, vinter ? Jobb::Fiske : Jobb::Dyrk, bygger ? Jobb::Bygg : Jobb::Baer,
		bygger && g.Antall(STEIN) < tall::HUS_STEIN ? Jobb::Gruve : Jobb::Fiske};
	int i = 0;
	for (const auto& f : g.folk) if (!f.barn)
	{
		Jobb j = i < 4 ? jobb[i] : g.Antall(VED) < 50 ? Jobb::Hogg : Jobb::Fiske;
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
		std::cout << "fro,aar,aarstid,folk,barn,mat,ved,dro\n";
		const char* navn[] = {"vaar","sommer","host","vinter"};
		for (; fro <= antall; ++fro)
		{
			Bygd g; g.NyDal(fro);
			int dro = 0;
			while (g.Aar() <= aar)
			{
				const auto tid = g.Tid(); const int a = g.Aar();
				Morgen(g);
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
				std::cout << fro << ',' << a << ',' << navn[int(tid)] << ',' << g.folk.size() << ',' << barn << ',' << g.Mat() << ',' << g.Antall(VED) << ',' << dro << '\n';
				dro = 0;
			}
		}
	}
	catch (const std::exception& e) { std::cerr << "Frø " << fro << " " << e.what() << "\n"; return 1; }
}
