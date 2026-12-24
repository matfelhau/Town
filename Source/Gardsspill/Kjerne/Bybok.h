#pragma once
// Det bygda har hørt om de andre byene, husket over tid. Leser bare Bygd::utland.vet, aldri det som er sant nå, så grafen røper ikke noe ingen har fortalt.
// Hver nyhet er ett punkt. Er det mange, glemmes annethvert av de eldste, så boken har fast øvre størrelse.
#include "Bygd.h"
#include <string_view>

namespace gard::stat
{
constexpr int BYPUNKTER = 60; // høyst så mange nyheter huskes for hver by

class Bybok
{
public:
	struct Nytt { int dag = 0, folk = 0, tillit = 0; bool lever = true; bool operator==(const Nytt&) const = default; }; // dagen det var sant, ikke dagen vi hørte det
	void Folg(const Bygd& b); // etter hver prøve
	const std::vector<Nytt>* Finn(int by) const { const auto i = byer.find(by); return i == byer.end() ? nullptr : &i->second; } // det eldste først
	const std::map<int, std::vector<Nytt>>& Alle() const { return byer; }
	std::string Lagre() const; bool Last(std::string_view fil, const Bygd& b); // hele filen. Uten denne delen begynner den på nytt og svarer false
private:
	std::map<int, std::vector<Nytt>> byer;
};

// Byene etter hvor mange som bor der, etter det vi sist hørte. by er -1 for bygda selv. Tomme byer står ikke her
struct Byrad { int by = -1, folk = 0, endring = 0; /* siden den eldste nyheten som er høyst et år gammel */ int dag = 0; bool kjent = false; /* nyheter nok til å si om den vokser */ };
std::vector<Byrad> Storst(const Bygd& b, const Bybok& bok, int folkFor); // folkFor er hvor mange som bodde i bygda for et år siden, eller -1
}
