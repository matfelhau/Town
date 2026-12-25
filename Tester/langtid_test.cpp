#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace gard;

static void Tall(long long n)
{
	constexpr int grense = std::numeric_limits<int>::max() * 9LL / 10;
	if (n < -grense || n > grense) throw std::runtime_error("nær heltallsgrensen: " + std::to_string(n));
}

static int Kontroller(Bygd& g, std::map<int, std::pair<int,int>>& foreldre)
{
	Tall(g.tikk);
	long long antall[VARER] = {};
	for (auto& [id, t] : g.ting)
	{
		for (int n : {id,t.mengde,t.arbeid,t.saadd,t.vaat,t.varme}) Tall(n);
		for (int v = 0; v < VARER; ++v)
		{
			Tall(t.varer[v]);
			if (t.varer[v] < 0) throw std::runtime_error("negativ beholdning");
			antall[v] += t.varer[v];
		}
	}
	int barn = 0;
	std::set<std::string> navn;
	std::set<int> folk;
	for (auto& f : g.folk)
	{
		for (int n : {f.id,f.alder,f.sult,f.sultet,f.frost,f.kulde,f.neste,f.friTid,f.kast,f.kurv,
			f.ordreFrist,f.behovVent,f.hjemmefra,f.plan.igjen,f.steg,f.stegAlt}) Tall(n);
		for (int n : f.evne) Tall(n);
		for (int n : f.behov.tall) Tall(n);
		if (!folk.insert(f.id).second || f.navn.empty() || !navn.insert(f.navn).second) throw std::runtime_error("navn eller id");
		if (f.antall < 0 || (f.antall && (f.vare < 0 || f.vare >= VARER))) throw std::runtime_error("ugyldig last");
		if (f.antall) antall[f.vare] += f.antall;
		barn += f.barn;
		if (f.partner >= 0)
		{
			auto p = g.Finn(f.partner);
			if (!p || p == &f || p->partner != f.id || p->barn || f.barn) throw std::runtime_error("ugyldig par");
		}
		// Id-ene øker, så foreldre med lavere id kan aldri danne en sirkel.
		auto par = std::make_pair(f.mor, f.far);
		if (foreldre.emplace(f.id, par).first->second != par || (f.mor >= 0 && f.mor == f.far)) throw std::runtime_error("endrede foreldre");
		for (int id : {f.mor, f.far}) if (id >= 0 && (id >= f.id || !foreldre.count(id))) throw std::runtime_error("ukjent forelder");
	}
	for (int v = 0; v < VARER; ++v)
	{
		Tall(g.laget[v]); Tall(g.brukt[v]);
		if (antall[v] != g.laget[v] - g.brukt[v]) throw std::runtime_error("regnskap vare " + std::to_string(v));
	}
	return barn;
}

int main(int argc, char**)
{
	Bygd g; g.NyDal(10);
	try
	{
		// Fast bolig og daglig påfyll holder folk i live gjennom hele prøven.
		g.NyTing(Slag::Hus, 23, 18, 3, 3);
		g.NyTing(Slag::Hus, 18, 19, 3, 3);
		const int lager = g.Alle(Slag::Lager).at(0);
		std::map<int, std::pair<int,int>> foreldre;
		Kontroller(g, foreldre);
		const size_t grunnlag = g.Lagre().size(), ting = g.ting.size();
		constexpr int dager = 4 * AARSDAGER;
		std::cout << "År Folk Barn Mat Ved Byte\n";
		for (int dag = 1; dag <= (argc > 1 ? 300 : 100) * dager; ++dag)
		{
			for (auto v : {KAAL, VED}) g.GiVarer(lager, v, Bygd::Rom() - g.Antall(v));
			for (int i = 0; i < DOGN; ++i) g.Tikk();
			g.hendelser.clear();
			const int barn = Kontroller(g, foreldre);
			const size_t byte = g.Lagre().size();
			// Plass til lengre tall, minner, bekjentskaper og ruter, men ikke en voksende logg. En grav blir stående for alltid, og må klare seg med 128 byte.
			if (byte > grunnlag + 2048 * g.folk.size() + 128 * (std::max(ting, g.ting.size()) - ting) + 128 * g.graver.size()) throw std::runtime_error("lagringen vokser");
			if (dag % (10 * dager) == 0)
				std::cout << dag / dager << " " << g.folk.size() << " " << barn << " " << g.Mat() << " " << g.Antall(VED) << " " << byte << "\n";
		}
	}
	catch (const std::exception& e) { std::cerr << "Frø 10 dag " << g.Dag() << ": " << e.what() << "\n"; return 1; }
}
