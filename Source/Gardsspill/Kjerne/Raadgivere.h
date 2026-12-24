#pragma once
#include <array>
#include <iosfwd>
#include <optional>

namespace gard::raadgivere
{
constexpr int UTGAVE = 1, HEL = 100;
struct Giver
{
	int person = -1, egenvekt = 0; // prosent
	bool operator==(const Giver&) const = default;
};
using Par = std::array<Giver,2>;
enum class Svar { Nei, Aapen, Ja };
struct Raad
{
	int person;
	Svar svar;
	bool egeninteresse; // ville gitt et annet råd for bygda alene
	bool operator==(const Raad&) const = default;
};
// Forslag mot dagens ordning. Nytte for bygda og de to personene på samme skala.
// Mottakeren kan være én leder eller et helt råd. Ingen stemmer avgis her.
std::optional<std::array<Raad,2>> Sporr(const Par& p, int bygd, std::array<int,2> egen);
void Skriv(std::ostream& o, const Par& p);
bool Les(std::istream& i, Par& p);
}
