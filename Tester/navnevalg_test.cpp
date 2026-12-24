#include "../Source/Gardsspill/Kjerne/Navnevalg.h"
#include <iostream>
#include <sstream>
#include <vector>

using namespace gard::navnevalg;
#define PROV(...) do { if (!(__VA_ARGS__)) { std::cerr << "Feil på linje " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; return 1; } } while (false)

int main()
{
	// Nøyaktig venneterskel. Ved like poeng skal laveste nummer vinne uansett rekkefølge.
	const Nabo null{0, true, true, false, gard::person::VENN, 0};
	const Nabo to{2, true, true, false, 0, gard::person::VENN};
	const Nabo stigende[] = {null, to}, synkende[] = {to, null};
	PROV(Velg({}, "Hazel", stigende, 0).barn.fadder == 0);
	PROV(Velg({}, "Hazel", synkende, 0).barn.fadder == 0);
	Nabo alle[] = {
		{1, false, true, false, 100, 100, true}, // død
		{2, true, false, false, 100, 100, true}, // barn
		{3, true, true, true, 100, 100, true},   // forelder
		{4, true, true, false, 39, 39},          // ingen venn
		{5, true, true, false, 60, 20},
		{6, true, true, false, 35, 50},
	};
	const Slekt slekt[] = {{"Ivy"}, {"Ivy", false, true}, {"Fern", false}, {"Wren", false, true}};
	int minner = 0;
	for (int fro = 0; fro < PROSENT; ++fro)
	{
		auto valg = Velg(slekt, "Hazel", alle, fro);
		PROV(valg == Velg(slekt, "Hazel", alle, fro));
		PROV(valg.navn == "Wren" || valg.navn == "Hazel");
		minner += valg.navn == "Wren";
		PROV(valg.barn.fadder == 6 && Fadder(valg.barn, alle) == 6);
		PROV(Velg(slekt, "Ivy", alle, fro).navn == "Wren");
	}
	PROV(minner == MINNE);
	PROV(Velg(slekt, "Pip", std::span(alle).first(4), 0).barn.fadder == -1);
	PROV(Velg({}, "", {}, 0).navn == RESERVE);
	std::vector<Slekt> familie{{"Pip", false}, {"Pip2"}, {"Pip4"}};
	for (int i = 0; i < 40; ++i)
	{
		auto valg = Velg(familie, "Pip", alle, 0);
		for (const auto& s : familie) PROV(!s.lever || s.navn != valg.navn);
		if (i == 0) PROV(valg.navn == "Pip");
		if (i == 1) PROV(valg.navn == "Pip3");
		familie.push_back({valg.navn});
	}

	auto barn = Velg(slekt, "Fern", alle, 0).barn;
	PROV(Morgen(barn, alle) == Hvile{TROTT, -1} && barn.netter == NETTER - 1);
	std::stringstream fil;
	Skriv(fil, barn);
	Oppvekst lest;
	PROV(Les(fil, lest) && lest == barn);
	alle[4].tarVakt = true;
	PROV(Morgen(barn, alle) == Hvile{PROSENT, 5});
	PROV(Morgen(lest, alle) == Hvile{PROSENT, 5} && lest == barn);
	alle[4].tarVakt = false;
	alle[5].lever = false;
	PROV(Fadder(barn, alle) == -1);
	while (barn.netter > 0)
	{
		PROV(Morgen(barn, alle) == Hvile{TROTT, -1});
		PROV(Morgen(lest, alle) == Hvile{TROTT, -1} && lest == barn);
	}
	PROV(barn.fadder == -1 && Morgen(barn, alle) == Hvile{PROSENT, -1});
	PROV(Velg(slekt, "Ivy", alle, 1).barn.fadder == 5);
	std::istringstream ukjent("2 5 3"), kortFil("1 42"), lav("1 -99 -42"), hoy("1 6 999");
	PROV(!Les(ukjent, barn) && !Les(kortFil, barn) && barn == lest);
	PROV(Les(lav, barn) && barn == Oppvekst{});
	PROV(Les(hoy, barn) && barn.netter == NETTER && Fadder(barn, alle) == -1);
	std::cout << "OK: 100 frø, 40 navnevalg i én familie, fadder, hvile og lagring.\n";
}
