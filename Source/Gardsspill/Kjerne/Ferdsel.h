#pragma once
// Hvor flokkene mellom byene går. De går rett fram, men rundt vann eller over et vadested. Hvor langt de er kommet, står i Nabo.
// Bare land som er laget, har vann noen kan se. Resten av veien er en rett strek, så det lages ikke land for dette.
// Veiene følger av landet og lagres ikke.
#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace gard::ferdsel
{
struct Punkt { double x = 0, y = 0; };                 // i ruter. Hele tall er midt i ruten
struct Boks { int x0 = 0, y0 = 0, x1 = 0, y1 = 0; bool Rorer(const Boks& b) const { return x0 <= b.x1 && b.x0 <= x1 && y0 <= b.y1 && b.y0 <= y1; } };
using Vaat = std::function<bool(int, int)>;            // dypt vann

struct Vei
{
	std::vector<std::pair<int, int>> punkter;          // knekkpunktene, fra a til b
	std::vector<double> langt;                         // hvor langt det er å gå til hvert av dem
	std::vector<Boks> lest;                            // landet veien er regnet ut fra
	Punkt Ved(double del, double bak = 0) const;       // del er 0 ved a og 1 ved b, og bak er ruter lenger tilbake mot a
};
Vei Finn(int ax, int ay, int bx, int by, const Vaat& vaat); // over vann bare når det ikke finnes noen annen vei
bool Torr(int ax, int ay, int bx, int by, const Vaat& vaat); // om streken aldri er innom en våt rute, heller ikke i et hjørne

struct Veier { std::map<std::pair<int, int>, Vei> vei; size_t felt = 0; std::shared_ptr<const void> land; }; // mellom to byer, med det laveste nummeret først, hvor mange felt som var laget da de ble regnet ut, og hvilket land det var
}
