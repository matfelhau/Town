#pragma once
// Etter familie::NyttBarn. Barnets navn lagres som før i familien, og Oppvekst ved siden av.
#include "Person.h"
#include <iosfwd>
#include <span>
#include <string>

namespace gard::navnevalg
{
constexpr int VERSJON = 1, PROSENT = 100, MINNE = 70, NETTER = 3, TROTT = 70;
constexpr int MAKS_VENNSKAP = 100;
inline constexpr char RESERVE[] = "Robin";

struct Slekt { std::string navn; bool lever = true, foreslaatt = false; }; // foreslått av besteforeldrene
struct Nabo
{
	int id = -1; bool lever = false, voksen = false, forelder = false;
	int vennA = 0, vennB = 0; // forholdet til hver av foreldrene
	bool tarVakt = false; // naboens eget tilbud i natt
};
struct Oppvekst
{
	int fadder = -1, netter = 0;
	bool operator==(const Oppvekst&) const = default;
};
struct Valg
{
	std::string navn; Oppvekst barn;
	bool operator==(const Valg&) const = default;
};
// Alle levende i familien unntatt den nyfødte, og dem foreldrene har mistet. Ta med eldre tvillinger.
Valg Velg(std::span<const Slekt> familie, const std::string& forslag, std::span<const Nabo> naboer, uint32_t slump);
int Fadder(const Oppvekst& barn, std::span<const Nabo> naboer); // også når foreldrene faller fra
struct Hvile
{
	int fart = PROSENT, vakt = -1; // foreldrenes arbeidsfart i prosent, og hvem som tok natten
	bool operator==(const Hvile&) const = default;
};
Hvile Morgen(Oppvekst& barn, std::span<const Nabo> naboer);
void Skriv(std::ostream& o, const Oppvekst& barn);
bool Les(std::istream& i, Oppvekst& barn);
}
