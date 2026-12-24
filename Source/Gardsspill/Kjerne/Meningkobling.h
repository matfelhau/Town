#pragma once
#include "Mening.h"
#include <map>

namespace gard { class Bygd; }
namespace gard::meningkobling
{
// Siste morgen. Nye voksne begynner med null, og de som er borte faller ut.
struct Tilstand
{
	int dag = 0, graver = 0;
	std::map<int, mening::Tilstand> folk;
};
void Morgen(Tilstand& t, const Bygd& g);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t, int dag);
}
