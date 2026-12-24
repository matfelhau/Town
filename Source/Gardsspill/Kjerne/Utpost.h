#pragma once
#include "Vare.h"
#include <array>
#include <cstdint>
#include <iosfwd>
#include <vector>

namespace gard::utpost
{
constexpr int MAKS_FOLK = 4, UTSLITT = 6, BYTTE = UTSLITT - 1, MAALTIDER = 3;
constexpr int TAP_PROSENT = 20, TAP_DELER = 2;
inline constexpr Vare MAT[] = {FISK, KAAL, BAER};
using Lager = std::array<int, VARER>;
using Lag = std::vector<int>; // numrene til frivillige
struct Post
{
	Lag folk;
	int dager = 0;
	Lager varer{};
	bool operator==(const Post&) const = default;
};
struct Sending { int sendt = 0, framme = 0, tapt = 0; bool operator==(const Sending&) const = default; };
struct Rapport
{
	Lag hjem;
	Lager spist{}, medHjem{};
	bool fremmede = false;
	bool operator==(const Rapport&) const = default;
};

bool Start(Post& p, const Lag& lag);
Sending SendMat(Post& p, Vare vare, int antall, std::uint32_t slump); // trekk sendt fra bygda og før tapt som brukt
int Lever(Post& p, Vare vare, int antall); // fra arbeidet på stedet, svarer hvor mye som fikk plass
int SendHjem(Post& p, Vare vare, int antall); // legg svaret til i bygda
Rapport Morgen(Post& p, bool serFremmede, const Lag& avloesere); // etter levering. Hele laget går hjem ved matmangel
void Skriv(std::ostream& o, const Post& p);
bool Les(std::istream& i, Post& p);
}
