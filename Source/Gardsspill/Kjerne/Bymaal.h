#pragma once
// Mål for byen etter at den er kommet i gang: retninger å strekke seg etter, ikke tips eller ordrer. De leser bare det som finnes, og endrer ingen regler.
// Bygd::maalnr er FORST pluss nummeret i tabellen i Bymaal.cpp, og FORST pluss ANTALL når alt er nådd. Lagringen er derfor som før.
// Et mål som ikke angår bygda ennå, for eksempel en mur når ingen er fiendtlige, blir hoppet over til det gjør det.
#include "Bygd.h"

namespace gard::bymaal
{
constexpr int FORST = 10; // målene fra starten er 0 til 9, se ASkog::Mal
constexpr int ANTALL = 10;
struct Naa { bool gjelder = false; int har = 0, av = 1; bool Naadd() const { return gjelder && har >= av; } };
const char* Tekst(int nr);          // det spilleren ser
Naa Se(const Bygd& b, int nr);      // hvor langt byen er kommet
int Neste(const Bygd& b, int fra);  // det første som gjelder og ikke er nådd, regnet rundt fra «fra». ANTALL når det ikke er noen igjen
}
