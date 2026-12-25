#pragma once
// Sakene som venter på et svar fra spilleren: krav fra andre byer og handelsfolk som er på besøk.
// Skjermen viser dem som lapper under dagen til de er besvart, eller fristen er ute. Regner bare ut hva som skal stå der, og endrer ingenting. All tekst er på engelsk.
#include "Byskjerm.h"

namespace gard::saker
{
struct Sak
{
	byskjerm::Ark ark = byskjerm::Ark::Lukket; int by = -1; // det et klikk skal åpne
	bool fare = false; int dager = 0;            // fare vises i rødt og står først. dager er hele dager igjen, og 0 er i dag
	std::string tittel, linje, frist, ikon;      // ikon er navnet på bildet av varen man får. Tomt når det er fare
	bool slutt = false;                          // alliansen kan bli sagt opp av oss selv
	int maal = 0;                                // det krigen gjelder, når saken er en krig
};
constexpr int HOYST = 3;
struct Bonn { int by = -1, frist = 0, vil = 0, maal = 0 /* krigstog::Maal */; }; // en alliert som ber om hjelp, og hvor mange som vil gå, se Bistand.h. Det samme for en krig innbyggerne har foreslått: hvor mange som vil, se Krigstog.h

std::vector<Sak> Venter(const nabo::Verden& v, const nabo::Bygda& vi, int allianse = -1, int frist = 0, const byhandel::Byhandel* handel = nullptr, const std::vector<reisende::Side>& reisende = {}, const Bonn& hjelp = {}, const Bonn& krig = {}, const Bonn& slutt = {}); // allianse er byen som har bedt om en, og frist den siste dagen de venter
void Ordne(std::vector<Sak>& s);                 // farene først, så de med kortest frist, og høyst HOYST
}
