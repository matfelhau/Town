#pragma once
// Hvem som flytter til bygda fra en annen by, og hvorfor. Hvor ofte noen kommer, bestemmes av senger og mat i Bygd::NyMorgen, som før. Her velges bare byen og grunnen. Kjenner verken Bygd eller Nabo.
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

namespace gard::innflytter
{
enum class Hvorfor : int { Venn, Alliert, Trangt, Arbeid, Eventyr, Antall }; // nye legges til sist
struct By
{
	int nr = -1, folk = 0, voksne = 0, senger = 0, reise = 1; // reise er dager hit
	int tillit = 0, hat = 0;                 // hva de synes om oss
	bool kjenner = false, venn = false, alliert = false, uvenn = false; // venn: noen her har en venn der. uvenn: det har vært kamp, eller de krever noe
};
struct Kom { int by = -1, dag = 0; Hvorfor grunn = Hvorfor::Eventyr; std::string fra; bool operator==(const Kom&) const = default; }; // fra er navnet på byen
struct Tilstand
{
	std::map<int, int> sist;                 // by, og dagen noen sist flyttet derfra
	std::map<int, Kom> kom;                  // de som har kommet fra en by, etter id
	bool operator==(const Tilstand&) const = default;
};
struct Valg { int by = -1; Hvorfor grunn = Hvorfor::Eventyr; };

bool Kan(const Tilstand& t, const By& b, int dag); // en by gir høyst én i året, og aldri når den er liten eller sint på oss
std::vector<Hvorfor> Grunner(const By& b, int vaare); // vaare er hvor mange som bor her. Aldri tom
Valg Velg(const Tilstand& t, const std::vector<By>& byer, int vaare, int dag, uint32_t slump); // by er -1 når ingen kan komme derfra
std::string Tekst(const std::string& navn, const std::string& by, Hvorfor g);
std::string Setning(Hvorfor g);           // grunnen slik den står på personkortet
struct Bagasje { int gods = 0, antall = 0; }; // gods er som nabo::Gods
Bagasje Med(Hvorfor g);                   // det en med denne grunnen helst har med seg hjemmefra

void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
