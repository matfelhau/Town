#pragma once
#include "Seilas.h"
#include <iosfwd>
#include <map>

namespace gard::baatbygg
{
// Slag er radnummeret og lagres. Legg nye båter nederst.
struct Slag { const char* navn; int ved, arbeidPerVed, lappPerVed, arbeidPerLapp; };
inline constexpr Slag BAATER[] = {
	{"Rowing boat", 12, 200, 10, 100},
	{"Sailing boat", 24, 300, 8, 150}
};

struct Skrog
{
	int slag = -1, ved = 0, arbeid = 0; // ved i ferdige bord og arbeid på neste bord
	bool pause = false;
	bool operator==(const Skrog&) const = default;
};
struct Verft
{
	Skrog paaLand;
	std::map<int, int> slag; // båtnummer i Seilas til rad i BAATER. Flåten eier navn, stand og turer
	bool operator==(const Verft&) const = default;
};
struct Brukt { int ved = 0, arbeid = 0; bool operator==(const Brukt&) const = default; };

bool Start(Verft& v, int slag); // fortsetter samme skrog etter stans
bool Stopp(Verft& v); // alt arbeid blir stående på land, ingenting trekkes på nytt
Brukt Bygg(Verft& v, int ved, int arbeid); // én ved trekkes først når bordet er ferdig
bool Klar(const Verft& v);
int Sjosett(Verft& v, seilas::Flaate& f, uint32_t slump); // nytt båtnummer eller -1. Meld sjøsetting bare ved nytt nummer
void Morgen(Verft& v, const seilas::Flaate& f); // etter Flaate::Morgen, som sliter på båtene og fjerner forliste båter
Brukt Lapp(const Verft& v, seilas::Flaate& f, int nr, int ved, int arbeid); // hele lapper i havn

void Skriv(std::ostream& o, const Verft& v);
bool Les(std::istream& i, Verft& v, const seilas::Flaate& f); // last flåten først
}
