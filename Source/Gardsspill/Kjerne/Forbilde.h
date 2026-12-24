#pragma once
// Ungdommen får se flere fag før voksenlivet. Ingen jobb settes her.
#include "Person.h"
#include <array>
#include <iosfwd>
#include <span>

namespace gard::forbilde
{
using person::Fag;
constexpr int VERSJON = 1, DAGER = 6, PER_FAG = 2;
constexpr int INTERESSE = 30, SER_OPP_TIL = 10, PROVD = 3;
using Fagliste = std::array<int, person::FAG>;
struct Voksen
{
	int id = -1; Fag fag = Fag::Ingen;
	int tillit = 0, flid = 0; // ungdommens forhold til den voksne, og den voksnes trekk fra -1 til 1
};
struct Ungdom
{
	int dager = 0, forbilde = -1;
	Fag laert = Fag::Ingen, sist = Fag::Ingen, yrke = Fag::Ingen;
	bool savnet = false;
	Fagliste provd{};
	bool operator==(const Ungdom&) const = default;
};
struct Dag
{
	int hos = -1, hermer = 0; // id og fliden den unge tar etter i dag, også når den er negativ
	Fag prover = Fag::Ingen, valgt = Fag::Ingen; // valgt meldes bare én gang
	bool operator==(const Dag&) const = default;
};
// Hver morgen de siste DAGER dagene før voksen alder. Bare levende voksne som kan ta imot, og ett tall fra Slump.
// Interesse per fag fra den unges egne trekk, -1 misliker, 0 nøytral, 1 liker.
Dag Morgen(Ungdom& u, std::span<const Voksen> voksne, const Fagliste& interesse, uint32_t slump);
void Dode(Ungdom& u, int id); // meld dødsfallet, også om personen ikke er på jobb
void Skriv(std::ostream& o, const Ungdom& u);
bool Les(std::istream& i, Ungdom& u);
}
