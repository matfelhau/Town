// Tester/vekst.sh setter inn målere i midlertidige kopier av reglene.
// Trekk fra tiden i underkall slik at samme tid ikke regnes flere ganger.
#include <chrono>
#include <map>
#include <string>
namespace vekst {
using Klokke = std::chrono::steady_clock;
inline std::map<std::string,double> tid;
struct Maal
{
	inline static Maal* aktiv = nullptr;
	Maal* over = aktiv;
	double& sum;
	double under = 0;
	Klokke::time_point start;
	explicit Maal(double& s) : sum(s), start(Klokke::now()) { aktiv = this; }
	~Maal()
	{
		double t = std::chrono::duration<double,std::micro>(Klokke::now()-start).count();
		sum += t-under;
		if (over) over->under += t;
		aktiv = over;
	}
};
}

#ifndef VEKST_DEL
#include "../Tester/storbygd.h"
#include <iostream>
#include <iomanip>
using namespace vekst;
int main(int argc, char** argv)
{
	int tikk = argc > 1 ? std::stoi(argv[1]) : 600;
	if (tikk < 1) return 1;
	std::cout << std::fixed << std::setprecision(3);
	for (int k : {1,3})
	{
		std::map<std::string,double> grunn;
		for (int n : {30,100,300})
		{
			auto g = storbygd::Verden(144*k,102*k,144*k,102*k,n);
			if (int(g.folk.size()) != n) { std::cerr << "Frø 7, feil folketall " << g.folk.size() << " ventet " << n << "\n"; return 1; }
			for (int i=0; i<100; ++i) g.Tikk();
			for (auto& [navn,t] : tid) t = 0;
			auto start = Klokke::now();
			for (int i=0; i<tikk; ++i) g.Tikk();
			double snitt = std::chrono::duration<double,std::micro>(Klokke::now()-start).count()/tikk;
			std::cout << 144*k << "x" << 102*k << " " << n << " folk, " << snitt << " us/tikk\n";
			std::vector<std::pair<double,std::string>> deler;
			for (auto& [navn,t] : tid) if (t>0) deler.emplace_back(t/tikk,navn);
			std::sort(deler.rbegin(),deler.rend());
			for (auto& [t,navn] : deler)
			{
				if (n == 30) grunn[navn] = t;
				std::cout << "  " << navn << " " << t << " us/tikk";
				if (n > 30 && grunn[navn] > 0)
				{
					const double vekst = (t/n)/(grunn[navn]/30);
					std::cout << " " << vekst << " x per person" << (vekst > 1 ? " (øker)" : "");
				}
				std::cout << "\n";
			}
		}
	}
}
#endif
