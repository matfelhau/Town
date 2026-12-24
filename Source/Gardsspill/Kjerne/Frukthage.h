#pragma once
#include "Tall.h"
#include <iosfwd>
#include <iterator>

namespace gard::frukthage
{
constexpr int AAR = 4 * tall::AARSDAGER, BAERER = 2; // hele år fra planting
struct Sort { const char* navn; int avling, gammel, senavling; };
// Sortnummeret lagres. Legg nye sorter sist.
inline constexpr Sort SORTER[] = {
	{"Apple", 8, 12, 4},
	{"Pear", 7, 12, 4},
	{"Plum", 6, 10, 3},
	{"Cherry", 5, 10, 3},
};
struct Tre
{
	int sort = 0, plantet = 1, sist = 0; // nummer i SORTER, dag plantet og siste år med uttak
	bool operator==(const Tre&) const = default;
};
struct Tid { int dag, aar; bool host; }; // dag siden spillet startet, året i bygda og om det er høst
int Avling(const Tre& t, Tid naa); // det som henger på treet nå
int Host(Tre& t, Tid naa); // plukk alt og før svaret som laget
void Skriv(std::ostream& ut, const Tre& t);
bool Les(std::istream& inn, Tre& t, Tid naa);
}
