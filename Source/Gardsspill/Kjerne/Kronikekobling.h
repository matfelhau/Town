#pragma once
#include "Kronike.h"
#include <cstddef>

namespace gard
{
class Bygd;
struct Hendelse;
struct Ting;
namespace kronike
{
// Kall én gang ved grunnlegging, ved hver Meld og når en tomt er ferdig.
void Grunnlegg(Kronike& bok, const Bygd& g);
void Meld(Kronike& bok, const Bygd& g, const gard::Hendelse& h);
void Graver(Kronike& bok, const Bygd& g, std::size_t fra); // antall kjente graver før denne runden
void Ferdig(Kronike& bok, const Bygd& g, const Ting& t);
}
}
