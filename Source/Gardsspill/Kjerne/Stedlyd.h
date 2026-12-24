#pragma once
// Lydene fra steder folk samles: kroa. Leser bare tall den får, og vet ikke hvor kroa kommer fra. Ingen stemmer her, bare krus, benker og ild.

#include "Klang.h"

#include <map>
#include <vector>

namespace klang
{
class Kroliv
{
public:
	struct Kro { int id; int gjester; double x, y; }; // gjester: de som sitter der akkurat nå, 0 når den er tom eller stengt. x og y er midten, i ruter
	/** Bestemmer selv takten. Når det kommer noen til, skraper en benk, og de skåler. En kro den ikke har sett før, begynner uten lyd. */
	void Folg(const std::vector<Kro>& alle, double kx, double ky, double dt, std::vector<Lytter::Hendelse>& hendelser);
	float Ild() const { return ild; } // peisen, 0 til 1. Legges sammen med bålet i Omgivelser

private:
	struct Sett { int gjester; double krus, skaal; }; // når neste krus settes ned, og når de skåler for den som kom. Skaal under 0: ingen
	std::map<int, Sett> kroer; Tilfeldig r{773}; double tid = 0.0; float ild = 0.0f;
};
}
