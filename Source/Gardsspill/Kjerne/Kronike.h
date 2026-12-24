#pragma once
// Krøniken tar bare imot det som har hendt. Dag og år begynner på 1.
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::kronike
{
constexpr int MAKS = 500;
enum Slag : int { Grunnlagt, Fodsel, Bryllup, Dod, HardVinter, Krig, Bygg, Trinn, Antall };
struct Hendelse
{
	int slag = Grunnlagt, dag = 1, viktighet = 0;
	std::string hvem, hvor; // hvem er navn, paret, bygningen eller trinnet. hvor er stedsnavn
	bool operator==(const Hendelse&) const = default;
};

class Kronike
{
public:
	bool Legg(Hendelse h); // sann når den nye hendelsen ble beholdt
	std::string Side(int aar) const;
	const std::vector<Hendelse>& Alle() const { return bok; }
private:
	std::vector<Hendelse> bok;
};
void Skriv(std::ostream& o, const Kronike& k);
bool Les(std::istream& i, Kronike& k);
}
