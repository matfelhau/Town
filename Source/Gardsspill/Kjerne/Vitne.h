#pragma once
// Én sak per hendelse. Bygda beholder minnene i saken, også når noen dør eller flytter.
// Bare de som fortsatt er her, kan fortelle, lytte eller gi et alibi. Ingen kobling til Feide ennå.
#include <iosfwd>
#include <map>
#include <vector>

namespace gard::vitne
{
constexpr int SAMMEN = 1, SYNSVIDDE = 5; // ruter, også på skrå
constexpr int VENN = 60, LOJAL = 80, TIER = 60, RO_PER_DAG = 10; // frykt og tillit fra 0 til 100
struct En { int id, x, y; bool ser = true; int frykt = 0; bool vaaken = true; }; // ser er falsk ved sperret sikt til handlingen
struct Baand { int fra, til, tillit; }; // mangler båndet, er tilliten null
struct Minne
{
	int x, y; bool vaaken, saa; int taus; // hvor vanskelig det var å si fra den dagen
	int fortalt = -1, til = -1; // dag og venn. til er -1 når vitnet sa fra med en gang
	bool operator==(const Minne&) const = default;
};
struct Alibi
{
	int forHvem, dag; bool logn;
	bool operator==(const Alibi&) const = default;
};
struct Sak
{
	int dag = 0, skyldig = -1, sist = 0;
	std::map<int, Minne> minner; // personene på stedet og andre som kan gi alibi
	std::map<int, Alibi> alibi; // én forklaring per person
	bool operator==(const Sak&) const = default;
};

// Ved hendelsen. Den skyldiges rute er åstedet. Ugyldig inndata gir en tom sak.
Sak Hendelse(int dag, int skyldig, const std::vector<En>& folk, const std::vector<Baand>& baand);
bool Sammen(const Sak& s, int a, int b); // slik det var da det skjedde
// Hver morgen. Returnerer dem som fortalte en venn om hendelsen i dag, i id-rekkefølge.
std::vector<int> Morgen(Sak& s, int dag, const std::vector<int>& her, const std::vector<Baand>& baand);
// Ved spørsmål om et alibi. En nær venn kan lyve for den skyldige. Det som faktisk ble sett, endres aldri.
bool GiAlibi(Sak& s, int hvem, int forHvem, const std::vector<int>& her, const std::vector<Baand>& baand);
bool Avslort(const Sak& s, int hvem); // et vitne har motsagt et falskt alibi
void Skriv(std::ostream& o, const Sak& s);
bool Les(std::istream& i, Sak& s);
}
