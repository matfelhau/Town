#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::gjenreising
{
constexpr int FAA = 2, TAP_PROSENT = 33, VIL_DRA_PROSENT = 25;
enum class Behov { Ingen, Tak, Mat, Ved, Hender };
inline constexpr const char* NAVN[] = {"No urgent need", "Find shelter", "Gather food", "Collect firewood", "Ask for help"};

struct Bygda
{
	int voksne = 0, foerTapet = 0;
	int utenTak = 0, manglerMat = 0, manglerVed = 0; // folk uten seng, måltider og ved som mangler til neste morgen
};

Behov Haster(const Bygda& b); // råd om arbeid, uten å trekke varer
bool StoreTap(const Bygda& b);

enum class Valg { Blir, VilDra, Overtalt, Dratt };
struct Tvil
{
	int dag = 0; // én slik per voksen, 0 før første vurdering
	Valg valg = Valg::Blir;
	bool operator==(const Tvil&) const = default;
};

Valg Morgen(Tvil& t, int dag, const Bygda& b, std::uint32_t slump);
bool Overtal(Tvil& t, int dag, int person, int nabo); // når en nabo har snakket med personen
bool Kveld(Tvil& t, int dag, int voksne); // sann én gang ved avreise, bruk oppdatert antall voksne
void Skriv(std::ostream& o, const Tvil& t);
bool Les(std::istream& i, Tvil& t);
}
