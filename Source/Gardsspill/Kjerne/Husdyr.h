#pragma once
// Høner og sauer. Bygda eier fôret og fører inn dagens varer fra Morgen.
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace gard::husdyr
{
enum class Art : int { Hone, Sau, Antall };
constexpr int FRISK = 4, VARSEL = 2; // dager uten stell eller mat før død, og minst to varslede morgener
struct Behov { int forbruk, egg, ull, plass, voksen, levealder, sjanse; }; // sjanse for unge i prosent per morgen
struct Dyr
{
	int id = 0; Art art = Art::Hone; std::string navn; int alder = 0;
	bool mett = false; int frisk = FRISK; bool stelt = false; int varslet = 0;
	bool operator==(const Dyr&) const = default;
};
struct Flokk { std::vector<Dyr> dyr; int neste = 1; bool operator==(const Flokk&) const = default; };
struct Utfall
{
	int brukt = 0, egg = 0, ull = 0;
	std::vector<Dyr> fodte, dode; std::vector<int> varsel; // id på dyr som kan dø om en eller to dager
	bool operator==(const Utfall&) const = default;
};

const Behov& Krav(Art art);
int Plass(const Flokk& f); // opptatt plass
int Nytt(Flokk& f, Art art, int plass, const std::string& navn = {}); // 0 ved avslag, ellers id
// Sett stelt på dyrene gjeteren tok seg av siden sist. Morgen nullstiller merket.
// Bare voksne som har fått en hel porsjon, gir noe. Ungene trenger fôr fra neste morgen.
Utfall Morgen(Flokk& f, int mat, int plass, uint32_t slump);
void Skriv(std::ostream& o, const Flokk& f);
bool Les(std::istream& i, Flokk& f);
}
