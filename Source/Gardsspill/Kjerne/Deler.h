#pragma once
// Navngitte deler i lagringen. Et nytt system får én linje i tabellen i Deler.cpp, og trenger ikke noe nytt GARD-nummer.
// I filen står en del som «DEL navn versjon lengde innhold», etter alt annet i bygda og foran kontrollsummen.
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard
{
class Bygd;
struct Del
{
	const char* navn; int versjon;                                 // store bokstaver uten mellomrom. Nummeret øker når innholdet skrives på en ny måte
	std::function<bool(const Bygd&)> med;                          // om bygda har noe å lagre. En del som ikke er med, leses som ny bygd
	std::function<void(const Bygd&, std::ostream&)> skriv;
	std::function<bool(Bygd&, std::istream&, int versjon)> les;    // kalles når alt annet er lest, i rekkefølgen i tabellen. versjon er den i filen, aldri høyere enn vår
};
struct Deler
{
	static const std::vector<Del>& Alle();
	static std::string Skriv(const Bygd& g, const std::vector<Del>& deler = Alle());
	// Leser fra det første navnet, når ordet «DEL» alt er lest, til neste ord som ikke er «DEL». Det ordet legges i neste. Ukjente deler, deler fra en nyere utgave, deler som står to ganger og feil lengde avvises, så ingenting blir borte i stillhet
	static bool Les(Bygd& g, std::istream& i, std::string& neste, const std::vector<Del>& deler = Alle());
};
}
