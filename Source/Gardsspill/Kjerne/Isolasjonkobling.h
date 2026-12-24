#pragma once
#include "Isolasjon.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::isolasjon
{
struct Kobling { std::map<int, Hus> hus; }; // bare familier med feber
struct Valgene
{
	int nye = 0, stengte = 0, utenHus = 0; // nye perioder, nye stengte hus og syke uten hus i dag
	bool operator==(const Valgene&) const = default;
};
struct Natt
{
	int aapent = 0, valgt = 0, alle = 0; // forventet antall nye smittede i hundredeler
	int syke = 0, stengte = 0, faerreKontakter = 0;
	bool operator==(const Natt&) const = default;
};

Valgene Velg(Kobling& k, const Bygd& g, uint32_t slump); // etter feberen om morgenen, eget tall utenfra
Natt Sammenlign(const Kobling& k, const Bygd& g); // siste tikk før morgenen
void Skriv(std::ostream& o, const Kobling& k);
bool Les(std::istream& i, Kobling& k);
}
