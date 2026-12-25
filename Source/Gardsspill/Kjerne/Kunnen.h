#pragma once
// Én Kunnen per person. Hvert fag har egne fordeler som beholdes selv om ferdigheten synker.
#include "Person.h"
#include <array>
#include <string>

namespace gard::kunnen
{
constexpr int GRENSER[] = {3000, 6000, 9000};
constexpr int VALG = int(std::size(GRENSER)), MAKS_EN = 15, MAKS_FAG = 30;

// Lagrede nummer. Legg nye slag til sist og gi dem en rad i tabellen i Kunnen.cpp.
enum class Slag : int
{
	Ingen,
	HoggFort, TryggHogst, MerVed, SparOks,
	GravFort, TryggGruve, MerMalm, SparHakke,
	FiskFort, MerFisk, TrygtFiske, SparAgn,
	VannFort, StorreHost, SaaFort, SparFro,
	ByggFort, SparVed, SparStein, TrygtBygg,
	MerLast, BaerFort, LastFort, LossFort,
	SankFort, MerBaer, FinnUrt, SparKurv,
	PlantFort, FlereSpirer, TryggFelling, FellFort,
	SeLengre, ReisFort, UndersokFort, TryggReise,
	SmiFort, Kvalitet, SparKull, LappFort,
	LagMatFort, FlereMaal, SparBrennstoff, Holdbar,
	JaktFort, MerKjott, TryggJakt, SporFort,
	Varsle, Vern, TryggVakt, PatruljeFort,
	MerUll, TryggFlokk, SparFor, MerMelk,
	Isfiske,
	Antall
};
struct Kunnen
{
	std::array<std::array<Slag, VALG>, person::FAG> valgt{};
	bool operator==(const Kunnen&) const = default;
};

// Etter øving, én gang for hver passerte grense. Ingen når det ikke er noe å velge.
// Med bareVirker velges bare det bygda bruker til noe, så ingen lærer noe som ikke merkes.
Slag Velg(Kunnen& k, person::Fag fag, const person::Person& p, uint32_t slump, bool bareVirker = false);
bool Virker(Slag slag);                 // om bygda bruker fordelen, se Bonus.cpp
const char* Navn(Slag slag);
std::string Tekst(const Kunnen& k, Slag slag); // "Faster watering (10%)"
int Bonus(const Kunnen& k, Slag slag); // prosent. Den siste fordelen får bare det som er igjen opp til taket
void Skriv(std::ostream& o, const Kunnen& k);
bool Les(std::istream& i, Kunnen& k);
}
