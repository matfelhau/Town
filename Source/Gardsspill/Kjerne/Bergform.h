#pragma once
// Regner ut bildet av en bergknaus fra rutene den står på: bratte sider, avsatser, sprekker, årer av malm, gress eller snø på toppen og løse steiner ved foten.
// Kjenner verken bygda eller Unreal, og er ikke en regel: ruter inn, piksler ut. Samme ruter gir alltid samme bilde. Prøvetegningen er Verktoy/berg.js.
#include <cstdint>
#include <vector>

namespace gard::bergform
{
constexpr int RUTE = 32, HOYDE = 84, FORAN = 14, STRIPE = HOYDE + RUTE + FORAN; // piksler per rute, det høyeste et berg blir, og hvor langt steinen kan stikke ut foran ruten sin
constexpr int FULL = 4;                                                       // resten av en rute som ingen har hogd i
enum class Farge : int { Graa, Rod, Svart, Is };                              // steinen i de ulike biomene
enum class Malm : int { Ingen, Jern, Kull, Krystall, Gull, Antall };

/** Rutene rundt en knaus. Rest er 0 der det ikke er berg, og ellers 1 til FULL. Utenfor er det aldri berg. */
struct Ruter
{
	int x = 0, y = 0, b = 0, h = 0; std::vector<uint8_t> rest, malm;
	int Rest(int X, int Y) const { return X < x || Y < y || X >= x + b || Y >= y + h ? 0 : rest[size_t(Y - y) * b + X - x]; }
	int Malmen(int X, int Y) const { return Rest(X, Y) ? malm[size_t(Y - y) * b + X - x] : 0; }
};
/** En stripe er det som tegnes sammen for én rad med ruter, så folk kan stå mellom radene. Hjørnet er (Bilde::x, rad * RUTE - HOYDE), i piksler på kartet. */
struct Stripe { int rad = 0; bool berg = false; std::vector<uint32_t> piksler; }; // 0xAARRGGBB, Bilde::b ganger STRIPE. berg er usant når raden bare har løse steiner
struct Bilde { int x = 0, b = 0; std::vector<Stripe> striper; };
Bilde Tegn(const Ruter& r, Farge farge, bool vinter);
}
