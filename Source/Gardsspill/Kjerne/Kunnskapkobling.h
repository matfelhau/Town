#pragma once
#include "Kunnskap.h"
#include "Person.h"
#include <array>

namespace gard { class Bygd; }
namespace gard::kunnskapkobling
{
constexpr int UTGAVE = 1;
constexpr int NIVAA[] = {1500,4000,person::MESTER}; // lærling, faglært, mester i person::Nivaa
struct Maal
{
	kunnskap::Kilde kilde;
	int kjent = 0, alene = 0, borte = 0;
	bool operator==(const Maal&) const = default;
};
struct Forsok
{
	int dager = 0;
	std::array<std::array<Maal,person::FAG>,std::size(NIVAA)> fag;
	bool operator==(const Forsok&) const = default;
};
void Morgen(Forsok& f, const Bygd& g);
void Skriv(std::ostream& o, const Forsok& f);
bool Les(std::istream& i, Forsok& f);
}
