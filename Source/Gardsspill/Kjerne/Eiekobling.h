#pragma once
#include "Eie.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::eiekobling
{
// Ta vare på slekten fra før Bygd fjernet personen og løste opp paret.
struct Familie { int partner = -1, mor = -1, far = -1; bool operator==(const Familie&) const = default; };
struct Bok
{
	std::map<int, eie::Hus> hus;
	std::map<int, Familie> folk;
	bool operator==(const Bok&) const = default;
};
struct Endring { int nye = 0, dode = 0, dro = 0, bleFelles = 0, felles = 0; };
Endring Folg(Bok& bok, const Bygd& g);
void Skriv(std::ostream& ut, const Bok& bok);
bool Les(std::istream& inn, Bok& bok);
}
