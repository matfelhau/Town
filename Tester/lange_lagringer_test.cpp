// Uten argument: kortprøve. Full serie: lange_lagringer 1 5 240 100 (første frø, antall, døgn, mellomrom).
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace gard;

static void Lik(const std::string& a, const std::string& b, const char* hvor)
{
	if (a == b) return;
	size_t n = std::mismatch(a.begin(),a.end(),b.begin(),b.end()).first - a.begin();
	throw std::runtime_error(std::string(hvor) + ", første avvik ved byte " + std::to_string(n));
}

static void Regnskap(const Bygd& g)
{
	long long n[VARER] = {};
	for (const auto& [id,t] : g.ting) for (int v = 0; v < VARER; ++v)
	{
		if (t.varer[v] < 0) throw std::runtime_error("negativ beholdning");
		n[v] += t.varer[v];
	}
	for (const auto& f : g.folk) if (f.antall)
	{
		if (f.antall < 0 || f.vare < 0 || f.vare >= VARER) throw std::runtime_error("ugyldig last");
		n[f.vare] += f.antall;
	}
	for (int v = 0; v < VARER; ++v) if (n[v] != g.laget[v]-g.brukt[v])
		throw std::runtime_error("regnskapsfeil for vare " + std::to_string(v));
}

static void Spill(int fro, int dager, int hver, int aktiv)
{
	Bygd g; g.NyVerden(fro); Provespiller a, b;
	const auto start = g.tikk; auto minst = g.folk.size(), flest = minst;
	std::unique_ptr<Bygd> lest;
	int dag = 0, lastet = 0, like = 0;
	try
	{
		for (dag = 1; dag <= dager; ++dag)
		{
			for (int t = 0; t < DOGN; ++t)
			{
				if (dag <= aktiv) { a.Tikk(g,100); if (lest) b.Tikk(*lest,100); }
				g.Tikk(); g.hendelser.clear();
				if (lest) { lest->Tikk(); lest->hendelser.clear(); }
				minst = std::min(minst,g.folk.size()); flest = std::max(flest,g.folk.size());
			}
			Regnskap(g); if (lest) Regnskap(*lest);
			if (g.tikk != start + dag*DOGN || (lest && lest->tikk != g.tikk)) throw std::runtime_error("feil spilletid");
			if (dag < hver && dag % 25 == 0) std::cout << "Frø " << fro << " døgn " << dag << " folk " << g.folk.size() << std::endl;
			if (dag < hver) continue;
			const auto fasit = g.Lagre();
			if (lest) { Lik(fasit,lest->Lagre(),"fortsettelse"); ++like; }
			if (dag % hver == 0)
			{
				// En helt ny bygd hver gang, slik at ingen gamle felt kan skjule feil.
				lest = std::make_unique<Bygd>(); b = a;
				if (!lest->Last(fasit)) throw std::runtime_error("Last avviste lagringen");
				Regnskap(*lest); Lik(fasit,lest->Lagre(),"rett etter lasting"); ++lastet;
			}
			if (dag % hver == 0 || dag == dager || dag % 25 == 0)
				std::cout << "Frø " << fro << " døgn " << dag << " folk " << g.folk.size() << " min/maks " << minst << "/" << flest << " byte " << fasit.size()
					<< " lastinger " << lastet << " like døgn " << like << std::endl;
		}
	}
	catch (const std::exception& e)
	{
		throw std::runtime_error("Frø " + std::to_string(fro) + " døgn " + std::to_string(dag) + ": " + e.what());
	}
}

int main(int argc, char** argv)
{
	try
	{
		const int start = argc > 1 ? std::stoi(argv[1]) : 1, antall = argc > 2 ? std::stoi(argv[2]) : 1;
		const int dager = argc > 3 ? std::stoi(argv[3]) : 12, hver = argc > 4 ? std::stoi(argv[4]) : 5;
		const int aktiv = argc > 5 ? std::stoi(argv[5]) : 2*4*AARSDAGER;
		if (start < 0 || start > 1000000 || antall < 1 || antall > 5 || hver < 1 || dager <= hver || dager > 20*4*AARSDAGER || aktiv < 0 || argc > 6)
			throw std::invalid_argument("oppgi første frø, 1–5 frø, døgn og kortere mellomrom, eventuelt antall aktive døgn");
		for (int i = 0; i < antall; ++i) Spill(start+i,dager,hver,aktiv);
	}
	catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
