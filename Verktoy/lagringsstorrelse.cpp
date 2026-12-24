// g++ -std=c++20 -O2 -pthread Verktoy/lagringsstorrelse.cpp Source/Gardsspill/Kjerne/*.cpp -o lagring
// ./lagring [antall fro] [siste aar] [sekunder]. Ett morgenoppgjor per dag, uten arbeid mellom morgenene.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Deler.h"
#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace gard;
using Klokke = std::chrono::steady_clock;

static void Krev(bool ok, const std::string& hva)
{
	if (!ok) throw std::runtime_error(hva);
}

// Les fra den virkelige GARD-teksten. Tell med navn, lengder og mellomrom.
// Grensene følger Bygd::Lagre. Sjekk delene mot spillets egne skrivere.
static void Maal(const Bygd& g, int fro, int aar)
{
	const std::string s = g.Lagre();
	std::ostringstream ut;
	ut << fro << ',' << g.folk.size() << ',' << aar << ',' << g.graver.size() << ',' << s.size();
	size_t pos = 0, fra = 0, sum = 0;
	const auto del = [&]() { ut << ',' << pos - fra; sum += pos - fra; fra = pos; };
	const auto tekst = [&](const std::string& bit) {
		Krev(s.compare(pos, bit.size(), bit) == 0, "uventet innhold ved byte " + std::to_string(pos));
		pos += bit.size();
	};
	const auto tall = [&]() {
		long long n;
		const auto [p, feil] = std::from_chars(s.data() + pos, s.data() + s.size(), n);
		Krev(feil == std::errc{} && p < s.data() + s.size() && *p == ' ', "mangler tall");
		pos = size_t(p - s.data()) + 1;
		return n;
	};
	const auto hopp = [&](size_t n) { for (size_t i = 0; i < n; ++i) tall(); };
	constexpr int varer = int(BAER) + 1; // de senere varene står i egne deler
	tekst("GARD"); hopp(16); del();
	hopp(2 * varer); del();
	Krev(g.Vokser(), "venter et kart med felt");
	const auto felt = tall();
	for (long long i = 0; i < felt; ++i)
	{
		tall();
		for (int igjen = FELTB * FELTH; igjen > 0;)
		{
			const auto n = tall(); Krev(n > 0 && n <= igjen, "feil kartlengde"); igjen -= int(n); tall();
		}
	}
	del();
	Krev(tall() == static_cast<long long>(g.ting.size()), "feil antall ting");
	hopp(g.ting.size() * (12 + varer)); del();
	std::ostringstream hus; hus << g.hus.size() << ' ';
	for (const auto& [id, h] : g.hus) { hus << id << ' '; husbygg::Skriv(hus, h); }
	tekst(hus.str()); del();
	Krev(tall() == static_cast<long long>(g.folk.size()), "feil antall folk");
	std::ostringstream byer; byer << "BYER "; nabo::Skriv(byer, g.utland); byer << ' '; g.dagbok.Skriv(byer); g.teller.Skriv(byer); byer << ' ';
	pos = s.find(byer.str(), pos); Krev(pos != std::string::npos, "mangler BYER"); del();
	tekst(byer.str()); del();
	Krev(g.ferder.empty(), "oppsettet har sendt folk bort"); tekst("0 "); del();
	tekst("LIV ");
	std::ostringstream liv;
	for (const Folk& f : g.folk) { livslop::Skriv(liv, f.liv); liv << f.verge << ' '; }
	tekst(liv.str()); del();
	std::ostringstream graver; graver << g.graver.size() << ' ';
	for (const auto& grav : g.graver) livslop::Skriv(graver, grav);
	tekst(graver.str()); del();
	std::ostringstream mat; rasjon::Skriv(mat, g.porsjon);
	tekst(mat.str()); hopp(person::FORSTE_DODSFALL); del();
	Krev(tall() == static_cast<long long>(g.dratt.size()), "feil antall utflyttede");
	hopp(3 * g.dratt.size()); del();
	std::ostringstream langt; langt << "LANGT "; g.steder.Skriv(langt);
	for (int n : g.funnet) langt << n << ' ';
	tekst(langt.str()); del();
	for (const auto& d : Deler::Alle()) { tekst(Deler::Skriv(g, {d})); del(); }
	tekst("SUM "); const auto slutt = s.find(' ', pos);
	Krev(slutt != std::string::npos && slutt > pos, "mangler sum");
	pos = slutt; tekst(" KNAUS SLUTT"); del();
	Krev(sum == s.size(), "delene stemmer ikke med Lagre");
	std::cout << ut.str() << std::endl;
}

static void HoldFolketall(Bygd& g, int folk)
{
	while (int(g.folk.size()) > folk) Krev(Juks::Fjern(g, g.folk.back().id), "kan ikke flytte ut");
	const auto& b = g.ting.at(g.Alle(Slag::Baal).at(0));
	while (int(g.folk.size()) < folk) Krev(Juks::NyVoksen(g, g.folk.size() % 2 == 0, false, b.x, b.y + 2) >= 0, "kan ikke flytte inn");
}

static int Les(std::string_view a, int maks)
{
	int n;
	const auto [p, e] = std::from_chars(a.data(), a.data() + a.size(), n);
	Krev(e == std::errc{} && p == a.data() + a.size() && n >= 1 && n <= maks, "ugyldig argument");
	return n;
}

int main(int argc, char** argv)
{
	int fro = 0, antall = 0, dag = 0;
	try
	{
		Krev(argc <= 4, "lagring [antall fro] [siste aar] [sekunder]");
		const int mange = argc > 1 ? Les(argv[1], 10000) : 1, aar = argc > 2 ? Les(argv[2], 50) : 50;
		const auto frist = Klokke::now() + std::chrono::seconds(argc > 3 ? Les(argv[3], 1200) : 55);
		std::cout << "fro,folk,aar,graver,byte,hode,varer,kart,ting,hus,personer,BYER,ferder,LIV_folk,LIV_graver,LIV_mat_og_dode,LIV_dratt,LANGT";
		for (const auto& d : Deler::Alle()) std::cout << ',' << d.navn;
		std::cout << ",SUM" << std::endl;
		constexpr int dager = 4 * AARSDAGER;
		for (fro = 1; fro <= mange; ++fro) for (int folk : {10, 100})
		{
			antall = folk; dag = 0;
			Bygd g; g.NyVerden(fro, 5); HoldFolketall(g, folk);
			for (dag = 1; dag <= aar * dager; ++dag)
			{
				Krev(Klokke::now() < frist, "tidsgrense");
				Juks::Fram(g, 1); HoldFolketall(g, folk);
				if (dag == dager || dag == 10 * dager || dag == aar * dager) Maal(g, fro, dag / dager);
			}
		}
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << ", fro " << fro << ", folk " << antall << ", dag " << dag << '\n';
		return 1;
	}
}
