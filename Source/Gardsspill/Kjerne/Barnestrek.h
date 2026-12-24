#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::barnestrek
{
enum class Sprell { Ingen, Kake, Ulv };
constexpr int TILLIT = 2, OPPFINNSOM = 5;
struct Barn
{
	int rop = 0, streker = 0;
	bool operator==(const Barn&) const = default;
};
struct Utfall
{
	Sprell sprell = Sprell::Ingen;
	int brukt = 0; // kaker som bygda trekker fra og fører som brukt
	bool avslort = false, trodd = false;
	bool operator==(const Utfall&) const = default;
};
// Én gang etter baksten per barn. Rop er bare påfunn, aldri et ekte angrep.
Utfall EtterBakst(Barn& b, int kaker, uint32_t slump);
bool Oppfinnsom(const Barn& b); // ved overgangen til voksen
void Skriv(std::ostream& o, const Barn& b);
bool Les(std::istream& i, Barn& b);
}
